#ifndef __IMD_CONSTS_H__
#define __IMD_CONSTS_H__

#include <limits>
#include <cstddef>

namespace IMD {
    constexpr float PI = 3.14159265358979323846f; // Число ПИ
    constexpr float D2R = PI / 180.f; // Перевод из градусов в радианы
    constexpr float R2D = 180.f / PI; // Перевод из радианы в градусы
    constexpr float E = 2.71828182845904523536f; // Число Е (Эйлера)
    constexpr float PHI = 1.61803398874989484820f; // Золотое сечение
    constexpr float EPSILON = 1e-8; // Погрешность
    constexpr size_t INVALID_INDEX = std::numeric_limits<size_t>::max(); // Неправильный индекс
}

#endif