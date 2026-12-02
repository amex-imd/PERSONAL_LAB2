
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_opengl3.h"

#include "math/vec.h"
#include "math/mat.h"
#include "math/trans.h"
#include "consts/consts.h"

#include "pull/scene.h"
#include "cam/cam.h"

#include "proj/persProj.h"
#include "proj/parrProj.h"

#include "render/buf.h"
#include "render/renderContext.h"
#include "render/barycentricRasterizer.h"
#include "render/backwardRayTracing.h"
#include "render/radiosity.h"

#include "render/lambertLighting.h"
#include "render/phongLighting.h"
#include "render/blinnPhongLighting.h"

#include "ray/triangleIntersect.h"

#include "light/ilight.h"
#include "light/ambientLight.h"
#include "light/directionalLight.h"
#include "light/pointLight.h"
#include "light/spotLight.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

using namespace IMD;

namespace {

constexpr int BUFFER_WIDTH = 1280;
constexpr int BUFFER_HEIGHT = 720;

constexpr float DEG_TO_RAD = IMD::D2R;
constexpr float RAD_TO_DEG = IMD::R2D;

// ============================================================
// LIGHT HELPERS
// ============================================================

const char* lightTypeName(LightType type)
{
    switch (type) {
        case LightType::Ambient: return "Ambient";
        case LightType::Directional: return "Directional";
        case LightType::Point: return "Point";
        case LightType::Spot: return "Spot";
    }

    return "Unknown";
}

std::unique_ptr<ILight> createLight(LightType type)
{
    switch (type) {
        case LightType::Ambient:
            return std::make_unique<AmbientLight>(Vec3(1.f, 1.f, 1.f), 0.2f);

        case LightType::Directional:
            return std::make_unique<DirectionalLight>(Vec3(0.f, -1.f, 0.f), Vec3(1.f, 1.f, 1.f), 1.f);

        case LightType::Point:
            return std::make_unique<PointLight>(Vec3(0.f, 2.f, 2.f), 10.f, Vec3(1.f, 0.85f, 0.65f), 1.f);

        case LightType::Spot:
            return std::make_unique<SpotLight>(Vec3(0.f, 2.f, 2.f), Vec3(0.f, -1.f, -1.f), 10.f, 20.f * DEG_TO_RAD, 30.f * DEG_TO_RAD, Vec3(1.f, 1.f, 1.f), 1.f);
    }

    return nullptr;
}

// ============================================================
// EDITOR STATE
// ============================================================

struct EditorState {
    char modelPath[1024] = "assets/models/cube.obj";

    std::string loadedModel = "No model loaded";
    std::string message = "Ready";

    float position[3] = {0.f, 0.f, 0.f};
    float rotation[3] = {0.f, 0.f, 0.f};
    float scaleValue = 1.f;

    float cameraPosition[3] = {0.f, 0.f, 5.f};
    float cameraRotation[3] = {0.f, -90.f, 0.f};

    bool perspective = true;

    float fov = 60.f;
    float nearPlane = 0.1f;
    float farPlane = 100.f;
    float orthoSize = 5.f;

    // 0 - Vertices, 1 - Wireframe, 2 - Solid, 3 - Shaded
    int renderMode = 3;

    // 0 - Lambert, 1 - Phong, 2 - Blinn-Phong
    int lightingModel = 2;

    bool multithreading = true;

    float background[3] = {0.05f, 0.05f, 0.07f};

    size_t vertexCount = 0;
    size_t triangleCount = 0;

    bool modelLoaded = false;

    int newLightType = 2;
    int selectedLight = -1;

    // 0 - Backward, 1 - Radiosity
    int rayTracingMode = 0;

    bool rayTracingRequested = false;

    // Backward ray tracing
    int backwardReflectionDepth = 3;
    bool backwardShadows = true;

    // Radiosity
    int radiositySubdivisions = 64;
    int radiosityMaxIterations = 256;
    float radiosityEnergyThreshold = 0.000001f;
};

// ============================================================
// TRANSFORM
// ============================================================

Mat4 makeModelMatrix(const EditorState& state)
{
    float rx(state.rotation[0] * DEG_TO_RAD);
    float ry(state.rotation[1] * DEG_TO_RAD);
    float rz(state.rotation[2] * DEG_TO_RAD);

    return scale(state.scaleValue) *
           rotateX(rx) *
           rotateY(ry) *
           rotateZ(rz) *
           transfer(Vec3(state.position[0], state.position[1], state.position[2]));
}

// ============================================================
// MATRIX INVERSE
// ============================================================

bool inverseMatrix(const Mat4& source, Mat4& result)
{
    float matrix[4][8] = {};

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col)
            matrix[row][col] = source(row, col);

        matrix[row][row + 4] = 1.f;
    }

    for (int col = 0; col < 4; ++col) {
        int pivotRow(col);

        for (int row = col + 1; row < 4; ++row) {
            if (std::abs(matrix[row][col]) > std::abs(matrix[pivotRow][col]))
                pivotRow = row;
        }

        if (std::abs(matrix[pivotRow][col]) <= 1e-8f)
            return false;

        if (pivotRow != col) {
            for (int i = 0; i < 8; ++i)
                std::swap(matrix[col][i], matrix[pivotRow][i]);
        }

        float pivot(matrix[col][col]);

        for (int i = 0; i < 8; ++i)
            matrix[col][i] /= pivot;

        for (int row = 0; row < 4; ++row) {
            if (row == col) continue;

            float factor(matrix[row][col]);

            for (int i = 0; i < 8; ++i)
                matrix[row][i] -= factor * matrix[col][i];
        }
    }

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col)
            result(row, col) = matrix[row][col + 4];
    }

    return true;
}

// ============================================================
// WORLD GEOMETRY
// ============================================================

bool transformGeometry(const Scene& scene, const Mat4& modelMatrix, std::vector<Vec3>& worldVertices, std::vector<Vec3>& worldNormals)
{
    const std::vector<Vec3>& vertices(scene.vertices());
    const std::vector<Vec3>& normals(scene.normals());

    worldVertices.clear();
    worldNormals.clear();

    worldVertices.reserve(vertices.size());
    worldNormals.reserve(normals.size());

    for (const Vec3& vertex : vertices) {
        Vec4 transformed(Vec4(vertex, 1.f) * modelMatrix);

        if (!std::isfinite(transformed.w) || std::abs(transformed.w) <= 1e-8f)
            return false;

        Vec3 worldPosition(
            transformed.x / transformed.w,
            transformed.y / transformed.w,
            transformed.z / transformed.w
        );

        if (!std::isfinite(worldPosition.x) || !std::isfinite(worldPosition.y) || !std::isfinite(worldPosition.z))
            return false;

        worldVertices.push_back(worldPosition);
    }

    Mat4 inverse;
    if (!inverseMatrix(modelMatrix, inverse))
        return false;

    Mat4 normalMatrix;

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col)
            normalMatrix(row, col) = inverse(col, row);
    }

    for (const Vec3& normal : normals) {
        Vec4 transformed(Vec4(normal, 0.f) * normalMatrix);

        Vec3 worldNormal(transformed.x, transformed.y, transformed.z);

        if (worldNormal.length() > 1e-8f)
            worldNormal = worldNormal.normalize();

        worldNormals.push_back(worldNormal);
    }

    return true;
}

// ============================================================
// CAMERA AUTO FOCUS
// ============================================================

bool focusCameraOnScene(EditorState& state, const Scene& scene)
{
    const auto& vertices(scene.vertices());

    if (vertices.empty())
        return false;

    Mat4 modelMatrix(makeModelMatrix(state));

    Vec4 first(Vec4(vertices[0], 1.f) * modelMatrix);

    if (!std::isfinite(first.w) || std::abs(first.w) < 1e-6f)
        return false;

    float minX(first.x / first.w);
    float minY(first.y / first.w);
    float minZ(first.z / first.w);

    float maxX(minX);
    float maxY(minY);
    float maxZ(minZ);

    for (size_t i = 1; i < vertices.size(); ++i) {
        Vec4 point(Vec4(vertices[i], 1.f) * modelMatrix);

        if (!std::isfinite(point.w) || std::abs(point.w) < 1e-6f)
            continue;

        float x(point.x / point.w);
        float y(point.y / point.w);
        float z(point.z / point.w);

        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
            continue;

        minX = std::min(minX, x);
        minY = std::min(minY, y);
        minZ = std::min(minZ, z);

        maxX = std::max(maxX, x);
        maxY = std::max(maxY, y);
        maxZ = std::max(maxZ, z);
    }

    Vec3 center((minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f);

    float dx(maxX - minX);
    float dy(maxY - minY);
    float dz(maxZ - minZ);

    float radius(std::max(0.01f, 0.5f * std::sqrt(dx * dx + dy * dy + dz * dz)));

    float fovY(std::clamp(state.fov, 20.f, 120.f) * DEG_TO_RAD);
    float aspect(static_cast<float>(BUFFER_WIDTH) / BUFFER_HEIGHT);

    float fovX(2.f * std::atan(std::tan(fovY * 0.5f) * aspect));
    float halfFov(std::min(fovX * 0.5f, fovY * 0.5f));
    float distance(radius / std::sin(halfFov) * 1.15f);

    state.cameraPosition[0] = center.x;
    state.cameraPosition[1] = center.y;
    state.cameraPosition[2] = center.z + distance;

    state.cameraRotation[0] = 0.f;
    state.cameraRotation[1] = -90.f;
    state.cameraRotation[2] = 0.f;

    state.nearPlane = std::max(0.01f, distance - radius * 1.2f);
    state.farPlane = std::max(100.f, distance + radius * 3.f);
    state.orthoSize = std::max(0.1f, radius * 1.15f);

    return true;
}

// ============================================================
// CAMERA UPDATE
// ============================================================

void updateCamera(Cam& camera, const EditorState& state)
{
    camera.position(Vec3(state.cameraPosition[0], state.cameraPosition[1], state.cameraPosition[2]));

    camera.rotation(
        state.cameraRotation[0] * DEG_TO_RAD,
        state.cameraRotation[1] * DEG_TO_RAD,
        state.cameraRotation[2] * DEG_TO_RAD
    );
}

// ============================================================
// LOAD MODEL
// ============================================================

void loadModel(EditorState& state, Scene& scene)
{
    std::filesystem::path path(state.modelPath);
    std::error_code error;

    if (!std::filesystem::exists(path, error) || error) {
        state.message = "File not found: " + path.string();
        return;
    }

    if (!std::filesystem::is_regular_file(path, error) || error) {
        state.message = "Path is not a regular file";
        return;
    }

    try {
        Scene loadedScene;
        loadedScene.loadObjFile(state.modelPath);

        size_t vertices(loadedScene.vertices().size());
        size_t triangles(loadedScene.triangles().size());

        if (vertices == 0 || triangles == 0) {
            state.message = "OBJ contains no usable geometry";
            return;
        }

        scene = std::move(loadedScene);

        state.loadedModel = path.string();
        state.message = "Model loaded successfully";
        state.vertexCount = vertices;
        state.triangleCount = triangles;
        state.modelLoaded = true;

        for (int i = 0; i < 3; ++i) {
            state.position[i] = 0.f;
            state.rotation[i] = 0.f;
        }

        state.scaleValue = 1.f;
    }
    catch (const std::exception& exception) {
        state.message = std::string("OBJ loading error: ") + exception.what();
    }
    catch (...) {
        state.message = "Unknown OBJ loading error";
    }
}

// ============================================================
// PIXEL CONVERSION
// ============================================================

void updatePixels(const Buf& buffer, std::vector<unsigned char>& pixels)
{
    for (int y = 0; y < buffer.height(); ++y) {
        for (int x = 0; x < buffer.width(); ++x) {
            Vec3 color(buffer.getPixel(x, y));

            size_t index((static_cast<size_t>(y) * buffer.width() + x) * 4);

            pixels[index + 0] = static_cast<unsigned char>(std::clamp(color.x, 0.f, 1.f) * 255.f);
            pixels[index + 1] = static_cast<unsigned char>(std::clamp(color.y, 0.f, 1.f) * 255.f);
            pixels[index + 2] = static_cast<unsigned char>(std::clamp(color.z, 0.f, 1.f) * 255.f);
            pixels[index + 3] = 255;
        }
    }
}

// ============================================================
// SAVE IMAGE
// ============================================================

bool savePPM(const Buf& buffer, const std::string& filepath)
{
    std::ofstream file(filepath, std::ios::binary);

    if (!file.is_open())
        return false;

    file << "P6\n";
    file << buffer.width() << " " << buffer.height() << "\n";
    file << "255\n";

    for (int y = 0; y < buffer.height(); ++y) {
        for (int x = 0; x < buffer.width(); ++x) {
            Vec3 color(buffer.getPixel(x, y));

            unsigned char pixel[3] = {
                static_cast<unsigned char>(std::clamp(color.x, 0.f, 1.f) * 255.f),
                static_cast<unsigned char>(std::clamp(color.y, 0.f, 1.f) * 255.f),
                static_cast<unsigned char>(std::clamp(color.z, 0.f, 1.f) * 255.f)
            };

            file.write(reinterpret_cast<const char*>(pixel), 3);
        }
    }

    return file.good();
}

// ============================================================
// LIGHT GIZMOS
// ============================================================

struct ScreenPoint {
    int x = 0;
    int y = 0;
    bool valid = false;
};

ScreenPoint projectToScreen(const Vec3& worldPosition, const Cam& camera, const IProj& projection)
{
    Vec4 world(worldPosition, 1.f);
    Vec4 view(world * camera.viewMat());
    Vec4 clip(view * projection.projMat());

    if (!std::isfinite(clip.x) || !std::isfinite(clip.y) || !std::isfinite(clip.z) || !std::isfinite(clip.w) || clip.w <= 1e-6f)
        return {};

    float ndcX(clip.x / clip.w);
    float ndcY(clip.y / clip.w);
    float ndcZ(clip.z / clip.w);

    if (!std::isfinite(ndcX) || !std::isfinite(ndcY) || !std::isfinite(ndcZ))
        return {};

    if (ndcX < -1.2f || ndcX > 1.2f || ndcY < -1.2f || ndcY > 1.2f || ndcZ < -1.2f || ndcZ > 1.2f)
        return {};

    ScreenPoint result;

    result.x = static_cast<int>((ndcX * 0.5f + 0.5f) * BUFFER_WIDTH);
    result.y = static_cast<int>((ndcY * 0.5f + 0.5f) * BUFFER_HEIGHT);

    result.valid = result.x >= 0 && result.y >= 0 && result.x < BUFFER_WIDTH && result.y < BUFFER_HEIGHT;

    return result;
}

void putPixelSafe(Buf& buffer, int x, int y, const Vec3& color)
{
    if (x < 0 || y < 0 || x >= buffer.width() || y >= buffer.height())
        return;

    buffer.setPixel(x, y, color);
}

void drawLine2D(Buf& buffer, int x0, int y0, int x1, int y1, const Vec3& color)
{
    int dx(std::abs(x1 - x0));
    int dy(std::abs(y1 - y0));
    int steps(std::max(dx, dy));

    if (steps == 0) {
        putPixelSafe(buffer, x0, y0, color);
        return;
    }

    for (int i = 0; i <= steps; ++i) {
        float t(static_cast<float>(i) / steps);

        int x(static_cast<int>(x0 + (x1 - x0) * t));
        int y(static_cast<int>(y0 + (y1 - y0) * t));

        putPixelSafe(buffer, x, y, color);
    }
}

void drawCircle(Buf& buffer, int centerX, int centerY, int radius, const Vec3& color)
{
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            if (x * x + y * y > radius * radius)
                continue;

            putPixelSafe(buffer, centerX + x, centerY + y, color);
        }
    }
}

void drawLightMarker(Buf& buffer, const ILight& light, const Cam& camera, const IProj& projection)
{
    if (!light.enabled())
        return;

    Vec3 position;

    if (const auto* point = dynamic_cast<const PointLight*>(&light))
        position = point->position();
    else if (const auto* spot = dynamic_cast<const SpotLight*>(&light))
        position = spot->position();
    else if (dynamic_cast<const DirectionalLight*>(&light))
        position = Vec3(0.f, 0.f, 0.f);
    else
        return;

    ScreenPoint center(projectToScreen(position, camera, projection));

    if (!center.valid)
        return;

    Vec3 markerColor(light.color());

    markerColor.x = std::clamp(markerColor.x, 0.f, 1.f);
    markerColor.y = std::clamp(markerColor.y, 0.f, 1.f);
    markerColor.z = std::clamp(markerColor.z, 0.f, 1.f);

    drawCircle(buffer, center.x, center.y, 8, Vec3(0.f, 0.f, 0.f));
    drawCircle(buffer, center.x, center.y, 5, markerColor);
    drawCircle(buffer, center.x, center.y, 2, Vec3(1.f, 1.f, 1.f));

    Vec3 direction;
    bool hasDirection(false);

    if (const auto* directional = dynamic_cast<const DirectionalLight*>(&light)) {
        direction = directional->direction();
        hasDirection = true;
    }
    else if (const auto* spot = dynamic_cast<const SpotLight*>(&light)) {
        direction = spot->direction();
        hasDirection = true;
    }

    if (!hasDirection || direction.length() <= EPSILON)
        return;

    direction = direction.normalize();

    ScreenPoint end(projectToScreen(position + direction * 1.5f, camera, projection));

    if (!end.valid)
        return;

    Vec3 lineColor(1.f, 1.f, 0.2f);

    drawLine2D(buffer, center.x, center.y, end.x, end.y, lineColor);
    drawCircle(buffer, end.x, end.y, 3, lineColor);
}

void drawLightGizmos(Buf& buffer, const std::vector<std::unique_ptr<ILight>>& lights, const Cam& camera, const IProj& projection)
{
    for (const auto& light : lights) {
        if (!light)
            continue;

        drawLightMarker(buffer, *light, camera, projection);
    }
}

// ============================================================
// LIGHT EDITOR PANEL
// ============================================================

void drawLightPanel(EditorState& state, std::vector<std::unique_ptr<ILight>>& lights)
{
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("LIGHTS");
    ImGui::Separator();

    ImGui::Text("Sources: %zu", lights.size());

    const char* lightTypes[] = {"Ambient", "Directional", "Point", "Spot"};

    ImGui::Combo("New light type", &state.newLightType, lightTypes, IM_ARRAYSIZE(lightTypes));

    if (ImGui::Button("Add light", ImVec2(-1.f, 28.f))) {
        LightType type(static_cast<LightType>(state.newLightType));

        lights.push_back(createLight(type));

        state.selectedLight = static_cast<int>(lights.size()) - 1;
        state.message = std::string(lightTypeName(type)) + " light added";
    }

    if (lights.empty()) {
        ImGui::TextDisabled("No light sources");
        state.selectedLight = -1;
        return;
    }

    if (state.selectedLight >= static_cast<int>(lights.size()))
        state.selectedLight = static_cast<int>(lights.size()) - 1;

    if (state.selectedLight < 0)
        state.selectedLight = 0;

    ImGui::Spacing();
    ImGui::Text("Source list");

    for (int i = 0; i < static_cast<int>(lights.size()); ++i) {
        if (!lights[i])
            continue;

        std::string label(std::string(lightTypeName(lights[i]->type())) + " #" + std::to_string(i + 1));

        if (ImGui::Selectable(label.c_str(), state.selectedLight == i))
            state.selectedLight = i;
    }

    if (state.selectedLight < 0 || state.selectedLight >= static_cast<int>(lights.size()))
        return;

    ILight* light(lights[state.selectedLight].get());

    if (!light)
        return;

    ImGui::Spacing();
    ImGui::Separator();

    ImGui::Text("Selected: %s", lightTypeName(light->type()));

    bool enabled(light->enabled());

    if (ImGui::Checkbox("Enabled", &enabled))
        light->setEnabled(enabled);

    float color[3] = {
        light->color().x,
        light->color().y,
        light->color().z
    };

    if (ImGui::ColorEdit3("Color", color))
        light->setColor(Vec3(color[0], color[1], color[2]));

    float intensity(light->intensity());

    if (ImGui::DragFloat("Intensity", &intensity, 0.01f, 0.f, 100.f))
        light->setIntensity(std::max(0.f, intensity));

    if (auto* directional = dynamic_cast<DirectionalLight*>(light)) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("DIRECTION");

        float direction[3] = {
            directional->direction().x,
            directional->direction().y,
            directional->direction().z
        };

        if (ImGui::DragFloat3("Direction##light", direction, 0.02f))
            directional->direction(Vec3(direction[0], direction[1], direction[2]));

        if (ImGui::Button("Reset direction"))
            directional->direction(Vec3(0.f, -1.f, 0.f));
    }

    if (auto* point = dynamic_cast<PointLight*>(light)) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("POSITION");

        float position[3] = {
            point->position().x,
            point->position().y,
            point->position().z
        };

        if (ImGui::DragFloat3("Position##point", position, 0.05f))
            point->position(Vec3(position[0], position[1], position[2]));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("ATTENUATION");

        float range(point->range());

        if (ImGui::DragFloat("Range", &range, 0.1f, 0.1f, 1000.f))
            point->range(std::max(0.1f, range));
    }

    if (auto* spot = dynamic_cast<SpotLight*>(light)) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("POSITION");

        float position[3] = {
            spot->position().x,
            spot->position().y,
            spot->position().z
        };

        if (ImGui::DragFloat3("Position##spot", position, 0.05f))
            spot->position(Vec3(position[0], position[1], position[2]));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("DIRECTION");

        float direction[3] = {
            spot->direction().x,
            spot->direction().y,
            spot->direction().z
        };

        if (ImGui::DragFloat3("Direction##spot", direction, 0.02f))
            spot->direction(Vec3(direction[0], direction[1], direction[2]));

        if (ImGui::Button("Reset direction##spot"))
            spot->direction(Vec3(0.f, -1.f, 0.f));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("ATTENUATION");

        float range(spot->range());

        if (ImGui::DragFloat("Range##spot", &range, 0.1f, 0.1f, 1000.f))
            spot->range(std::max(0.1f, range));

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("SPOT PARAMETERS");

        float inner(spot->innerAngle() * RAD_TO_DEG);
        float outer(spot->outerAngle() * RAD_TO_DEG);

        if (ImGui::SliderFloat("Inner angle", &inner, 0.f, 89.f, "%.1f deg")) {
            inner = std::min(inner, outer);
            spot->innerAngle(inner * DEG_TO_RAD);
        }

        if (ImGui::SliderFloat("Outer angle", &outer, 0.f, 89.f, "%.1f deg")) {
            outer = std::max(outer, inner);
            spot->outerAngle(outer * DEG_TO_RAD);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button("Remove selected light", ImVec2(-1.f, 28.f))) {
        int index(state.selectedLight);

        if (index >= 0 && index < static_cast<int>(lights.size())) {
            lights.erase(lights.begin() + index);

            state.selectedLight = lights.empty()
                ? -1
                : std::min(index, static_cast<int>(lights.size()) - 1);

            state.message = "Light removed";
        }
    }

    if (ImGui::Button("Remove all lights", ImVec2(-1.f, 25.f))) {
        lights.clear();
        state.selectedLight = -1;
        state.message = "All lights removed";
    }
}

// ============================================================
// LEFT PANEL
// ============================================================

void drawScenePanel(EditorState& state, Scene& scene)
{
    ImGui::Text("SCENE");
    ImGui::Separator();

    ImGui::Text("Model path");
    ImGui::InputText("##model_path", state.modelPath, sizeof(state.modelPath));

    if (ImGui::Button("Load OBJ", ImVec2(-1.f, 30.f)))
        loadModel(state, scene);

    ImGui::Spacing();
    ImGui::Text("Loaded model:");
    ImGui::TextWrapped("%s", state.loadedModel.c_str());

    ImGui::Spacing();
    ImGui::Text("Vertices: %zu", scene.vertices().size());
    ImGui::Text("Triangles: %zu", scene.triangles().size());

    ImGui::Separator();
    ImGui::Text("Scene actions");

    if (ImGui::Button("Clear scene", ImVec2(-1.f, 30.f))) {
        scene.clear();

        state.loadedModel = "No model loaded";
        state.message = "Scene cleared";
        state.vertexCount = 0;
        state.triangleCount = 0;
        state.modelLoaded = false;
    }

    ImGui::Spacing();
    ImGui::Separator();

    ImGui::Text("Renderer");
    ImGui::TextDisabled("Software renderer");

    ImGui::Spacing();
    ImGui::Text("Buffer: %d x %d", BUFFER_WIDTH, BUFFER_HEIGHT);
}

// ============================================================
// RIGHT PANEL
// ============================================================

void drawTransformPanel(EditorState& state, std::vector<std::unique_ptr<ILight>>& lights)
{
    ImGui::Text("TRANSFORM");
    ImGui::Separator();

    ImGui::Text("Position");

    if (ImGui::DragFloat3("Position", state.position, 0.05f))
        state.message = "Model position changed";

    ImGui::Spacing();
    ImGui::Text("Rotation");

    if (ImGui::DragFloat3("Rotation", state.rotation, 1.f, -360.f, 360.f, "%.1f deg"))
        state.message = "Model rotation changed";

    ImGui::Spacing();
    ImGui::Text("Scale");

    if (ImGui::DragFloat("Uniform scale", &state.scaleValue, 0.01f, 0.01f, 100.f))
        state.message = "Model scale changed";

    if (ImGui::Button("Reset transform", ImVec2(-1.f, 25.f))) {
        for (int i = 0; i < 3; ++i) {
            state.position[i] = 0.f;
            state.rotation[i] = 0.f;
        }

        state.scaleValue = 1.f;
        state.message = "Model transform reset";
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("CAMERA");

    if (ImGui::DragFloat3("Camera position", state.cameraPosition, 0.05f))
        state.message = "Camera position changed";

    if (ImGui::DragFloat3("Camera rotation", state.cameraRotation, 1.f, -360.f, 360.f, "%.1f deg"))
        state.message = "Camera rotation changed";

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("PROJECTION");

    if (ImGui::RadioButton("Perspective", state.perspective))
        state.perspective = true;

    if (ImGui::RadioButton("Orthographic", !state.perspective))
        state.perspective = false;

    if (state.perspective)
        ImGui::SliderFloat("FOV", &state.fov, 20.f, 120.f, "%.1f deg");
    else
        ImGui::SliderFloat("Ortho size", &state.orthoSize, 0.1f, 100.f);

    ImGui::DragFloat("Near plane", &state.nearPlane, 0.01f, 0.01f, 100.f);
    ImGui::DragFloat("Far plane", &state.farPlane, 1.f, 10.f, 10000.f);

    if (state.farPlane <= state.nearPlane)
        state.farPlane = state.nearPlane + 1.f;

    // Настройки рендеринга

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("RENDER SETTINGS");

    const char* modes[] = {"Vertices", "Wireframe", "Solid", "Shaded"};

    ImGui::Combo("Render mode", &state.renderMode, modes, IM_ARRAYSIZE(modes));
    ImGui::Checkbox("Multithreading", &state.multithreading);

    ImGui::Spacing();
    ImGui::ColorEdit3("Background", state.background);

    // Модель освещения

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("LIGHTING");

    const char* lightingModels[] = {"Lambert", "Phong", "Blinn-Phong"};

    if (ImGui::Combo("Lighting model", &state.lightingModel, lightingModels, IM_ARRAYSIZE(lightingModels))) {
        switch (state.lightingModel) {
            case 0: state.message = "Lambert lighting selected"; break;
            case 1: state.message = "Phong lighting selected"; break;
            case 2: state.message = "Blinn-Phong lighting selected"; break;
        }
    }

    ImGui::TextDisabled("Lighting is applied in Shaded render mode");

    // Обратная трассировка и Radiosity

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("GLOBAL ILLUMINATION");

    const char* modesGI[] = {
        "Backward ray tracing",
        "Radiosity"
    };

    ImGui::Combo("Method", &state.rayTracingMode, modesGI, IM_ARRAYSIZE(modesGI));

    if (state.rayTracingMode == 0) {
        ImGui::SliderInt("Reflection depth", &state.backwardReflectionDepth, 0, 8);
        ImGui::Checkbox("Shadows", &state.backwardShadows);
    }
    else {
        ImGui::SliderInt("Patch subdivisions", &state.radiositySubdivisions, 1, 128);
        ImGui::SliderInt("Max iterations", &state.radiosityMaxIterations, 1, 20000);
        ImGui::DragFloat("Energy threshold", &state.radiosityEnergyThreshold, 0.000001f, 0.00000001f, 0.01f, "%.8f");
    }

    if (ImGui::Button("Render one frame", ImVec2(-1.f, 32.f)))
        state.rayTracingRequested = true;

    if (state.rayTracingMode == 0)
        ImGui::TextDisabled("Saves backward_ray_tracing.ppm");
    else
        ImGui::TextDisabled("Saves radiosity.ppm");

    drawLightPanel(state, lights);
}

// ============================================================
// VIEWPORT
// ============================================================

void drawViewport(GLuint texture)
{
    ImGui::Text("VIEWPORT");
    ImGui::Separator();

    ImVec2 available(ImGui::GetContentRegionAvail());

    float aspect(static_cast<float>(BUFFER_WIDTH) / BUFFER_HEIGHT);
    float width(available.x);
    float height(width / aspect);

    if (height > available.y) {
        height = available.y;
        width = height * aspect;
    }

    if (width <= 0.f || height <= 0.f)
        return;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (available.x - width) * 0.5f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (available.y - height) * 0.5f);

    ImGui::Image((ImTextureID)(intptr_t)texture, ImVec2(width, height), ImVec2(0.f, 1.f), ImVec2(1.f, 0.f));
}

} // namespace

// ============================================================
// MAIN
// ============================================================

int main(int, char**)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return -1;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window(SDL_CreateWindow("Cornish Room", 1440, 900, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE));

    if (!window) {
        SDL_Quit();
        return -1;
    }

    SDL_GLContext glContext(SDL_GL_CreateContext(window));

    if (!glContext) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    SDL_GL_MakeCurrent(window, glContext);
    SDL_GL_SetSwapInterval(1);

    // ImGui

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io(ImGui::GetIO());
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGuiStyle& style(ImGui::GetStyle());

    style.WindowRounding = 5.f;
    style.FrameRounding = 4.f;
    style.GrabRounding = 4.f;
    style.WindowBorderSize = 1.f;

    bool imguiSDLInitialized(ImGui_ImplSDL3_InitForOpenGL(window, glContext));
    bool imguiGLInitialized(ImGui_ImplOpenGL3_Init("#version 330 core"));

    if (!imguiSDLInitialized || !imguiGLInitialized) {
        if (imguiGLInitialized) ImGui_ImplOpenGL3_Shutdown();
        if (imguiSDLInitialized) ImGui_ImplSDL3_Shutdown();

        ImGui::DestroyContext();

        SDL_GL_DestroyContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return -1;
    }

    // ========================================================
    // ENGINE
    // ========================================================

    Scene scene;

    Cam camera;
    camera.position(Vec3(0.f, 0.f, 5.f));
    camera.rotation(0.f, -IMD::PI / 2.f, 0.f);

    PersProj perspectiveProjection;
    ParrProj orthographicProjection;

    Buf buffer(BUFFER_WIDTH, BUFFER_HEIGHT);

    LambertLighting lambertLighting;
    PhongLighting phongLighting;
    BlinnPhongLighting blinnPhongLighting;

    BarycentricRasterizer rasterizer;
    BackwardRayTracing backwardRayTracing;
    Radiosity radiosity;

    RenderSettings settings;
    EditorState editor;

    std::vector<std::unique_ptr<ILight>> lights;

    AmbientLight ambientAggregate;

    // ========================================================
    // OPENGL TEXTURE
    // ========================================================

    GLuint texture = 0;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, BUFFER_WIDTH, BUFFER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    std::vector<unsigned char> pixels(static_cast<size_t>(BUFFER_WIDTH) * BUFFER_HEIGHT * 4);

    // ========================================================
    // MAIN LOOP
    // ========================================================

    bool running(true);

    while (running) {
        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);

            if (event.type == SDL_EVENT_QUIT)
                running = false;

            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(window))
                running = false;
        }

        bool renderGI(editor.rayTracingRequested);
        editor.rayTracingRequested = false;

        const int giMode(editor.rayTracingMode);

        // Камера

        updateCamera(camera, editor);

        // Проекция

        float aspect(static_cast<float>(BUFFER_WIDTH) / BUFFER_HEIGHT);

        perspectiveProjection.fov = editor.fov * DEG_TO_RAD;
        perspectiveProjection.aspect = aspect;
        perspectiveProjection.zNear = editor.nearPlane;
        perspectiveProjection.zFar = editor.farPlane;

        orthographicProjection.left = -editor.orthoSize * aspect;
        orthographicProjection.right = editor.orthoSize * aspect;
        orthographicProjection.bottom = -editor.orthoSize;
        orthographicProjection.top = editor.orthoSize;
        orthographicProjection.zNear = editor.nearPlane;
        orthographicProjection.zFar = editor.farPlane;

        const IProj* projection(editor.perspective
            ? static_cast<const IProj*>(&perspectiveProjection)
            : static_cast<const IProj*>(&orthographicProjection));

        // Настройки рендеринга

        settings.mode = static_cast<RenderMode>(editor.renderMode);
        settings.multithreading = editor.multithreading;
        settings.clearColorBuffer = false;
        settings.clearDepthBuffer = false;

        buffer.clearColor(Vec3(editor.background[0], editor.background[1], editor.background[2]));
        buffer.clearDepth();

        Mat4 modelMatrix(makeModelMatrix(editor));

        // ====================================================
        // RENDER CONTEXT
        // ====================================================

        RenderContext context;

        context.scene = &scene;
        context.camera = &camera;
        context.projection = projection;
        context.buffer = &buffer;
        context.settings = &settings;
        context.modelMat = modelMatrix;

        // Источники света

        Vec3 ambientColor;
        bool hasAmbient(false);

        for (const auto& light : lights) {
            if (!light || !light->enabled())
                continue;

            switch (light->type()) {
                case LightType::Ambient: {
                    ambientColor.x += light->color().x * light->intensity();
                    ambientColor.y += light->color().y * light->intensity();
                    ambientColor.z += light->color().z * light->intensity();
                    hasAmbient = true;
                    break;
                }

                case LightType::Directional: {
                    if (const auto* directional = dynamic_cast<const DirectionalLight*>(light.get()))
                        context.directionalLights.push_back(directional);
                    break;
                }

                case LightType::Point: {
                    if (const auto* point = dynamic_cast<const PointLight*>(light.get()))
                        context.pointLights.push_back(point);
                    break;
                }

                case LightType::Spot: {
                    if (const auto* spot = dynamic_cast<const SpotLight*>(light.get()))
                        context.spotLights.push_back(spot);
                    break;
                }
            }
        }

        if (hasAmbient) {
            ambientAggregate.setColor(ambientColor);
            ambientAggregate.setIntensity(1.f);
            context.ambientLight = &ambientAggregate;
        }

        // ====================================================
        // LIGHTING MODEL
        // ====================================================

        switch (editor.lightingModel) {
            case 0:
                context.lightingModel = &lambertLighting;
                break;

            case 1:
                context.lightingModel = &phongLighting;
                break;

            case 2:
            default:
                context.lightingModel = &blinnPhongLighting;
                break;
        }

        rasterizer.lightingModel(context.lightingModel);

        // ====================================================
        // GLOBAL ILLUMINATION OR RASTERIZATION
        // ====================================================

        bool giCompleted(false);

        if (renderGI) {
            if (scene.triangles().empty()) {
                editor.message = "Cannot render: scene is empty";
            }
            else {
                std::vector<Vec3> worldVertices;
                std::vector<Vec3> worldNormals;

                if (!transformGeometry(scene, modelMatrix, worldVertices, worldNormals)) {
                    editor.message = "Rendering failed: invalid model transform";
                }
                else {
                    TriangleIntersector intersector(
                        &scene,
                        worldVertices.data(),
                        worldVertices.size(),
                        worldNormals.empty() ? nullptr : worldNormals.data(),
                        worldNormals.size()
                    );

                    context.rayIntersect = &intersector;

                    buffer.clearColor(Vec3(0.f, 0.f, 0.f));
                    buffer.clearDepth();

                    if (giMode == 0) {
                        // Backward ray tracing

                        backwardRayTracing.maxReflectionDepth(
                            static_cast<size_t>(std::max(0, editor.backwardReflectionDepth)));

                        backwardRayTracing.shadows(editor.backwardShadows);
                        backwardRayTracing.render(context);

                        if (savePPM(buffer, "backward_ray_tracing.ppm"))
                            editor.message = "Backward ray tracing saved: backward_ray_tracing.ppm";
                        else
                            editor.message = "Backward ray tracing completed, but saving failed";
                    }
                    else {
                        // Radiosity

                        radiosity.subdivisions(
                            static_cast<size_t>(std::max(1, editor.radiositySubdivisions)));

                        radiosity.maxIterations(
                            static_cast<size_t>(std::max(1, editor.radiosityMaxIterations)));

                        radiosity.energyThreshold(
                            std::max(0.f, editor.radiosityEnergyThreshold));

                        radiosity.render(context);

                        if (savePPM(buffer, "radiosity.ppm"))
                            editor.message = "Radiosity image saved: radiosity.ppm";
                        else
                            editor.message = "Radiosity completed, but saving failed";
                    }

                    giCompleted = true;
                }
            }
        }

        if (!giCompleted) {
            context.rayIntersect = nullptr;

            rasterizer.render(context);
            drawLightGizmos(buffer, lights, camera, *projection);
        }

        // ====================================================
        // UPLOAD FRAMEBUFFER
        // ====================================================

        updatePixels(buffer, pixels);

        glBindTexture(GL_TEXTURE_2D, texture);

        glTexSubImage2D(
            GL_TEXTURE_2D,
            0,
            0,
            0,
            BUFFER_WIDTH,
            BUFFER_HEIGHT,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            pixels.data()
        );

        // ====================================================
        // IMGUI FRAME
        // ====================================================

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGuiViewport* viewport(ImGui::GetMainViewport());

        ImVec2 origin(viewport->WorkPos);
        ImVec2 size(viewport->WorkSize);

        constexpr float LEFT_WIDTH = 260.f;
        constexpr float RIGHT_WIDTH = 330.f;
        constexpr float STATUS_HEIGHT = 25.f;

        float panelHeight(std::max(100.f, size.y - STATUS_HEIGHT));

        ImGuiWindowFlags panelFlags =
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoSavedSettings;

        // Левая панель

        ImGui::SetNextWindowPos(origin, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(LEFT_WIDTH, panelHeight), ImGuiCond_Always);

        ImGui::Begin("Scene panel", nullptr, panelFlags);
        drawScenePanel(editor, scene);
        ImGui::End();

        // Правая панель

        ImGui::SetNextWindowPos(ImVec2(origin.x + size.x - RIGHT_WIDTH, origin.y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(RIGHT_WIDTH, panelHeight), ImGuiCond_Always);

        ImGui::Begin("Properties", nullptr, panelFlags | ImGuiWindowFlags_AlwaysVerticalScrollbar);
        drawTransformPanel(editor, lights);
        ImGui::End();

        // Центральная область

        ImGui::SetNextWindowPos(ImVec2(origin.x + LEFT_WIDTH, origin.y), ImGuiCond_Always);

        ImGui::SetNextWindowSize(
            ImVec2(std::max(100.f, size.x - LEFT_WIDTH - RIGHT_WIDTH), panelHeight),
            ImGuiCond_Always
        );

        ImGui::Begin("Viewport", nullptr, panelFlags);
        drawViewport(texture);
        ImGui::End();

        // Строка состояния

        ImGui::SetNextWindowPos(ImVec2(origin.x, origin.y + size.y - STATUS_HEIGHT), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(size.x, STATUS_HEIGHT), ImGuiCond_Always);

        ImGui::Begin("Status", nullptr, panelFlags | ImGuiWindowFlags_NoTitleBar);
        ImGui::Text("%s", editor.message.c_str());
        ImGui::End();

        // ====================================================
        // PRESENT
        // ====================================================

        ImGui::Render();

        int displayWidth(0);
        int displayHeight(0);

        SDL_GetWindowSizeInPixels(window, &displayWidth, &displayHeight);

        glViewport(0, 0, displayWidth, displayHeight);

        glClearColor(0.08f, 0.08f, 0.09f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(window);
    }

    // ========================================================
    // CLEANUP
    // ========================================================

    glDeleteTextures(1, &texture);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);

    SDL_Quit();

    return 0;
}
