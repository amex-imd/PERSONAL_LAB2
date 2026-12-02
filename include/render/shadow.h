
#ifndef __IMD_SHADOW_H__
#define __IMD_SHADOW_H__

#include "render/renderContext.h"
#include "ray/ray.h"
#include "ray/hit.h"
#include "consts/consts.h"

#include <cmath>
#include <limits>

namespace IMD {

    // Проверяет, перекрывает ли какой-либо объект путь от точки до источника света
    // origin — точка поверхности, для которой проверяется наличие тени
    // normal — нормаль поверхности в этой точке
    // direction — направление от поверхности к источнику света
    // maxDist — максимальное расстояние, на котором ищется препятствие
    inline bool isShadowed(const RenderContext& context, const Vec3& origin, const Vec3& normal, const Vec3& direction, float maxDist) noexcept
    {
        // Без интерфейса пересечения лучей невозможно определить препятствия
        if (!context.rayIntersect)
            return false;

        // Если источник света находится слишком близко, проверка не требуется
        // Также предотвращаем создание луча с некорректным диапазоном поиска
        if (maxDist <= EPSILON * 4.f) return false;

        // Немного смещаем начало луча вдоль нормали поверхности
        // Это предотвращает повторное пересечение с тем же треугольником
        // из-за погрешностей вычислений с плавающей точкой
        Vec3 shifted = origin + normal * (EPSILON * 2.f);

        // Создаём теневой луч, направленный от поверхности к источнику света
        Ray ray(shifted, direction);

        Hit hit;

        // Ищем ближайшее пересечение в пределах от EPSILON*2 до maxDist-EPSILON*2
        // Нижняя граница исключает пересечения непосредственно возле начала луча
        // Верхняя граница не позволяет принять сам источник света за препятствие
        // Если пересечение найдено, объект находится между поверхностью и источником
        return context.rayIntersect->intersect( ray, EPSILON * 2.f, maxDist - EPSILON * 2.f, hit);
    }

}

#endif
