
#include "light/areaLight.h"
#include "math/vec.h"

namespace IMD
{
    AreaLight::AreaLight(const Vec3& position, const Vec3& normal, const Vec2& size)
        : __position(position), __normal(normal.normalize()), __size(size)
    {
        this->__right = Vec3(1.f, 0.f, 0.f);
        this->__up = this->__normal.cross(this->__right).normalize();
        this->__right = this->__up.cross(this->__normal).normalize();
    }

    LightType AreaLight::type() const noexcept
    {
        return LightType::Area;
    }

    const Vec3& AreaLight::position() const noexcept
    {
        return this->__position;
    }

    void AreaLight::position(const Vec3& position) noexcept
    {
        this->__position = position;
    }

    const Vec3& AreaLight::normal() const noexcept
    {
        return this->__normal;
    }

    void AreaLight::normal(const Vec3& normal) noexcept
    {
        this->__normal = normal.normalize();
        this->__up = this->__normal.cross(this->__right).normalize();
        this->__right = this->__up.cross(this->__normal).normalize();
    }

    const Vec3& AreaLight::right() const noexcept
    {
        return this->__right;
    }

    void AreaLight::right(const Vec3& right) noexcept
    {
        this->__right = right.normalize();
        this->__up = this->__normal.cross(this->__right).normalize();
    }

    const Vec3& AreaLight::up() const noexcept
    {
        return this->__up;
    }

    void AreaLight::up(const Vec3& up) noexcept
    {
        this->__up = up.normalize();
        this->__right = this->__up.cross(this->__normal).normalize();
    }

    const Vec2& AreaLight::size() const noexcept
    {
        return this->__size;
    }

    void AreaLight::size(const Vec2& size) noexcept
    {
        this->__size = size;
    }

    float AreaLight::area() const noexcept
    {
        return this->__size.x * this->__size.y;
    }
}
