#include "light/ambientLight.h"
#include "math/vec.h"

namespace IMD {
    AmbientLight::AmbientLight(const Vec3& color,float intensity)
    {
        this->__color = color;
        this->__intensity = intensity;
    }

    LightType AmbientLight::type() const noexcept // Возвращает тип источника света 
    {
        return LightType::Ambient;
    }
}