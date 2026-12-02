#include "light/spotLight.h"
#include "math/vec.h"
#include "consts/consts.h"

#include <algorithm>

namespace IMD {
    SpotLight::SpotLight(const Vec3& position, const Vec3& direction, float range, float innerAngle, float outerAngle, const Vec3& color, float intensity)
    {
        this->__position = position;
        this->__direction = direction.normalize();
        this->__range = std::max(0.f, range);
        this->__outerAngle = std::clamp(outerAngle, 0.f, PI / 2);
        this->__innerAngle = std::clamp(innerAngle, 0.f, this->__outerAngle);
        this->__color = color;
        this->__intensity = intensity;
    }

    LightType SpotLight::type() const noexcept
    {
        return LightType::Spot;
    }

    const Vec3& SpotLight::position() const noexcept
    {
        return this->__position;
    }

    void SpotLight::position(const Vec3& position) noexcept
    {
        this->__position = position;
    }

    const Vec3& SpotLight::direction() const noexcept
    {
        return this->__direction;
    }

    void SpotLight::direction(const Vec3& direction) noexcept
    {
        this->__direction = direction.normalize();
    }

    float SpotLight::range() const noexcept
    {
        return this->__range;
    }

    void SpotLight::range(float range) noexcept
    {
        this->__range = std::max(0.f, range);
    }

    float SpotLight::innerAngle() const noexcept
    {
        return this->__innerAngle;
    }

    void SpotLight::innerAngle(float angle) noexcept
    {
        this->__innerAngle = std::clamp(angle, 0.f, this->__outerAngle);
    }

    float SpotLight::outerAngle() const noexcept
    {
        return this->__outerAngle;
    }

    void SpotLight::outerAngle(float angle) noexcept
    {
        this->__outerAngle = std::clamp(angle, 0.f, PI / 2);
        this->__innerAngle = std::min(this->__innerAngle, this->__outerAngle);
    }
}