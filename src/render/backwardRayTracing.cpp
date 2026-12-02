#include "render/backwardRayTracing.h"
#include "render/parallel.h"
#include "ray/rayGen.h"
#include "render/shadow.h"

#include "math/vec.h"
#include "consts/consts.h"
#include "material/material.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace IMD {

namespace {

inline bool safeNormalize(const Vec3& v, Vec3& out) noexcept
{
    float len = v.length();
    if (!std::isfinite(len) || len <= EPSILON)
        return false;
    out = v / len;
    return true;
}

inline bool finiteVec3(const Vec3& v) noexcept
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// Детерминированное случайное значение [0, 1)
inline float hash01(size_t a, size_t b) noexcept
{
    size_t h = a * 0x9E3779B97F4A7C15ull ^ (b + 0x9E3779B97F4A7C15ull + (a << 6) + (a >> 2));
    h ^= h >> 33; h *= 0xFF51AFD7ED558CCDull; h ^= h >> 33;
    h *= 0xC4CEB9FE1A85EC53ull; h ^= h >> 33;
    return static_cast<float>(h & 0xFFFFFF) / static_cast<float>(0x1000000);
}

// Выбирает направление в полусфере по косинусному распределению
inline Vec3 cosineHemisphere(const Vec3& N, float u1, float u2) noexcept
{
    float r = std::sqrt(u1);
    float phi = 2.f * PI * u2;
    float x = r * std::cos(phi);
    float y = r * std::sin(phi);
    float z = std::sqrt(std::max(0.f, 1.f - u1));

    Vec3 up = (std::abs(N.x) > 0.9f) ? Vec3(0.f, 1.f, 0.f) : Vec3(1.f, 0.f, 0.f);
    Vec3 T;
    if (!safeNormalize(N.cross(up), T))
        return N;
    Vec3 B = N.cross(T);

    Vec3 dir = T * x + B * y + N * z;
    Vec3 out;
    if (!safeNormalize(dir, out))
        return N;
    return out;
}

// Приближение Френеля по Шлику
inline float fresnelSchlick(float cosTheta, float ior) noexcept
{
    float r0 = (1.f - ior) / (1.f + ior);
    r0 = r0 * r0;
    float m = std::clamp(1.f - cosTheta, 0.f, 1.f);
    float m2 = m * m;
    float m5 = m2 * m2 * m;
    return r0 + (1.f - r0) * m5;
}

// Цвет неба для лучей, не попавших в геометрию
inline Vec3 skyColor(const Vec3& direction) noexcept
{
    Vec3 dir;
    if (!safeNormalize(direction, dir))
        return Vec3(0.05f, 0.10f, 0.20f);

    float t = 0.5f * (dir.y + 1.f);
    Vec3 horizon(0.4f, 0.6f, 0.9f);
    Vec3 zenith(0.9f, 0.95f, 1.f); 
    return horizon * (1.f - t) + zenith * t;
}

// Прямое освещение

Vec3 shade(const RenderContext& context,
           const Vec3& position, const Vec3& normal,
           const Vec3& viewDir,
           size_t materialIndex, bool shadows)
{
    if (!context.scene)
        return Vec3();

    const Material* material = context.scene->material(materialIndex);
    if (!material)
        return Vec3();

    Vec3 N;
    if (!safeNormalize(normal, N))
        return material->emissionColor;

    Vec3 V;
    if (!safeNormalize(viewDir, V))
        V = N;

    Vec3 result = material->emissionColor;

    if (context.ambientLight && context.ambientLight->enabled()) {
        result += Vec3(
            material->ambientColor.x * context.ambientLight->color().x,
            material->ambientColor.y * context.ambientLight->color().y,
            material->ambientColor.z * context.ambientLight->color().z
        ) * context.ambientLight->intensity();
    }

    auto accumulate = [&](const ILight* light, const Vec3& L, float attenuation) {
        float NdotL = std::max(0.f, N.dot(L));
        if (NdotL <= 0.f)
            return;

        Vec3 diffuse = Vec3(
            material->diffuseColor.x * light->color().x,
            material->diffuseColor.y * light->color().y,
            material->diffuseColor.z * light->color().z
        ) * (NdotL * light->intensity() * attenuation);

        Vec3 H;
        float specFactor = 0.f;
        if (safeNormalize(L + V, H)) {
            float NdotH = std::max(0.f, N.dot(H));
            if (NdotH > 0.f)
                specFactor = std::pow(NdotH, std::max(material->shininess, 1.f));
        }

        Vec3 specular = Vec3(
            material->specularColor.x * light->color().x,
            material->specularColor.y * light->color().y,
            material->specularColor.z * light->color().z
        ) * (specFactor * light->intensity() * attenuation);

        result += diffuse + specular;
    };

    for (const DirectionalLight* light : context.directionalLights) {
        if (!light || !light->enabled()) continue;
        Vec3 L;
        if (!safeNormalize(-light->direction(), L)) continue;
        if (shadows && isShadowed(context, position, N, L, 1e30f)) continue;
        accumulate(light, L, 1.f);
    }

    for (const PointLight* light : context.pointLights) {
        if (!light || !light->enabled()) continue;
        Vec3 delta = light->position() - position;
        float distance = delta.length();
        float range = light->range();
        if (!std::isfinite(distance) || distance <= EPSILON ||
            range <= EPSILON || distance >= range) continue;
        Vec3 L;
        if (!safeNormalize(delta, L)) continue;
        float att = 1.f - distance / range;
        if (shadows && isShadowed(context, position, N, L, distance - EPSILON * 4.f)) continue;
        accumulate(light, L, att);
    }

    for (const SpotLight* light : context.spotLights) {
        if (!light || !light->enabled()) continue;
        Vec3 delta = light->position() - position;
        float distance = delta.length();
        float range = light->range();
        if (!std::isfinite(distance) || distance <= EPSILON ||
            range <= EPSILON || distance >= range) continue;
        Vec3 L;
        if (!safeNormalize(delta, L)) continue;
        Vec3 D;
        if (!safeNormalize(light->direction(), D)) continue;
        float cosAngle = D.dot(-L);
        float innerCos = std::cos(light->innerAngle());
        float outerCos = std::cos(light->outerAngle());
        if (cosAngle <= outerCos) continue;
        float spotFactor = 1.f;
        if (innerCos > outerCos)
            spotFactor = std::clamp((cosAngle - outerCos) / (innerCos - outerCos), 0.f, 1.f);
        if (shadows && isShadowed(context, position, N, L, distance - EPSILON * 4.f)) continue;
        accumulate(light, L, (1.f - distance / range) * spotFactor);
    }

    if (!finiteVec3(result))
        return material->emissionColor;

    return result;
}

// Рекурсивная трассировка луча

Vec3 trace(const RenderContext& context, const Ray& ray,
           size_t depth, size_t maxDepth, bool shadows,
           size_t diffuseSamples, float defaultIor,
           size_t seedX, size_t seedY)
{
    if (depth > maxDepth)
        return Vec3();

    Vec3 rayDir;
    if (!safeNormalize(ray.direction, rayDir))
        return Vec3();

    Hit hit;
    if (!context.rayIntersect->intersect(ray, EPSILON, 1e30f, hit)) {
        // Возвращает цвет неба при промахе
        return skyColor(rayDir);
    }

    if (!std::isfinite(hit.distance) || hit.distance <= EPSILON)
        return skyColor(rayDir);

    if (!finiteVec3(hit.position))
        return Vec3();

    // Разворачивает нормаль против направления луча
    Vec3 N = hit.normal;
    if (N.dot(rayDir) > 0.f)
        N = -N;

    Vec3 viewDir = -rayDir;

    // Прямое освещение
    Vec3 color = shade(context, hit.position, N, viewDir,
                       hit.materialIndex, shadows);

    const Material* material = context.scene
        ? context.scene->material(hit.materialIndex)
        : nullptr;

    if (!material || depth >= maxDepth)
        return color;

    float reflectivity = std::clamp(material->reflectivity, 0.f, 1.f);
    float opacity      = std::clamp(material->opacity, 0.f, 1.f);
    float transparency = 1.f - opacity;

    float ior = (material->opticalDensity > EPSILON)
        ? material->opticalDensity
        : defaultIor;

    // Зеркальное отражение
    if (reflectivity > EPSILON) {
        float dotDN = rayDir.dot(N);
        Vec3 reflectedDir = rayDir - N * (2.f * dotDN);

        Vec3 reflNorm;
        if (safeNormalize(reflectedDir, reflNorm)) {
            Vec3 origin = hit.position + N * 1e-3f;
            Vec3 reflected = trace(context, Ray(origin, reflNorm),
                                   depth + 1, maxDepth, shadows,
                                   diffuseSamples, defaultIor,
                                   seedX, seedY);

            // Добавляет отражённый цвет с учётом reflectivity
            color += reflected * reflectivity;
        }
    }

    // Преломлённый луч
    if (transparency > EPSILON && ior > EPSILON) {
        float n1 = 1.f;
        float n2 = ior;

        bool entering = (rayDir.dot(N) < 0.f);
        Vec3 n = entering ? N : -N;
        float eta = entering ? (n1 / n2) : (n2 / n1);

        float cosI = -rayDir.dot(n);
        float sin2T = eta * eta * (1.f - cosI * cosI);

        if (sin2T <= 1.f) {
            // Преломлённый луч
            float cosT = std::sqrt(std::max(0.f, 1.f - sin2T));
            Vec3 refractedDir = rayDir * eta + n * (eta * cosI - cosT);

            Vec3 refrNorm;
            if (safeNormalize(refractedDir, refrNorm)) {
                Vec3 origin = hit.position - n * 1e-3f;

                Vec3 refracted = trace(context, Ray(origin, refrNorm),
                                       depth + 1, maxDepth, shadows,
                                       diffuseSamples, defaultIor,
                                       seedX, seedY);

                float cosTheta = std::abs(cosI);
                float F = fresnelSchlick(cosTheta, ior);

                // Вклад преломления с учётом прозрачности и Френеля
                color += refracted * (transparency * (1.f - F));

                // Вклад отражения по Френелю
                Vec3 fresnelReflDir = rayDir - N * (2.f * rayDir.dot(N));
                Vec3 reflN;
                if (safeNormalize(fresnelReflDir, reflN)) {
                    Vec3 originR = hit.position + N * 1e-3f;
                    Vec3 fresnelColor = trace(context, Ray(originR, reflN),
                                              depth + 1, maxDepth, shadows,
                                              diffuseSamples, defaultIor,
                                              seedX, seedY);
                    color += fresnelColor * (transparency * F);
                }
            }
        } else {
            // Полное внутреннее отражение
            float dotDN = rayDir.dot(N);
            Vec3 reflectedDir = rayDir - N * (2.f * dotDN);

            Vec3 reflNorm;
            if (safeNormalize(reflectedDir, reflNorm)) {
                Vec3 origin = hit.position + N * 1e-3f;
                Vec3 reflected = trace(context, Ray(origin, reflNorm),
                                       depth + 1, maxDepth, shadows,
                                       diffuseSamples, defaultIor,
                                       seedX, seedY);
                color += reflected * transparency;
            }
        }
    }

    // Диффузное отражение
    if (diffuseSamples > 0 && material->diffuseColor.length() > EPSILON) {
        float diffuseWeight = (1.f - reflectivity) * opacity;

        if (diffuseWeight > EPSILON) {
            Vec3 diffuseAccum(0.f, 0.f, 0.f);
            size_t validSamples = 0;

            for (size_t s = 0; s < diffuseSamples; ++s) {
                float u1 = hash01(seedX * 73856093ull ^ seedY, s * 2 + 0);
                float u2 = hash01(seedX * 73856093ull ^ seedY, s * 2 + 1);

                Vec3 dir = cosineHemisphere(N, u1, u2);

                Vec3 origin = hit.position + N * 1e-3f;
                Vec3 sampleColor = trace(context, Ray(origin, dir),
                                         depth + 1, maxDepth, shadows,
                                         diffuseSamples, defaultIor,
                                         seedX ^ (s + 1), seedY ^ (s + 1));

                if (finiteVec3(sampleColor)) {
                    diffuseAccum += sampleColor;
                    validSamples++;
                }
            }

            if (validSamples > 0) {
                Vec3 avg = diffuseAccum / static_cast<float>(validSamples);
                Vec3 tint = material->diffuseColor;
                color += Vec3(
                    avg.x * tint.x * diffuseWeight,
                    avg.y * tint.y * diffuseWeight,
                    avg.z * tint.z * diffuseWeight
                );
            }
        }
    }

    if (!finiteVec3(color))
        return Vec3();

    return color;
}

Vec3 clampColor(const Vec3& c)
{
    return Vec3(std::clamp(c.x, 0.f, 1.f),
                std::clamp(c.y, 0.f, 1.f),
                std::clamp(c.z, 0.f, 1.f));
}

} // namespace

void BackwardRayTracing::maxReflectionDepth(size_t depth) noexcept { this->__maxReflectionDepth = depth; }
size_t BackwardRayTracing::maxReflectionDepth() const noexcept { return this->__maxReflectionDepth; }

void BackwardRayTracing::shadows(bool enabled) noexcept { this->__shadows = enabled; }
bool BackwardRayTracing::shadows() const noexcept { return this->__shadows; }

void BackwardRayTracing::raysPerPixel(size_t rays) noexcept
{
    if (rays < 1) rays = 1;
    size_t n = static_cast<size_t>(std::sqrt(static_cast<float>(rays)) + 0.5f);
    if (n < 1) n = 1;
    this->__raysPerPixel = n * n;
}
size_t BackwardRayTracing::raysPerPixel() const noexcept { return this->__raysPerPixel; }

void BackwardRayTracing::diffuseSamples(size_t samples) noexcept { this->__diffuseSamples = samples; }
size_t BackwardRayTracing::diffuseSamples() const noexcept { return this->__diffuseSamples; }

void BackwardRayTracing::ior(float value) noexcept
{
    if (!std::isfinite(value) || value < 1.f) value = 1.f;
    this->__ior = value;
}
float BackwardRayTracing::ior() const noexcept { return this->__ior; }

void BackwardRayTracing::render(const RenderContext& context)
{
    if (!context.scene || !context.camera || !context.projection ||
        !context.buffer || !context.rayIntersect)
        return;

    Buf& buffer = *context.buffer;

    RenderSettings defaults;
    const RenderSettings& settings = context.settings ? *context.settings : defaults;

    const size_t width = static_cast<size_t>(buffer.width());
    const size_t height = static_cast<size_t>(buffer.height());

    if (width == 0 || height == 0)
        return;

    const Vec3 backgroundColor(0.05f, 0.10f, 0.20f);

    buffer.clearColor(backgroundColor);

    if (settings.clearDepthBuffer)
        buffer.clearDepth();

    const size_t workers = settings.multithreading ? hardwareThreadCount() : 1;

    const size_t tilesX = (width + TILE_SIZE - 1) / TILE_SIZE;
    const size_t tilesY = (height + TILE_SIZE - 1) / TILE_SIZE;
    const size_t tileCount = tilesX * tilesY;

    const size_t maxDepth = this->__maxReflectionDepth;
    const bool useShadows = this->__shadows;
    const size_t diffuseSamples = this->__diffuseSamples;
    float defaultIor = this->__ior;

    size_t n = static_cast<size_t>(std::sqrt(static_cast<float>(this->__raysPerPixel)) + 0.5f);
    if (n < 1) n = 1;
    const size_t raysPerPixel = n * n;
    float subStep = 1.f / static_cast<float>(n);
    float invRays = 1.f / static_cast<float>(raysPerPixel);

    parallelFor(tileCount, workers, [&](size_t tileIndex, size_t) {
        const size_t tileX = tileIndex % tilesX;
        const size_t tileY = tileIndex / tilesX;

        int minX = static_cast<int>(tileX * TILE_SIZE);
        int minY = static_cast<int>(tileY * TILE_SIZE);
        int maxX = std::min(minX + TILE_SIZE - 1, static_cast<int>(width) - 1);
        int maxY = std::min(minY + TILE_SIZE - 1, static_cast<int>(height) - 1);

        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                Vec3 accum(0.f, 0.f, 0.f);
                int hitCount = 0;

                for (size_t sy = 0; sy < n; ++sy) {
                    for (size_t sx = 0; sx < n; ++sx) {
                        float subX = static_cast<float>(x) + (static_cast<float>(sx) + 0.5f) * subStep;
                        float subY = static_cast<float>(y) + (static_cast<float>(sy) + 0.5f) * subStep;

                        Ray ray = primaryRaySubpixel(*context.camera,
                                                     *context.projection,
                                                     subX, subY,
                                                     width, height);

                        Vec3 c = trace(context, ray, 0, maxDepth, useShadows,
                                       diffuseSamples, defaultIor,
                                       static_cast<size_t>(x), static_cast<size_t>(y));
                        accum += c;

                        if (c.x != 0.f || c.y != 0.f || c.z != 0.f)
                            hitCount++;
                    }
                }

                // Смешивает цвет сцены с фоном
                float hitRatio = static_cast<float>(hitCount) * invRays;
                Vec3 color = accum * invRays + backgroundColor * (1.f - hitRatio);

                buffer.setPixel(x, y, clampColor(color));
            }
        }
    });
}

}