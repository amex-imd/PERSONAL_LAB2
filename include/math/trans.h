#ifndef __IMD_TRANS_H__
#define __IMD_TRANS_H__

#include "mat.h"
#include "vec.h"

namespace IMD
{
    /// Масштабирование

    Mat4 scale(float scalar); // Возвращает матрицу равномерного масштабирования
    Mat4 scale(const Vec3& scalar); // Возвращает матрицу масштабирования по трём осям

    /// Вращение

    Mat4 rotateX(float angle); // Возвращает матрицу вращения вокруг оси X
    Mat4 rotateY(float angle); // Возвращает матрицу вращения вокруг оси Y
    Mat4 rotateZ(float angle); // Возвращает матрицу вращения вокруг оси Z
    Mat4 rotate(const Vec3& axis, float angle); // Возвращает матрицу вращения вокруг произвольной оси

    /// Перемещение

    Mat4 transfer(const Vec3& dist); // Возвращает матрицу перемещения

    /// Отражение

    Mat4 reflectX(); // Возвращает матрицу отражения относительно плоскости YZ
    Mat4 reflectY(); // Возвращает матрицу отражения относительно плоскости XZ
    Mat4 reflectZ(); // Возвращает матрицу отражения относительно плоскости XY

    /// Сдвиг

    Mat4 shearX(float y, float z); // Возвращает матрицу сдвига вдоль оси X
    Mat4 shearY(float x, float z); // Возвращает матрицу сдвига вдоль оси Y
    Mat4 shearZ(float x, float y); // Возвращает матрицу сдвига вдоль оси Z

    /// Общие преобразования

    Mat4 transform(const Vec3& position, const Vec3& rotation,const Vec3& scalar); // Возвращает общую матрицу преобразования объекта
}

#endif
