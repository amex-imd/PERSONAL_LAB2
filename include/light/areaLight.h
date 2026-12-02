
#ifndef __IMD_AREA_LIGHT_H__
#define __IMD_AREA_LIGHT_H__

#include "light/ilight.h"
#include "math/vec.h"

namespace IMD
{
    class AreaLight final : public ILight
    {
    private:
        Vec3 __position{0.f, 0.f, 0.f}; // Положение центра источника
        Vec3 __normal{0.f, -1.f, 0.f}; // Направление излучения
        Vec3 __right{1.f, 0.f, 0.f}; // Направление горизонтальной оси
        Vec3 __up{0.f, 0.f, 1.f}; // Направление вертикальной оси
        Vec2 __size{1.f, 1.f}; // Размеры источника

    public:
        AreaLight() = default;
        AreaLight(const Vec3& position, const Vec3& normal, const Vec2& size);

        LightType type() const noexcept override;

        const Vec3& position() const noexcept;
        void position(const Vec3& position) noexcept;

        const Vec3& normal() const noexcept;
        void normal(const Vec3& normal) noexcept;

        const Vec3& right() const noexcept;
        void right(const Vec3& right) noexcept;

        const Vec3& up() const noexcept;
        void up(const Vec3& up) noexcept;

        const Vec2& size() const noexcept;
        void size(const Vec2& size) noexcept;

        float area() const noexcept;
    };
}

#endif
