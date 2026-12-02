#include "math/trans.h"
#include "consts/consts.h"

#include <cmath>
#include <stdexcept>

namespace IMD {
    /// Масштабирование

    Mat4 scale(float scalar) // Возвращает матрицу масштабирования вдоль всех осей координат
    {
        return scale(Vec3(scalar, scalar, scalar));
    }

    Mat4 scale(const Vec3& scalar) // Возвращает матрицу масштабирования вдоль заданных осей координат
    {
        Mat4 res = Mat4::identity();

        res(0, 0) = scalar.x;
        res(1, 1) = scalar.y;
        res(2, 2) = scalar.z;

        return res;
    }

    /// Вращение

    Mat4 rotateX(float angle) // Возвращает матрицу поворота вокруг оси X
    {
        Mat4 res = Mat4::identity();

        float c = std::cos(angle);
        float s = std::sin(angle);

        res(1, 1) = c;
        res(1, 2) = -s;
        res(2, 1) = s;
        res(2, 2) = c;

        return res;
    }

    Mat4 rotateY(float angle) // Возвращает матрицу поворота вокруг оси Y
    {
        Mat4 res = Mat4::identity();

        float c = std::cos(angle);
        float s = std::sin(angle);

        res(0, 0) = c;
        res(0, 2) = s;
        res(2, 0) = -s;
        res(2, 2) = c;

        return res;
    }

    Mat4 rotateZ(float angle) // Возвращает матрицу поворота вокруг оси Z
    {
        Mat4 res = Mat4::identity();

        float c = std::cos(angle);
        float s = std::sin(angle);

        res(0, 0) = c;
        res(0, 1) = -s;
        res(1, 0) = s;
        res(1, 1) = c;

        return res;
    }

    Mat4 rotate(const Vec3& axis, float angle) // Возвращает матрицу поворота вокруг произвольной оси
    {
        float len = axis.length();

        if (!std::isfinite(len) || len <= EPSILON)
            throw std::invalid_argument("rotate: invalid rotation axis");

        if (!std::isfinite(angle))
            throw std::invalid_argument("rotate: angle must be finite");

        Vec3 n = axis / len;

        float c = std::cos(angle);
        float s = std::sin(angle);
        float t = 1.f - c;

        float x = n.x;
        float y = n.y;
        float z = n.z;

        Mat4 res = Mat4::identity();

        res(0, 0) = t * x * x + c;
        res(0, 1) = t * x * y - s * z;
        res(0, 2) = t * x * z + s * y;
        res(1, 0) = t * x * y + s * z;
        res(1, 1) = t * y * y + c;
        res(1, 2) = t * y * z - s * x;
        res(2, 0) = t * x * z - s * y;
        res(2, 1) = t * y * z + s * x;
        res(2, 2) = t * z * z + c;

        return res;
    }

    /// Перемещение

    Mat4 transfer(const Vec3& dist) // Возвращает матрицу перемещения
    {
        Mat4 res = Mat4::identity();

        res(3, 0) = dist.x;
        res(3, 1) = dist.y;
        res(3, 2) = dist.z;

        return res;
    }

    /// Отражение

    Mat4 reflectX() // Возвращает матрицу отражения относительно плоскости YZ
    {
        Mat4 res = Mat4::identity();
        res(0, 0) = -1.f;
        return res;
    }

    Mat4 reflectY() // Возвращает матрицу отражения относительно плоскости XZ
    {
        Mat4 res = Mat4::identity();
        res(1, 1) = -1.f;
        return res;
    }

    Mat4 reflectZ() // Возвращает матрицу отражения относительно плоскости XY
    {
        Mat4 res = Mat4::identity();
        res(2, 2) = -1.f;
        return res;
    }

    /// Сдвиг

    Mat4 shearX(float y, float z) // Возвращает матрицу сдвига вдоль оси X
    {
        Mat4 res = Mat4::identity();
        res(1, 0) = y;
        res(2, 0) = z;
        return res;
    }

    Mat4 shearY(float x, float z) // Возвращает матрицу сдвига вдоль оси Y
    {
        Mat4 res = Mat4::identity();
        res(0, 1) = x;
        res(2, 1) = z;
        return res;
    }

    Mat4 shearZ(float x, float y) // Возвращает матрицу сдвига вдоль оси Z
    {
        Mat4 res = Mat4::identity();
        res(0, 2) = x;
        res(1, 2) = y;
        return res;
    }

    /// Общие преобразования

    Mat4 transform(const Vec3& position, const Vec3& rotation, const Vec3& scalar) // Возвращает общую матрицу преобразования объекта
    {
        return scale(scalar) * rotateX(rotation.x) * rotateY(rotation.y) * rotateZ(rotation.z) * transfer(position);
    }
}

/// ТОЧКА * МАТРИЦА
