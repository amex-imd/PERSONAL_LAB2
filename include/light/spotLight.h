#ifndef __IMD_SPOT_LIGHT_H__
#define __IMD_SPOT_LIGHT_H__

#include "ilight.h"
#include "math/vec.h"
#include "consts/consts.h"

namespace IMD {
    class SpotLight final : public ILight { // Класс прожекторного источника света
    private:
        Vec3 __position{0.f, 0.f, 0.f}; // Положение источника света
        Vec3 __direction{0.f, -1.f, 0.f}; // Направление источника света

        float __range = 10.f; // Радиус действия источника света

        float __innerAngle = 20 * D2R; // Внутренний угол конуса (20 градусов)
        float __outerAngle = 30 * D2R; // Внешний угол конуса (30 градусов)

    public:
        /// Конструкторы        
        SpotLight() = default;
        SpotLight(const Vec3& position, const Vec3& direction, float range = 10.f, float innerAngle = 0.34906585f, float outerAngle = 0.52359878f, const Vec3& color = Vec3(1.f, 1.f, 1.f), float intensity = 1.f);

        LightType type() const noexcept override; // Возвращает тип источника света

        const Vec3& position() const noexcept; // Возвращает положение источника света
        void position(const Vec3& position) noexcept; // Устанавливает положение источника света

        const Vec3& direction() const noexcept; // Возвращает направление источника света
        void direction(const Vec3& direction) noexcept; // Устанавливает направление источника света

        float range() const noexcept; // Возвращает радиус действия источника света
        void range(float range) noexcept; // Устанавливает радиус действия источника света

        float innerAngle() const noexcept; // Возвращает внутренний угол конуса
        void innerAngle(float angle) noexcept; // Устанавливает внутренний угол конуса

        float outerAngle() const noexcept; // Возвращает внешний угол конуса
        void outerAngle(float angle) noexcept; // Устанавливает внешний угол конуса
    };
}

#endif