
#ifndef __IMD_HIT_H__
#define __IMD_HIT_H__

#include "math/vec.h"

#include <cstddef>
#include <limits>

namespace IMD
{
    struct Hit // Пересечение луча с поверхностью
    {
        Vec3 position; // Точка пересечения
        Vec3 normal; // Интерполированная нормаль
        Vec3 geometricNormal; // Геометрическая нормаль треугольника
        Vec2 texcoord; // Текстурные координаты

        float distance = std::numeric_limits<float>::infinity(); // Расстояние до пересечения

        size_t triangleIndex = std::numeric_limits<size_t>::max(); // Индекс треугольника
        size_t materialIndex = std::numeric_limits<size_t>::max(); // Индекс материала

        bool frontFace = true; // Пересечение с лицевой стороны

        void faceNormal(const Vec3& rayDirection, const Vec3& outwardNormal) noexcept;
    };
}

#endif
