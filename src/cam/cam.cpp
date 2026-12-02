#include <cmath>
#include <stdexcept>
#include <algorithm>

#include "cam/cam.h"
#include "math/vec.h"
#include "math/mat.h"
#include "consts/consts.h"

namespace IMD {
    void Cam::position(const Vec3& position) // Устанавливает положение камеры
    {
        if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z))
            throw std::invalid_argument("The camera position must contain finite values");

        this->__position = position;
    }
    Vec3 Cam::position() const noexcept // Возвращает положение камеры
    {
        return this->__position;
    }
    void Cam::rotation(float pitch, float yaw, float roll) // Устанавливает ориентацию камеры
    {
        if (!std::isfinite(pitch) || !std::isfinite(yaw) || !std::isfinite(roll))
            throw std::invalid_argument("The camera rotation must contain finite values");

        this->__pitch = std::clamp(pitch, -Cam::__angleLimit, Cam::__angleLimit);
        this->__yaw = std::remainder(yaw, 2.f * PI);
        this->__roll = std::remainder(roll, 2.f * PI);
    }
    Vec3 Cam::rotation() const noexcept // Возвращает ориентацию камеры
    {
        return Vec3(this->__pitch, this->__yaw, this->__roll);
    }
    void Cam::pitch(float pitch) // Устанавливает угол наклона камеры
    {
        if (!std::isfinite(pitch))
            throw std::invalid_argument("The camera pitch must be finite");

        this->__pitch = std::clamp(pitch, -Cam::__angleLimit, Cam::__angleLimit);
    }
    float Cam::pitch() const noexcept // Возвращает угол наклона камеры
    {
        return this->__pitch;
    }
    void Cam::yaw(float yaw) // Устанавливает угол поворота камеры
    {
        if (!std::isfinite(yaw))
            throw std::invalid_argument("The camera yaw must be finite");

        this->__yaw = std::remainder(yaw, 2.f * PI);
    }
    float Cam::yaw() const noexcept // Возвращает угол поворота камеры
    {
        return this->__yaw;
    }
    void Cam::roll(float roll) // Устанавливает угол крена камеры
    {
        if (!std::isfinite(roll))
            throw std::invalid_argument("The camera roll must be finite");

        this->__roll = std::remainder(roll, 2.f * PI);
    }
    float Cam::roll() const noexcept // Возвращает угол крена камеры
    {
        return this->__roll;
    }
    Vec3 Cam::front() const noexcept // Возвращает направление взгляда камеры
    {
        float cy = std::cos(this->__yaw);
        float cp = std::cos(this->__pitch);

        float sp = std::sin(this->__pitch);
        float sy = std::sin(this->__yaw);

        return Vec3(cy * cp, sp, sy * cp);
    }
    Vec3 Cam::right() const noexcept // Возвращает правую ось камеры с учётом крена
    {
        Vec3 f = front();
        Vec3 r = f.cross(Vec3(0.f, 1.f, 0.f)).normalize();
        Vec3 u = r.cross(f).normalize();
        return r * std::cos(this->__roll) + u * std::sin(this->__roll);
    }
    Vec3 Cam::up() const noexcept // Возвращает верхнюю ось камеры с учётом крена
    {
        Vec3 f = front();
        Vec3 r = f.cross(Vec3(0.f, 1.f, 0.f)).normalize();
        Vec3 u = r.cross(f).normalize();
        return u * std::cos(this->__roll) - r * std::sin(this->__roll);
    }
    Mat4 Cam::viewMat() const noexcept // Возвращает матрицу вида камеры
    {
        Vec3 f = this->front();
        Vec3 r = this->right();
        Vec3 u = this->up();

        Mat4 res;

        res(0, 0) = r.x;
        res(1, 0) = r.y;
        res(2, 0) = r.z;
        res(3, 0) = -r.dot(__position);

        res(0, 1) = u.x;
        res(1, 1) = u.y;
        res(2, 1) = u.z;
        res(3, 1) = -u.dot(__position);

        res(0, 2) = -f.x;
        res(1, 2) = -f.y;
        res(2, 2) = -f.z;
        res(3, 2) = f.dot(__position);

        res(0, 3) = 0.f;
        res(1, 3) = 0.f;
        res(2, 3) = 0.f;
        res(3, 3) = 1.f;

        return res;
    }
}