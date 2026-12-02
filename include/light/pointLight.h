#ifndef __IMD_POINT_LIGHT_H__
#define __IMD_POINT_LIGHT_H__

#include "light/ilight.h"
#include "math/vec.h"

namespace IMD {
    class PointLight final : public ILight { // Класс точечного источника света
    private:
        Vec3 __position{0.f, 0.f, 0.f}; // Положение источника света
        float __range = 10.f; // Радиус действия источника света

    public:
        /// Конструкторы

        PointLight() = default;

        PointLight(const Vec3& position, float range = 10.f, const Vec3& color = Vec3(1.f, 1.f, 1.f),float intensity = 1.f);

        LightType type() const noexcept override; // Возвращает тип источника света

        const Vec3& position() const noexcept; // Возвращает положение источника света
        void position(const Vec3& position) noexcept; // Устанавливает положение источника света

        float range() const noexcept; // Возвращает радиус действия источника света
        void range(float range) noexcept; // Устанавливает радиус действия источника света
    };
}

#endif