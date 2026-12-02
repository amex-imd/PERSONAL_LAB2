#include "light/pointLight.h"
#include "math/vec.h"
#include <algorithm>

namespace IMD {
    PointLight::PointLight(const Vec3& position, float range, const Vec3& color, float intensity)
    {
        this->__position = position;
        this->__range = std::max(0.0f, range);
        this->__color = color;
        this->__intensity = intensity;
    }

    LightType PointLight::type() const noexcept
    {
        return LightType::Point;
    }

    const Vec3& PointLight::position() const noexcept
    {
        return this->__position;
    }

    void PointLight::position(const Vec3& position) noexcept
    {
        this->__position = position;
    }

    float PointLight::range() const noexcept
    {
        return this->__range;
    }

    void PointLight::range(float range) noexcept
    {
        this->__range = std::max(0.f, range);
    }
}