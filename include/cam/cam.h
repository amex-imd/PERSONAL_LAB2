#ifndef __IMD_CAM_H__
#define __IMD_CAM_H__

#include "math/vec.h"
#include "math/mat.h"
#include "consts/consts.h"

#include <cmath>

namespace IMD
{
    class Cam // Класс камеры
    {
    private:
        static constexpr float __angleLimit = 89.f * D2R; // Максимальное значение угла наклона камеры
        Vec3 __position; // Положение камеры в пространстве

        float __pitch = 0.f; // Вращение камеры вокруг оси X
        float __yaw = 0.f; // Вращение камеры вокруг оси Y
        float __roll = 0.f; // Вращение камеры вокруг оси Z
    public:
        Cam() = default;

        /// Getters

        Vec3 position() const noexcept; // Возвращает положение камеры
        Vec3 rotation() const noexcept; // Возвращает ориентацию камеры
        void pitch(float pitch); // Устанавливает угол наклона камеры
        void yaw(float yaw); // Устанавливает угол поворота камеры
        void roll(float roll); // Устанавливает угол крена камеры

        /// Setters

        void position(const Vec3& position); // Устанавливает положение камеры
        void rotation(float pitch, float yaw, float roll); // Устанавливает ориентацию камеры
        float pitch() const noexcept; // Возвращает угол наклона камеры
        float yaw() const noexcept; // Возвращает угол поворота камеры
        float roll() const noexcept; // Возвращает угол крена камеры

        /// Вспомогательные методы для формирования матрицы камеры

        Vec3 front() const noexcept;  // Возвращает направление взгляда
        Vec3 right() const noexcept; // Возвращает правую ось камеры
        Vec3 up() const noexcept; // Возвращает верхнюю ось камеры

        Mat4 viewMat() const noexcept; // Возвращает матрицу вида камеры
    };
}

#endif