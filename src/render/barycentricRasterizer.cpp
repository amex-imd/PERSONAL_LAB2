
#include "render/barycentricRasterizer.h"

#include "mods/l2w.h"
#include "mods/w2v.h"
#include "mods/v2c.h"
#include "mods/c2ndc.h"
#include "mods/ndc2s.h"

#include "pull/scene.h"
#include "texture/texture.h"
#include "consts/consts.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <limits>
#include <thread>
#include <vector>

namespace IMD {

namespace {

constexpr int TILE_SIZE = 32;

// ============================================================
// ПАРАЛЛЕЛЬНАЯ ОБРАБОТКА
// ============================================================

unsigned int hardwareThreadCount()
{
    unsigned int count = std::thread::hardware_concurrency();
    return count == 0 ? 1 : count;
}

template<typename Function>
void parallelFor(size_t count, size_t requestedWorkers, Function function)
{
    if (count == 0) return;

    size_t workerCount = std::min(count, std::max<size_t>(1, requestedWorkers));

    if (workerCount == 1) {
        for (size_t i = 0; i < count; ++i)
            function(i, 0);

        return;
    }

    std::atomic<size_t> nextIndex(0);
    std::vector<std::thread> workers;
    workers.reserve(workerCount);

    for (size_t workerIndex = 0; workerIndex < workerCount; ++workerIndex) {
        workers.emplace_back([&, workerIndex]() {
            while (true) {
                size_t index = nextIndex.fetch_add(1, std::memory_order_relaxed);

                if (index >= count) break;

                function(index, workerIndex);
            }
        });
    }

    for (auto& worker : workers)
        worker.join();
}

// ============================================================
// ГЕОМЕТРИЯ
// ============================================================

float edgeFunction(const Vec3& a, const Vec3& b, float x, float y)
{
    return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
}

bool finiteVec3(const Vec3& vec)
{
    return std::isfinite(vec.x) && std::isfinite(vec.y) && std::isfinite(vec.z);
}

bool finiteVec4(const Vec4& vec)
{
    return std::isfinite(vec.x) && std::isfinite(vec.y) && std::isfinite(vec.z) && std::isfinite(vec.w);
}

// ============================================================
// ПРЕОБРАЗОВАНИЕ НОРМАЛЕЙ
// ============================================================

bool invert3x3(const float matrix[3][3], float inverse[3][3])
{
    float a = matrix[0][0], b = matrix[0][1], c = matrix[0][2];
    float d = matrix[1][0], e = matrix[1][1], f = matrix[1][2];
    float g = matrix[2][0], h = matrix[2][1], i = matrix[2][2];

    float A = e * i - f * h;
    float B = f * g - d * i;
    float C = d * h - e * g;

    float det = a * A + b * B + c * C;

    if (!std::isfinite(det) || std::abs(det) < 1e-12f)
        return false;

    float invDet = 1.f / det;

    inverse[0][0] = A * invDet;
    inverse[0][1] = (c * h - b * i) * invDet;
    inverse[0][2] = (b * f - c * e) * invDet;

    inverse[1][0] = B * invDet;
    inverse[1][1] = (a * i - c * g) * invDet;
    inverse[1][2] = (c * d - a * f) * invDet;

    inverse[2][0] = C * invDet;
    inverse[2][1] = (b * g - a * h) * invDet;
    inverse[2][2] = (a * e - b * d) * invDet;

    return true;
}

Vec3 transformNormal(const Vec3& normal, const float inverseTranspose[3][3])
{
    Vec3 result(
        normal.x * inverseTranspose[0][0] + normal.y * inverseTranspose[1][0] + normal.z * inverseTranspose[2][0],
        normal.x * inverseTranspose[0][1] + normal.y * inverseTranspose[1][1] + normal.z * inverseTranspose[2][1],
        normal.x * inverseTranspose[0][2] + normal.y * inverseTranspose[1][2] + normal.z * inverseTranspose[2][2]
    );

    return result.length() > EPSILON ? result.normalize() : Vec3();
}
// ============================================================
// ЦВЕТ
// ============================================================

Vec3 clampColor(const Vec3& color)
{
    return Vec3(
        std::clamp(color.x, 0.f, 1.f),
        std::clamp(color.y, 0.f, 1.f),
        std::clamp(color.z, 0.f, 1.f)
    );
}

Vec3 multiplyColor(const Vec3& a, const Vec3& b)
{
    return Vec3(a.x * b.x, a.y * b.y, a.z * b.z);
}

Vec3 colorFromFaceNormal(const Vec3& normal)
{
    float x = std::abs(normal.x);
    float y = std::abs(normal.y);
    float z = std::abs(normal.z);

    if (x >= y && x >= z)
        return normal.x >= 0.f ? Vec3(1.f, 0.25f, 0.25f) : Vec3(0.f, 0.75f, 1.f);

    if (y >= x && y >= z)
        return normal.y >= 0.f ? Vec3(0.25f, 1.f, 0.25f) : Vec3(1.f, 0.25f, 0.8f);

    return normal.z >= 0.f ? Vec3(0.25f, 0.4f, 1.f) : Vec3(1.f, 0.85f, 0.2f);
}

// ============================================================
// ДАННЫЕ ВЕРШИН
// ============================================================

struct TransformedVertex {
    Vec3 screen;
    Vec3 worldPosition;
    float invW = 0.f;
    bool valid = false;
};

// ============================================================
// ДАННЫЕ ТРЕУГОЛЬНИКА
// ============================================================

struct PreparedTriangle {
    Vec3 screen[3];
    Vec3 worldNormals[3];
    Vec3 worldPositions[3];
    Vec3 texcoords[3];

    float invW[3] = {};

    Vec3 faceNormalWorld;
    Vec3 color;

    const Texture* texture = nullptr;
    size_t materialIndex = INVALID_INDEX;

    int minX = 0;
    int maxX = -1;
    int minY = 0;
    int maxY = -1;

    bool hasTexcoords = false;
    bool wireframe = false;
};

// ============================================================
// ПОДГОТОВКА ТРЕУГОЛЬНИКА
// ============================================================

bool prepareTriangle(const Tri& tri, const std::vector<Vec3>& vertices, const std::vector<Vec3>& normals, const std::vector<Vec3>& texcoords, const std::vector<TransformedVertex>& transformed, const Scene& scene, size_t width, size_t height, const RenderSettings& settings, const Vec3& cameraPosition, const float inverseTranspose[3][3], bool hasInverse, PreparedTriangle& result)
{
    result.materialIndex = tri.m;

    for (size_t i = 0; i < 3; ++i) {
        if (tri.v[i] == INVALID_INDEX || tri.v[i] >= vertices.size() || tri.v[i] >= transformed.size() || !transformed[tri.v[i]].valid)
            return false;

        const TransformedVertex& vertex = transformed[tri.v[i]];

        result.screen[i] = vertex.screen;
        result.worldPositions[i] = vertex.worldPosition;
        result.invW[i] = vertex.invW;

        if (hasInverse && tri.vn[i] != INVALID_INDEX && tri.vn[i] < normals.size() && finiteVec3(normals[tri.vn[i]]))
            result.worldNormals[i] = transformNormal(normals[tri.vn[i]], inverseTranspose);
        else
            result.worldNormals[i] = Vec3();

        if (tri.vt[i] != INVALID_INDEX && tri.vt[i] < texcoords.size() && finiteVec3(texcoords[tri.vt[i]]))
            result.texcoords[i] = texcoords[tri.vt[i]];
        else
            result.texcoords[i] = Vec3();
    }

    result.hasTexcoords =
        tri.vt[0] != INVALID_INDEX && tri.vt[1] != INVALID_INDEX && tri.vt[2] != INVALID_INDEX &&
        tri.vt[0] < texcoords.size() && tri.vt[1] < texcoords.size() && tri.vt[2] < texcoords.size();

    const Vec3& a = result.screen[0];
    const Vec3& b = result.screen[1];
    const Vec3& c = result.screen[2];

    float area = edgeFunction(a, b, c.x, c.y);

    if (!std::isfinite(area) || std::abs(area) < EPSILON)
        return false;

    result.minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
    result.maxX = std::min(static_cast<int>(width) - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
    result.minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
    result.maxY = std::min(static_cast<int>(height) - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));

    if (result.minX > result.maxX || result.minY > result.maxY)
        return false;

    // Геометрическая нормаль грани в мировых координатах.
    result.faceNormalWorld = (result.worldPositions[1] - result.worldPositions[0]).cross(result.worldPositions[2] - result.worldPositions[0]);

    if (result.faceNormalWorld.length() > EPSILON)
        result.faceNormalWorld = result.faceNormalWorld.normalize();
    else
        return false;

    // Отсечение обратных граней.
    // В каркасном режиме оставляем обе стороны видимыми.
    if (settings.mode != RenderMode::Wireframe) {
        Vec3 center = (result.worldPositions[0] + result.worldPositions[1] + result.worldPositions[2]) / 3.f;
        Vec3 toCamera = cameraPosition - center;

        if (result.faceNormalWorld.dot(toCamera) <= 0.f)
            return false;
    }

    // Подстановка геометрической нормали, если нормаль вершины отсутствует.
    for (size_t i = 0; i < 3; ++i)
        if (result.worldNormals[i].length() <= EPSILON)
            result.worldNormals[i] = result.faceNormalWorld;

    result.color = colorFromFaceNormal(result.faceNormalWorld);
    result.texture = nullptr;

    if (const Material* material = scene.material(tri.m)) {
        result.color = material->diffuseColor;
        result.texture = scene.materialTexture(tri.m, MaterialMap::Diffuse);
    }

    result.color = clampColor(result.color);
    result.wireframe = settings.mode == RenderMode::Wireframe;

    return true;
}

// ============================================================
// ТЕКСТУРНЫЕ КООРДИНАТЫ
// ============================================================

bool interpolateTexcoords(const PreparedTriangle& triangle, float w0, float w1, float w2, Vec3& result)
{
    if (!triangle.hasTexcoords)
        return false;

    float p0 = w0 * triangle.invW[0];
    float p1 = w1 * triangle.invW[1];
    float p2 = w2 * triangle.invW[2];

    float denominator = p0 + p1 + p2;

    if (!std::isfinite(denominator) || std::abs(denominator) < 1e-8f)
        return false;

    result = (triangle.texcoords[0] * p0 + triangle.texcoords[1] * p1 + triangle.texcoords[2] * p2) / denominator;

    return finiteVec3(result);
}

Vec3 sampleDiffuseTexture(const PreparedTriangle& triangle, float w0, float w1, float w2)
{
    if (!triangle.texture || !triangle.hasTexcoords)
        return Vec3(1.f, 1.f, 1.f);

    Vec3 uv;

    if (!interpolateTexcoords(triangle, w0, w1, w2, uv))
        return Vec3(1.f, 1.f, 1.f);

    return triangle.texture->sample(uv.x, uv.y);
}

// ============================================================
// КАРКАСНАЯ РАСТЕРИЗАЦИЯ
// ============================================================

void rasterizeLineInTile(const Vec3& start, const Vec3& end, const Vec3& color, Buf& buffer, int minX, int maxX, int minY, int maxY)
{
    int steps = std::max(1, static_cast<int>(std::max(std::abs(end.x - start.x), std::abs(end.y - start.y))));

    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / steps;

        int x = static_cast<int>(start.x + (end.x - start.x) * t);
        int y = static_cast<int>(start.y + (end.y - start.y) * t);

        if (x < minX || x > maxX || y < minY || y > maxY)
            continue;

        float depth = start.z + (end.z - start.z) * t;

        if (!std::isfinite(depth) || depth < 0.f || depth > 1.f)
            continue;

        if (!buffer.testAndSet(x, y, depth))
            continue;

        buffer.setPixel(x, y, color);
    }
}

// ============================================================
// РАСТЕРИЗАЦИЯ ТРЕУГОЛЬНИКА
// ============================================================

void rasterizeTriangleInTile(const PreparedTriangle& triangle, Buf& buffer, const RenderSettings& settings, const RenderContext& context, const ILightingModel* lightingModel, int tileMinX, int tileMaxX, int tileMinY, int tileMaxY)
{
    const Vec3& a = triangle.screen[0];
    const Vec3& b = triangle.screen[1];
    const Vec3& c = triangle.screen[2];

    int minX = std::max(triangle.minX, tileMinX);
    int maxX = std::min(triangle.maxX, tileMaxX);
    int minY = std::max(triangle.minY, tileMinY);
    int maxY = std::min(triangle.maxY, tileMaxY);

    if (minX > maxX || minY > maxY)
        return;

    if (triangle.wireframe) {
        rasterizeLineInTile(a, b, triangle.color, buffer, minX, maxX, minY, maxY);
        rasterizeLineInTile(b, c, triangle.color, buffer, minX, maxX, minY, maxY);
        rasterizeLineInTile(c, a, triangle.color, buffer, minX, maxX, minY, maxY);
        return;
    }

    float area = edgeFunction(a, b, c.x, c.y);

    if (std::abs(area) < EPSILON)
        return;

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            float px = x + 0.5f;
            float py = y + 0.5f;

            float w0 = edgeFunction(b, c, px, py) / area;
            float w1 = edgeFunction(c, a, px, py) / area;
            float w2 = 1.f - w0 - w1;

            if (w0 < -EPSILON || w1 < -EPSILON || w2 < -EPSILON)
                continue;

            float depth = w0 * a.z + w1 * b.z + w2 * c.z;

            if (!std::isfinite(depth) || depth < 0.f || depth > 1.f)
                continue;

            // Z-test: записываем фрагмент, только если он ближе предыдущего.
            if (!buffer.testAndSet(x, y, depth))
                continue;

            Vec3 color = triangle.color;

            if (settings.mode == RenderMode::Shaded && lightingModel) {
                float p0 = w0 * triangle.invW[0];
                float p1 = w1 * triangle.invW[1];
                float p2 = w2 * triangle.invW[2];

                float denominator = p0 + p1 + p2;

                if (std::isfinite(denominator) && std::abs(denominator) > 1e-8f) {
                    float q0 = p0 / denominator;
                    float q1 = p1 / denominator;
                    float q2 = p2 / denominator;

                    Vec3 normal =
                        triangle.worldNormals[0] * q0 +
                        triangle.worldNormals[1] * q1 +
                        triangle.worldNormals[2] * q2;

                    if (normal.length() <= EPSILON)
                        normal = triangle.faceNormalWorld;
                    else
                        normal = normal.normalize();

                    Vec3 worldPosition =
                        triangle.worldPositions[0] * q0 +
                        triangle.worldPositions[1] * q1 +
                        triangle.worldPositions[2] * q2;

                    color = lightingModel->illuminate(context, worldPosition, normal, triangle.materialIndex);
                }
            }

            if (triangle.texture)
                color = multiplyColor(color, sampleDiffuseTexture(triangle, w0, w1, w2));

            buffer.setPixel(x, y, clampColor(color));
        }
    }
}

} // namespace

// ============================================================
// КОНСТРУКТОР И МОДЕЛЬ ОСВЕЩЕНИЯ
// ============================================================

BarycentricRasterizer::BarycentricRasterizer(const ILightingModel* lightingModel) noexcept
    : __lightingModel(lightingModel)
{
}

void BarycentricRasterizer::lightingModel(const ILightingModel* lightingModel) noexcept
{
    this->__lightingModel = lightingModel;
}

const ILightingModel* BarycentricRasterizer::lightingModel() const noexcept
{
    return this->__lightingModel;
}

// ============================================================
// RENDER
// ============================================================

void BarycentricRasterizer::render(const RenderContext& context)
{
    if (!context.scene || !context.camera || !context.projection || !context.buffer)
        return;

    Buf& buffer = *context.buffer;
    const Scene& scene = *context.scene;

    RenderSettings defaults;
    const RenderSettings& settings = context.settings ? *context.settings : defaults;

    size_t width = buffer.width();
    size_t height = buffer.height();

    if (width == 0 || height == 0 || width > static_cast<size_t>(std::numeric_limits<int>::max()) || height > static_cast<size_t>(std::numeric_limits<int>::max()))
        return;

    if (settings.clearColorBuffer)
        buffer.clearColor(Vec3(0.f, 0.f, 0.f));

    if (settings.clearDepthBuffer)
        buffer.clearDepth();

    L2W l2w;
    W2V w2v;
    V2C v2c;
    C2NDC c2ndc;
    NDC2S ndc2s;

    l2w.modelMat = context.modelMat;
    w2v.camera = const_cast<Cam*>(context.camera);
    v2c.proj = const_cast<IProj*>(context.projection);
    ndc2s.width = width;
    ndc2s.height = height;

    const auto& vertices = scene.vertices();
    const auto& normals = scene.normals();
    const auto& texcoords = scene.texcoords();
    const auto& triangles = scene.triangles();

    size_t workers = settings.multithreading ? hardwareThreadCount() : 1;

    const ILightingModel* lightingModel = this->lightingModel();

    // Матрица обратного транспонирования для нормалей.
    float inverseTranspose[3][3] = {
        {1.f, 0.f, 0.f},
        {0.f, 1.f, 0.f},
        {0.f, 0.f, 1.f}
    };

    bool hasInverse = false;

    float matrix[3][3] = {
        {context.modelMat(0, 0), context.modelMat(0, 1), context.modelMat(0, 2)},
        {context.modelMat(1, 0), context.modelMat(1, 1), context.modelMat(1, 2)},
        {context.modelMat(2, 0), context.modelMat(2, 1), context.modelMat(2, 2)}
    };

    float inverse[3][3];

    if (invert3x3(matrix, inverse)) {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                inverseTranspose[i][j] = inverse[j][i];

        hasInverse = true;
    }

    // Преобразование вершин в экранные координаты.
    std::vector<TransformedVertex> transformed(vertices.size());

    parallelFor(vertices.size(), workers, [&](size_t index, size_t) {
        Vec4 local(vertices[index], 1.f);
        Vec4 world = l2w.modify(local);
        Vec4 view = w2v.modify(world);
        Vec4 clip = v2c.modify(view);

        if (!finiteVec4(clip) || std::abs(clip.w) < 1e-6f)
            return;

        float invW = 1.f / clip.w;

        if (!std::isfinite(invW))
            return;

        Vec4 ndc = c2ndc.modify(clip);
        Vec4 screen = ndc2s.modify(ndc);

        if (!finiteVec4(ndc) || !finiteVec4(screen))
            return;

        Vec3 position(screen.x, screen.y, screen.z * 0.5f + 0.5f);

        if (!finiteVec3(position))
            return;

        constexpr float MAX_SCREEN_COORD = 10000000.f;

        if (std::abs(position.x) > MAX_SCREEN_COORD || std::abs(position.y) > MAX_SCREEN_COORD)
            return;

        transformed[index].screen = position;
        transformed[index].worldPosition = Vec3(world.x, world.y, world.z);
        transformed[index].invW = invW;
        transformed[index].valid = true;
    });

    // Подготовка треугольников.
    std::vector<PreparedTriangle> preparedTriangles;
    preparedTriangles.reserve(triangles.size());

    for (const Tri& tri : triangles) {
        PreparedTriangle prepared;

        if (!prepareTriangle(tri, vertices, normals, texcoords, transformed, scene, width, height, settings, context.camera->position(), inverseTranspose, hasInverse, prepared))
            continue;

        preparedTriangles.push_back(prepared);
    }

    // Распределение треугольников по тайлам.
    size_t tilesX = (width + TILE_SIZE - 1) / TILE_SIZE;
    size_t tilesY = (height + TILE_SIZE - 1) / TILE_SIZE;
    size_t tileCount = tilesX * tilesY;

    std::vector<std::vector<size_t>> tileTriangles(tileCount);

    for (size_t i = 0; i < preparedTriangles.size(); ++i) {
        const PreparedTriangle& triangle = preparedTriangles[i];

        size_t firstTileX = triangle.minX / TILE_SIZE;
        size_t lastTileX = triangle.maxX / TILE_SIZE;
        size_t firstTileY = triangle.minY / TILE_SIZE;
        size_t lastTileY = triangle.maxY / TILE_SIZE;

        for (size_t y = firstTileY; y <= lastTileY; ++y)
            for (size_t x = firstTileX; x <= lastTileX; ++x)
                tileTriangles[y * tilesX + x].push_back(i);
    }

    // Растеризация тайлов.
    parallelFor(tileCount, workers, [&](size_t tileIndex, size_t) {
        size_t tileX = tileIndex % tilesX;
        size_t tileY = tileIndex / tilesX;

        int minX = static_cast<int>(tileX * TILE_SIZE);
        int minY = static_cast<int>(tileY * TILE_SIZE);
        int maxX = std::min(minX + TILE_SIZE - 1, static_cast<int>(width) - 1);
        int maxY = std::min(minY + TILE_SIZE - 1, static_cast<int>(height) - 1);

        for (size_t triangleIndex : tileTriangles[tileIndex])
            rasterizeTriangleInTile(preparedTriangles[triangleIndex], buffer, settings, context, lightingModel, minX, maxX, minY, maxY);
    });
}

} // namespace IMD
