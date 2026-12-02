#include "ray/rayGen.h"
#include "consts/consts.h"
#include "proj/persProj.h"
#include "proj/parrProj.h"

#include <cmath>

namespace IMD {

namespace {

inline void pixelToNdcF(float px, float py, size_t width, size_t height,
                        float& ndcX, float& ndcY) noexcept
{
    ndcX = (2.f * px / static_cast<float>(width)) - 1.f;
    ndcY = 1.f - (2.f * py / static_cast<float>(height));
}

inline Vec3 ndcToViewDir(float ndcX, float ndcY, float fov, float aspect) noexcept
{
    float tanHalf = std::tan(fov * 0.5f);
    return Vec3(ndcX * tanHalf * aspect, ndcY * tanHalf, -1.f);
}

Ray makeRay(const Cam& camera, const IProj& projection,
            float px, float py, size_t width, size_t height) noexcept
{
    if (width == 0 || height == 0)
        return Ray(camera.position(), camera.front());

    float ndcX, ndcY;
    pixelToNdcF(px, py, width, height, ndcX, ndcY);

    Vec3 origin = camera.position();

    if (const auto* pers = dynamic_cast<const PersProj*>(&projection)) {
        float aspect = (pers->aspect > EPSILON)
            ? pers->aspect
            : static_cast<float>(width) / static_cast<float>(height);

        Vec3 viewDir = ndcToViewDir(ndcX, ndcY, pers->fov, aspect);

        Vec3 r = camera.right();
        Vec3 u = camera.up();
        Vec3 f = camera.front();

        Vec3 dirWorld = r * viewDir.x + u * viewDir.y + f * (-viewDir.z);
        float len = dirWorld.length();
        if (!std::isfinite(len) || len <= EPSILON)
            return Ray(origin, f);

        return Ray(origin, dirWorld / len);
    }

    if (const auto* parr = dynamic_cast<const ParrProj*>(&projection)) {
        float cx = 0.5f * (parr->left + parr->right);
        float cy = 0.5f * (parr->bottom + parr->top);
        float hw = 0.5f * (parr->right - parr->left);
        float hh = 0.5f * (parr->top - parr->bottom);

        if (hw <= EPSILON || hh <= EPSILON)
            return Ray(origin, camera.front());

        Vec3 r = camera.right();
        Vec3 u = camera.up();
        Vec3 f = camera.front();

        float zNear = parr->zNear;
        Vec3 offset = r * (cx + ndcX * hw) + u * (cy + ndcY * hh) + f * zNear;
        Vec3 rayOrigin = origin + offset;

        return Ray(rayOrigin, f);
    }

    return Ray(origin, camera.front());
}

} // namespace

Ray primaryRay(const Cam& camera, const IProj& projection,
               size_t x, size_t y, size_t width, size_t height) noexcept
{
    return makeRay(camera, projection,
                   static_cast<float>(x) + 0.5f,
                   static_cast<float>(y) + 0.5f,
                   width, height);
}

// ВАЖНО: эта функция должна быть ВНЕ анонимного namespace.
Ray primaryRaySubpixel(const Cam& camera, const IProj& projection,
                       float subX, float subY,
                       size_t width, size_t height) noexcept
{
    return makeRay(camera, projection, subX, subY, width, height);
}

bool worldToScreen(const Vec3& world, const Cam& camera, const IProj& projection,
                   size_t width, size_t height,
                   Vec3& screen, float& invW) noexcept
{
    if (width == 0 || height == 0)
        return false;

    Vec3 rel = world - camera.position();
    Vec3 r = camera.right();
    Vec3 u = camera.up();
    Vec3 f = camera.front();

    Vec3 view(rel.dot(r), rel.dot(u), -rel.dot(f));

    Mat4 proj = projection.projMat();
    Vec4 clip = Vec4(view, 1.f) * proj;

    if (!std::isfinite(clip.x) || !std::isfinite(clip.y) ||
        !std::isfinite(clip.z) || !std::isfinite(clip.w))
        return false;

    if (clip.w <= EPSILON)
        return false;

    invW = 1.f / clip.w;

    Vec4 ndc = clip / clip.w;
    Vec4 scr = Vec4(
        (ndc.x * 0.5f + 0.5f) * static_cast<float>(width),
        (ndc.y * 0.5f + 0.5f) * static_cast<float>(height),
        ndc.z,
        ndc.w
    );

    if (!std::isfinite(scr.x) || !std::isfinite(scr.y) || !std::isfinite(scr.z))
        return false;

    screen = Vec3(scr.x, scr.y, scr.z * 0.5f + 0.5f);
    return true;
}

} // namespace IMD