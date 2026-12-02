#ifndef __IMD_ILIGHT_H__
#define __IMD_ILIGHT_H__

#include "math/vec.h"

namespace IMD {
    enum class LightType // Тип источника света
    {
        Ambient, // Фоновое освещение
        Directional, // Направленный источник света
        Point, // Точечный источник света
        Spot, // Прожекторный источник света
        Area // Поверхностный
    };
    class ILight // Интерфейс источника освещения
    {
    protected:
        Vec3 __color{1.f, 1.f, 1.f}; // Цвет излучаемого света
        float __intensity = 1.f; // Интенсивность светового потока
        bool __enabled = true; // Активность на сцене

    public:
        virtual ~ILight() = default;

        virtual LightType type() const noexcept = 0; // Возвращает тип источника света

        const Vec3& color() const noexcept; // Возвращает цвет источника света
        void setColor(const Vec3& color) noexcept; // Устанавливает цвет источника света

        float intensity() const noexcept; // Возвращает интенсивность источника света
        void setIntensity(float intensity) noexcept; // Устанавливает интенсивность источника света

        bool enabled() const noexcept; // Возвращает состояние активности источника света
        void setEnabled(bool enabled) noexcept; // Устанавливает состояние активности источника света
    };
}

#endif