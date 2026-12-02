
#ifndef __IMD_RAY_GEN_H__
#define __IMD_RAY_GEN_H__

#include "math/vec.h"
#include "cam/cam.h"
#include "proj/iproj.h"
#include "ray/ray.h"

#include <cstddef>

namespace IMD {

    // Строит первичный луч через центр указанного пикселя
    // x, y — координаты пикселя на экране
    // width, height — размеры изображения
    // Использует геометрию перспективной или параллельной проекции
    // Для неизвестного типа проекции применяется направление camera.front()
    Ray primaryRay(const Cam& camera, const IProj& projection, size_t x, size_t y, size_t width, size_t height) noexcept;

    // Преобразует точку из мирового пространства в экранные координаты
    // world — исходная точка в мировом пространстве
    // camera — камера, относительно которой выполняется преобразование
    // projection — используемая матрица проекции
    // width, height — размеры изображения
    // screen — результат: экранные координаты x, y и глубина depth в диапазоне [0, 1]
    // invW — обратная однородная координата W после проекции
    // Возвращает false, если точка находится за камерой или преобразование невозможно
    bool worldToScreen(const Vec3& world, const Cam& camera, const IProj& projection, size_t width, size_t height, Vec3& screen, float& invW) noexcept;

    // Строит первичный луч через произвольную точку изображения
    // subX, subY — экранные координаты с дробной частью
    // Позволяет получать лучи не только через центры пикселей, но и через отдельные субпиксельные позиции
    // Используется для сглаживания изображения и проверки видимости точки из камеры
    Ray primaryRaySubpixel(const Cam& camera, const IProj& projection, float subX, float subY, size_t width, size_t height) noexcept;
}

#endif
