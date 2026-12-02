
#include "render/radiosity.h"
#include "math/vec.h"
#include "render/renderContext.h"
#include "consts/consts.h"
#include "mods/baseMod.h"
#include "mods/c2ndc.h"
#include "mods/ndc2s.h"
#include "mods/v2c.h"
#include "mods/w2v.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <vector>

namespace IMD
{
    float Radiosity::__formFactor(const Patch& source, const Patch& receiver, const RenderContext& context)
    {
        if (source.area <= EPSILON || receiver.area <= EPSILON)
            return 0.f;

        Vec3 diff = receiver.position - source.position;
        float dist = diff.length();

        if (dist <= EPSILON * 3.f)
            return 0.f;

        Vec3 dir = diff / dist;
        float cs = source.normal.dot(dir);
        float cr = receiver.normal.dot(-dir);

        if (cs <= EPSILON || cr <= EPSILON)
            return 0.f;

        if (context.rayIntersect != nullptr)
        {
            Vec3 org = source.position + source.normal * (EPSILON * 2.f);
            Ray ray(org, dir);
            Hit hit;

            if (context.rayIntersect->intersect(ray, EPSILON, dist - EPSILON * 2.f, hit))
                return 0.f;
        }

        return std::clamp(receiver.area * cs * cr / (PI * dist * dist), 0.f, 1.f);
    }

    void Radiosity::__subdivPatch(const Patch& patch)
    {
        if (this->__subdivisions == 0)
            return;

        const Vec3& a = patch.vertices[0];
        const Vec3& b = patch.vertices[1];
        const Vec3& c = patch.vertices[2];

        auto getPoint = [&](size_t i, size_t j) -> Vec3
        {
            float u(static_cast<float>(i) / this->__subdivisions);
            float v(static_cast<float>(j) / this->__subdivisions);
            return a + (b - a) * u + (c - a) * v;
        };

        auto addPatch = [&](const Vec3& v0, const Vec3& v1, const Vec3& v2)
        {
            Vec3 edge1(v1 - v0);
            Vec3 edge2(v2 - v0);
            Vec3 tmp = edge1.cross(edge2);
            float area = tmp.length();

            if (area <= EPSILON)
                return;

            Patch subPatch;
            subPatch.vertices = {v0, v1, v2};
            subPatch.position = (v0 + v1 + v2) / 3.f;
            subPatch.normal = tmp / area;
            subPatch.area = area * 0.5f;
            subPatch.radiosity = Vec3(0.f, 0.f, 0.f);
            subPatch.materialIndex = patch.materialIndex;
            subPatch.triangleIndex = patch.triangleIndex;

            this->__patches.push_back(subPatch);
        };

        for (size_t i(0); i < this->__subdivisions; ++i)
        {
            for (size_t j(0); i + j < this->__subdivisions; ++j)
            {
                Vec3 p0 = getPoint(i, j);
                Vec3 p1 = getPoint(i + 1, j);
                Vec3 p2 = getPoint(i, j + 1);

                addPatch(p0, p1, p2);

                if (i + j + 1 < this->__subdivisions)
                {
                    Vec3 p3 = getPoint(i + 1, j + 1);
                    addPatch(p1, p3, p2);
                }
            }
        }
    }

    void Radiosity::__genPatches(const RenderContext& context)
    {
        this->__patches.clear();

        if (context.scene == nullptr)
            return;

        const std::vector<Vec3>& vertices = context.scene->vertices();
        const std::vector<Tri>& triangles = context.scene->triangles();

        for (size_t i(0); i < triangles.size(); ++i)
        {
            const Tri& tri = triangles[i];

            if (tri.v[0] >= vertices.size() ||
                tri.v[1] >= vertices.size() ||
                tri.v[2] >= vertices.size())
                continue;

            Patch patch;

            Vec4 v0 = Vec4(vertices[tri.v[0]], 1.f) * context.modelMat;
            Vec4 v1 = Vec4(vertices[tri.v[1]], 1.f) * context.modelMat;
            Vec4 v2 = Vec4(vertices[tri.v[2]], 1.f) * context.modelMat;

            patch.vertices = {
                Vec3(v0.x, v0.y, v0.z),
                Vec3(v1.x, v1.y, v1.z),
                Vec3(v2.x, v2.y, v2.z)
            };

            patch.materialIndex = tri.m;
            patch.triangleIndex = i;

            this->__subdivPatch(patch);
        }
    }

    void Radiosity::__calcStartCond(const RenderContext& context)
    {
        if (context.scene == nullptr)
            return;

        auto isVisible = [&](const Vec3& position, const Vec3& normal, const Vec3& direction, float maxDistance)
        {
            if (!context.rayIntersect || maxDistance <= EPSILON)
                return true;

            Ray ray(position + normal * (EPSILON * 2.f), direction);
            Hit hit;

            return !context.rayIntersect->intersect(ray, EPSILON, maxDistance, hit);
        };

        for (Patch& patch : this->__patches)
        {
            const Material* material = context.scene->material(patch.materialIndex);

            if (!material)
            {
                patch.radiosity = Vec3(0.f, 0.f, 0.f);
                continue;
            }

            const Vec3& normal = patch.normal;
            const Vec3& diffuse = material->diffuseColor;
            const Vec3& emission = material->emissionColor;

            Vec3 irradiance(0.f, 0.f, 0.f);

            // Фоновое освещение
            if (context.ambientLight && context.ambientLight->enabled())
            {
                const Vec3& color = context.ambientLight->color();
                float intensity = context.ambientLight->intensity();

                irradiance.x += color.x * intensity;
                irradiance.y += color.y * intensity;
                irradiance.z += color.z * intensity;
            }

            // Направленные источники света
            for (const DirectionalLight* light : context.directionalLights)
            {
                if (!light || !light->enabled())
                    continue;

                Vec3 direction = -light->direction().normalize();
                float NdotL = normal.dot(direction);

                if (NdotL <= 0.f)
                    continue;

                if (!isVisible(patch.position, normal, direction, std::numeric_limits<float>::infinity()))
                    continue;

                const Vec3& color = light->color();
                float intensity = light->intensity() * NdotL;

                irradiance.x += color.x * intensity;
                irradiance.y += color.y * intensity;
                irradiance.z += color.z * intensity;
            }

            // Точечные источники света
            for (const PointLight* light : context.pointLights)
            {
                if (!light || !light->enabled())
                    continue;

                Vec3 toLight = light->position() - patch.position;
                float distanceSquared = toLight.dot(toLight);
                float distance = std::sqrt(distanceSquared);
                float range = light->range();

                if (distance <= EPSILON || range <= EPSILON || distance >= range)
                    continue;

                Vec3 direction = toLight / distance;
                float NdotL = normal.dot(direction);

                if (NdotL <= 0.f)
                    continue;

                if (!isVisible(patch.position, normal, direction, distance - EPSILON))
                    continue;

                float rangeFactor = 1.f - distance / range;
                float attenuation = rangeFactor * rangeFactor / distanceSquared;
                float intensity = light->intensity() * NdotL * attenuation;

                const Vec3& color = light->color();

                irradiance.x += color.x * intensity;
                irradiance.y += color.y * intensity;
                irradiance.z += color.z * intensity;
            }

            // Прожекторные источники света
            for (const SpotLight* light : context.spotLights)
            {
                if (!light || !light->enabled())
                    continue;

                Vec3 toLight = light->position() - patch.position;
                float distanceSquared = toLight.dot(toLight);
                float distance = std::sqrt(distanceSquared);
                float range = light->range();

                if (distance <= EPSILON || range <= EPSILON || distance >= range)
                    continue;

                Vec3 direction = toLight / distance;
                float NdotL = normal.dot(direction);

                if (NdotL <= 0.f)
                    continue;

                if (!isVisible(patch.position, normal, direction, distance - EPSILON))
                    continue;

                Vec3 spotDirection = light->direction().normalize();
                float cosTheta = (-direction).dot(spotDirection);
                float innerCos = std::cos(light->innerAngle());
                float outerCos = std::cos(light->outerAngle());
                float coneRange = innerCos - outerCos;

                if (cosTheta <= outerCos || std::abs(coneRange) <= EPSILON)
                    continue;

                float coneFactor = std::clamp((cosTheta - outerCos) / coneRange, 0.f, 1.f);
                float rangeFactor = 1.f - distance / range;
                float attenuation = rangeFactor * rangeFactor / distanceSquared;
                float intensity = light->intensity() * NdotL * attenuation * coneFactor;

                const Vec3& color = light->color();

                irradiance.x += color.x * intensity;
                irradiance.y += color.y * intensity;
                irradiance.z += color.z * intensity;
            }

            patch.radiosity = Vec3(
                emission.x + diffuse.x * irradiance.x / PI,
                emission.y + diffuse.y * irradiance.y / PI,
                emission.z + diffuse.z * irradiance.z / PI
            );
        }
    }

    void Radiosity::__propogateE(const RenderContext& context)
    {
        if (context.scene == nullptr)
            return;

        std::vector<Vec3> unshotRadiosity(this->__patches.size());

        for (size_t i = 0; i < this->__patches.size(); ++i)
            unshotRadiosity[i] = this->__patches[i].radiosity;

        for (size_t iteration = 0; iteration < __maxIterations ; ++iteration)
        {
            size_t sourceIdx = this->__patches.size();
            float maxEnergy = __energyThreshold ;

            for (size_t i = 0; i < this->__patches.size(); ++i)
            {
                const Patch& patch = this->__patches[i];
                const Vec3& energy = unshotRadiosity[i];

                float luminance =
                    0.2126f * energy.x +
                    0.7152f * energy.y +
                    0.0722f * energy.z;

                float totalEnergy = luminance * patch.area;

                if (totalEnergy > maxEnergy)
                {
                    maxEnergy = totalEnergy;
                    sourceIdx = i;
                }
            }

            if (sourceIdx == this->__patches.size())
                break;

            const Patch& source = this->__patches[sourceIdx];

            if (source.area <= EPSILON)
            {
                unshotRadiosity[sourceIdx] = Vec3(0.f, 0.f, 0.f);
                continue;
            }

            const Vec3 sourceEnergy = unshotRadiosity[sourceIdx];

            std::vector<float> formFactors(this->__patches.size(), 0.f);
            float formFactorSum = 0.f;

            for (size_t receiverIdx = 0; receiverIdx < this->__patches.size(); ++receiverIdx)
            {
                if (receiverIdx == sourceIdx)
                    continue;

                const Patch& receiver = this->__patches[receiverIdx];

                if (receiver.area <= EPSILON)
                    continue;

                float formFactor = this->__formFactor(source, receiver, context);

                if (formFactor <= 0.f)
                    continue;

                formFactors[receiverIdx] = formFactor;
                formFactorSum += formFactor;
            }

            if (formFactorSum > 1.f)
            {
                for (float& formFactor : formFactors)
                    formFactor /= formFactorSum;
            }

            for (size_t receiverIdx = 0; receiverIdx < this->__patches.size(); ++receiverIdx)
            {
                float formFactor = formFactors[receiverIdx];

                if (formFactor <= 0.f)
                    continue;

                Patch& receiver = this->__patches[receiverIdx];
                const Material* material = context.scene->material(receiver.materialIndex);

                if (!material)
                    continue;

                float transfer = source.area * formFactor / receiver.area;
                const Vec3& diffuse = material->diffuseColor;

                Vec3 delta(
                    sourceEnergy.x * diffuse.x * transfer,
                    sourceEnergy.y * diffuse.y * transfer,
                    sourceEnergy.z * diffuse.z * transfer
                );

                receiver.radiosity.x += delta.x;
                receiver.radiosity.y += delta.y;
                receiver.radiosity.z += delta.z;

                unshotRadiosity[receiverIdx].x += delta.x;
                unshotRadiosity[receiverIdx].y += delta.y;
                unshotRadiosity[receiverIdx].z += delta.z;
            }

            unshotRadiosity[sourceIdx] = Vec3(0.f, 0.f, 0.f);
        }
    }

    void Radiosity::render(const RenderContext& context)
    {
        if (!context.scene || !context.buffer)
            return;

        Buf& buffer = *context.buffer;

        if (context.settings)
        {
            if (context.settings->clearColorBuffer)
                buffer.clearColor();

            if (context.settings->clearDepthBuffer)
                buffer.clearDepth();
        }

        this->__genPatches(context);

        if (this->__patches.empty())
            return;

        this->__calcStartCond(context);
        this->__propogateE(context);
        this->__renderPatches(context);
    }

    void Radiosity::__renderPatches(const RenderContext& context)
    {
        if (!context.camera || !context.projection || !context.buffer)
            return;

        Buf& buffer = *context.buffer;

        const size_t width = static_cast<size_t>(buffer.width());
        const size_t height = static_cast<size_t>(buffer.height());

        if (width == 0 || height == 0)
            return;

        // Ключ вершины с округлением координат до допуска 0.0001
        struct VertexKey
        {
            int64_t x;
            int64_t y;
            int64_t z;

            bool operator==(const VertexKey& other) const
            {
                return this->x == other.x && this->y == other.y && this->z == other.z;
            }
        };

        struct VertexKeyHash
        {
            size_t operator()(const VertexKey& key) const
            {
                size_t h = std::hash<int64_t>{}(key.x);
                h ^= std::hash<int64_t>{}(key.y) + 0x9e3779b9 + (h << 6) + (h >> 2);
                h ^= std::hash<int64_t>{}(key.z) + 0x9e3779b9 + (h << 6) + (h >> 2);
                return h;
            }
        };

        struct CornerRef
        {
            size_t patchIndex;
            size_t vertexIndex;
        };

        auto makeKey = [](const Vec3& vertex) -> VertexKey
        {
            constexpr double scale = 10000.0;

            return {
                static_cast<int64_t>(std::llround(vertex.x * scale)),
                static_cast<int64_t>(std::llround(vertex.y * scale)),
                static_cast<int64_t>(std::llround(vertex.z * scale))
            };
        };

        // Собираем все углы патчей, находящиеся в одной геометрической точке
        std::unordered_map<VertexKey, std::vector<CornerRef>, VertexKeyHash> vertexMap;

        for (size_t i = 0; i < this->__patches.size(); ++i)
        {
            const Patch& patch = this->__patches[i];

            for (size_t j = 0; j < 3; ++j)
                vertexMap[makeKey(patch.vertices[j])].push_back({i, j});
        }

        // Цвет каждой из трёх вершин каждого патча
        std::vector<std::array<Vec3, 3>> vertexColors(this->__patches.size());

        for (size_t i = 0; i < this->__patches.size(); ++i)
        {
            const Patch& patch = this->__patches[i];

            for (size_t j = 0; j < 3; ++j)
            {
                const auto it = vertexMap.find(makeKey(patch.vertices[j]));

                Vec3 sum(0.f, 0.f, 0.f);
                float weightSum = 0.f;

                if (it != vertexMap.end())
                {
                    for (const CornerRef& ref : it->second)
                    {
                        const Patch& neighbor = this->__patches[ref.patchIndex];

                        // Не сглаживаем через геометрические углы
                        if (patch.normal.dot(neighbor.normal) < 0.95f)
                            continue;

                        float weight = std::max(neighbor.area, EPSILON);

                        sum.x += neighbor.radiosity.x * weight;
                        sum.y += neighbor.radiosity.y * weight;
                        sum.z += neighbor.radiosity.z * weight;
                        weightSum += weight;
                    }
                }

                if (weightSum > EPSILON)
                {
                    vertexColors[i][j] = Vec3(
                        sum.x / weightSum,
                        sum.y / weightSum,
                        sum.z / weightSum
                    );
                }
                else
                {
                    vertexColors[i][j] = patch.radiosity;
                }
            }
        }

        W2V w2v;
        V2C v2c;
        C2NDC c2ndc;
        NDC2S ndc2s;

        w2v.camera = const_cast<Cam*>(context.camera);
        v2c.proj = const_cast<IProj*>(context.projection);
        ndc2s.width = width;
        ndc2s.height = height;

        // Преобразуем вершину в экранные координаты
        auto transformVertex = [&](const Vec3& vertex, Vec3& result, float& invW) -> bool
        {
            Vec4 world(vertex, 1.f);
            Vec4 view = w2v.modify(world);
            Vec4 clip = v2c.modify(view);

            if (!std::isfinite(clip.x) || !std::isfinite(clip.y) ||
                !std::isfinite(clip.z) || !std::isfinite(clip.w) ||
                std::abs(clip.w) < 1e-6f)
                return false;

            invW = 1.f / clip.w;

            Vec4 ndc = c2ndc.modify(clip);
            Vec4 screen = ndc2s.modify(ndc);

            if (!std::isfinite(screen.x) || !std::isfinite(screen.y) ||
                !std::isfinite(screen.z) || !std::isfinite(invW))
                return false;

            result = Vec3(screen.x, screen.y, screen.z * 0.5f + 0.5f);
            return true;
        };

        auto edgeFunction = [](const Vec3& a, const Vec3& b, float x, float y) -> float
        {
            return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
        };

        for (size_t patchIndex = 0; patchIndex < this->__patches.size(); ++patchIndex)
        {
            const Patch& patch = this->__patches[patchIndex];

            Vec3 screen[3];
            float invW[3];

            bool valid = true;

            for (size_t i = 0; i < 3; ++i)
            {
                if (!transformVertex(patch.vertices[i], screen[i], invW[i]))
                {
                    valid = false;
                    break;
                }
            }

            if (!valid)
                continue;

            const Vec3& a = screen[0];
            const Vec3& b = screen[1];
            const Vec3& c = screen[2];

            float area = edgeFunction(a, b, c.x, c.y);

            if (!std::isfinite(area) || std::abs(area) < EPSILON)
                continue;

            int minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
            int maxX = std::min(static_cast<int>(width) - 1,
                static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));

            int minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
            int maxY = std::min(static_cast<int>(height) - 1,
                static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));

            if (minX > maxX || minY > maxY)
                continue;

            const Vec3& color0 = vertexColors[patchIndex][0];
            const Vec3& color1 = vertexColors[patchIndex][1];
            const Vec3& color2 = vertexColors[patchIndex][2];

            for (int y = minY; y <= maxY; ++y)
            {
                for (int x = minX; x <= maxX; ++x)
                {
                    float px = x + 0.5f;
                    float py = y + 0.5f;

                    // Барицентрические координаты в экранном пространстве
                    float w0 = edgeFunction(b, c, px, py) / area;
                    float w1 = edgeFunction(c, a, px, py) / area;
                    float w2 = 1.f - w0 - w1;

                    if (w0 < -EPSILON || w1 < -EPSILON || w2 < -EPSILON)
                        continue;

                    // Глубина интерполируется линейно в экранном пространстве
                    float depth = w0 * a.z + w1 * b.z + w2 * c.z;

                    if (!std::isfinite(depth) || depth < 0.f || depth > 1.f)
                        continue;

                    if (!buffer.testAndSet(x, y, depth))
                        continue;

                    // Перспективно-корректная интерполяция цвета
                    float p0 = w0 * invW[0];
                    float p1 = w1 * invW[1];
                    float p2 = w2 * invW[2];
                    float pSum = p0 + p1 + p2;

                    if (std::abs(pSum) <= EPSILON)
                        continue;

                    p0 /= pSum;
                    p1 /= pSum;
                    p2 /= pSum;

                    Vec3 color(
                        color0.x * p0 + color1.x * p1 + color2.x * p2,
                        color0.y * p0 + color1.y * p1 + color2.y * p2,
                        color0.z * p0 + color1.z * p1 + color2.z * p2
                    );

                    buffer.setPixel(x, y, color);
                }
            }
        }
    }
    void Radiosity::subdivisions(size_t value) noexcept
    {
        this->__subdivisions = std::max<size_t>(1, value);
    }

    size_t Radiosity::subdivisions() const noexcept
    {
        return this->__subdivisions;
    }

    void Radiosity::maxIterations(size_t value) noexcept
    {
        this->__maxIterations = std::max<size_t>(1, value);
    }

    size_t Radiosity::maxIterations() const noexcept
    {
        return this->__maxIterations;
    }

    void Radiosity::energyThreshold(float value) noexcept
    {
        this->__energyThreshold = std::max(0.f, value);
    }

    float Radiosity::energyThreshold() const noexcept
    {
        return this->__energyThreshold;
    }
}
