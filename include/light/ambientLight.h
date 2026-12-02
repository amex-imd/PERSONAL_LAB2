#ifndef __IMD_AMBIENT_LIGHT_H__
#define __IMD_AMBIENT_LIGHT_H__

#include "ilight.h"
#include "math/vec.h"


namespace IMD
{
    class AmbientLight : public ILight // Класс фонового источника света
    {
    public:
        AmbientLight() = default;

        AmbientLight(const Vec3& color, float intensity = 1.f);

        LightType type() const noexcept override; // Возвращает тип источника света
    };

}

#endif