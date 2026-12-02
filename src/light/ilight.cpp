#include "light/ilight.h"
#include "math/vec.h"

namespace IMD {

    const Vec3& ILight::color() const noexcept // Возвращает цвет источника света
    {
        return this->__color;
    }

    void ILight::setColor(const Vec3& color) noexcept // Устанавливает цвет источника света
    {
        this->__color = color;
    }

    float ILight::intensity() const noexcept // Возвращает интенсивность источника света
    {
        return this->__intensity;
    }

    void ILight::setIntensity(float intensity) noexcept // Устанавливает интенсивность источника света
    {
        this->__intensity = intensity;
    }

    bool ILight::enabled() const noexcept // Возвращает состояние активности источника света
    {
        return this->__enabled;
    }

    void ILight::setEnabled(bool enabled) noexcept // Устанавливает состояние активности источника света
    {
        this->__enabled = enabled;
    }

}