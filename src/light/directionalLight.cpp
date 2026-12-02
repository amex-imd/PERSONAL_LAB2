#include "light/directionalLight.h"
#include "math/vec.h"

namespace IMD {
    DirectionalLight::DirectionalLight(const Vec3& direction, const Vec3& color, float intensity)
    {
        this->__direction = direction.normalize();
        this->__color = color;
        this->__intensity = intensity;
    }

    LightType DirectionalLight::type() const noexcept
    {
        return LightType::Directional;
    }

    const Vec3& DirectionalLight::direction() const noexcept
    {
        return this->__direction;
    }

    void DirectionalLight::direction(const Vec3& direction) noexcept
    {
        this->__direction = direction.normalize();
    }
}