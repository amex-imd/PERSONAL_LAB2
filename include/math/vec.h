
#ifndef __IMD_VEC_H__
#define __IMD_VEC_H__

#include <cstddef>

namespace IMD
{
    struct Vec2 // Вектора размерности 2 вида (x, y)
    {
    public:
        float x = 0.f, y = 0.f;

        /// Конструкторы и деструктор
        Vec2() = default;
        Vec2(float x, float y) noexcept;
        Vec2(const Vec2& vec2) = default;
        ~Vec2() = default;

        /// Операторы индексации
        float& operator()(std::size_t idx);
        float operator()(std::size_t idx) const;

        /// Вспомогательные методы
        float length() const noexcept; // Возвращает длину вектора
        float dot(const Vec2& other) const noexcept; // Возвращает скалярное произведение векторов
        Vec2 normalize() const noexcept; // Возвращает нормализованный вектор

        /// Операции с векторами
        Vec2 operator+() const noexcept;
        Vec2 operator-() const noexcept;
        Vec2 operator+(const Vec2& other) const noexcept;
        Vec2& operator+=(const Vec2& other) noexcept;
        Vec2 operator-(const Vec2& other) const noexcept;
        Vec2& operator-=(const Vec2& other) noexcept;
        Vec2 operator*(float scalar) const noexcept;
        Vec2& operator*=(float scalar) noexcept;
        Vec2 operator/(float scalar) const;
        Vec2& operator/=(float scalar);
    };
    struct Vec3 // Вектора размерности 3 вида (x, y, z)
    {
    public:
        float x = 0.f, y = 0.f, z = 0.f;

        /// Конструкторы и деструктор
        Vec3() = default;
        Vec3(float x, float y, float z) noexcept;
        Vec3(const Vec3& vec3) = default;
        Vec3(const Vec2& vec2, float z = 0.f) noexcept;
        ~Vec3() = default;

        /// Операторы индексации
        float& operator()(std::size_t idx);
        float operator()(std::size_t idx) const;

        /// Вспомогательные методы
        float length() const noexcept; // Возвращает длину вектора
        float dot(const Vec3& other) const noexcept; // Возвращает скалярное произведение векторов
        Vec3 cross(const Vec3& other) const noexcept; // Векторное произведение
        Vec3 normalize() const noexcept; // Возвращает нормализованный вектор

        /// Операции с векторами
        Vec3 operator+() const noexcept;
        Vec3 operator-() const noexcept;
        Vec3 operator+(const Vec3& other) const noexcept;
        Vec3& operator+=(const Vec3& other) noexcept;
        Vec3 operator-(const Vec3& other) const noexcept;
        Vec3& operator-=(const Vec3& other) noexcept;
        Vec3 operator*(float scalar) const noexcept;
        Vec3& operator*=(float scalar) noexcept;
        Vec3 operator/(float scalar) const;
        Vec3& operator/=(float scalar);
    };
    struct Vec4 // Вектора размерности 4 вида (x, y, z, w)
    {
    public:
        float x = 0.f, y = 0.f, z = 0.f, w = 1.f;

        /// Конструкторы и деструктор
        Vec4() = default;
        Vec4(float x, float y, float z, float w) noexcept;
        Vec4(const Vec4& vec4) = default;
        Vec4(const Vec3& vec3, float w = 1.f) noexcept;
        ~Vec4() = default;

        /// Операторы индексации
        float& operator()(std::size_t idx);
        float operator()(std::size_t idx) const;

        /// Вспомогательные методы
        float length() const noexcept; // Возвращает длину вектора
        float dot(const Vec4& other) const noexcept; // Возвращает скалярное произведение векторов
        Vec4 normalize() const noexcept; // Возвращает нормализованный вектор

        /// Операции с векторами
        Vec4 operator+() const noexcept;
        Vec4 operator-() const noexcept;
        Vec4 operator+(const Vec4& other) const noexcept;
        Vec4& operator+=(const Vec4& other) noexcept;
        Vec4 operator-(const Vec4& other) const noexcept;
        Vec4& operator-=(const Vec4& other) noexcept;
        Vec4 operator*(float scalar) const noexcept;
        Vec4& operator*=(float scalar) noexcept;
        Vec4 operator/(float scalar) const;
        Vec4& operator/=(float scalar);
    };
}

#endif
