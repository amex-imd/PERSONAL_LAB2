#ifndef __IMD_PATCH_H__
#define __IMD_PATCH_H__

#include "math/vec.h"

#include <array>
#include <cstddef>

namespace IMD
{
    struct Patch // Участок поверхности для Radiosity
    {
        Vec3 position; // Центр патча
        Vec3 normal; // Нормаль
        float area; // Площадь патча
        std::array<Vec3, 3> vertices; // Вершины патча
        Vec3 radiosity; // Полная исходящая энергия
        size_t materialIndex = 0; // Индекс материала
        size_t triangleIndex = 0; // Индекс исходного треугольника
        Patch() = default;
    };
}

#endif