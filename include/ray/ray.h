
#ifndef __IMD_RAY_H__
#define __IMD_RAY_H__

#include "math/vec.h"

namespace IMD {
    struct Ray // Световой луч
    {
        Vec3 origin; // Начальная точка луча
        Vec3 direction; // Направление луча

        Ray() = default;

        Ray(const Vec3& origin, const Vec3& direction) noexcept; // Конструктор луча

        Vec3 at(float distance) const noexcept; // Возвращает точку на луче
    };
}

#endif
