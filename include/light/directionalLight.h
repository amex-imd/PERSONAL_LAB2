#ifndef __IMD_DIRECTIONAL_LIGHT_H__
#define __IMD_DIRECTIONAL_LIGHT_H__

#include "light/ilight.h"

namespace IMD {
    class DirectionalLight final : public ILight { // Класс направленного источника света
    private:
        Vec3 __direction{0.f, -1.f, 0.f}; // Направление источника света
    public:
        /// Конструкторы
        DirectionalLight() = default;
        DirectionalLight(const Vec3& direction, const Vec3& color = Vec3(1.f, 1.f, 1.f), float intensity = 1.f);

        LightType type() const noexcept override; // Возвращает тип источника света

        const Vec3& direction() const noexcept; // Возвращает направление источника света
        void direction(const Vec3& direction) noexcept; // Устанавливает направление источника света
    };
}

#endif