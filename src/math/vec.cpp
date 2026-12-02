#include "math/vec.h"
#include "consts/consts.h"

#include <cmath>
#include <stdexcept>

namespace IMD {

    /// -------- Vec2 --------

    /// Конструкторы

    Vec2::Vec2(float x, float y) noexcept : x(x), y(y) {}

    /// Операторы индексации

    float& Vec2::operator()(std::size_t idx) {
        if (idx >= 2) throw std::out_of_range("Vec2: index out of range");

        return idx == 0 ? this->x : this->y;
    }

    float Vec2::operator()(std::size_t idx) const {
        if (idx >= 2) throw std::out_of_range("Vec2: index out of range");

        return idx == 0 ? this->x : this->y;
    }

    /// Вспомогательные методы

    float Vec2::length() const noexcept {
        return std::sqrt(this->x * this->x + this->y * this->y);
    }

    float Vec2::dot(const Vec2& other) const noexcept {
        return this->x * other.x + this->y * other.y;
    }

    Vec2 Vec2::normalize() const noexcept {
        float len = this->length();

        if (len <= EPSILON) return Vec2(0.f, 0.f);

        return Vec2(this->x / len, this->y / len);
    }

    /// Операции с векторами

    Vec2 Vec2::operator+() const noexcept {
        return *this;
    }

    Vec2 Vec2::operator-() const noexcept {
        return Vec2(-this->x, -this->y);
    }

    Vec2 Vec2::operator+(const Vec2& other) const noexcept {
        return Vec2(this->x + other.x, this->y + other.y);
    }

    Vec2& Vec2::operator+=(const Vec2& other) noexcept {
        this->x += other.x;
        this->y += other.y;

        return *this;
    }

    Vec2 Vec2::operator-(const Vec2& other) const noexcept {
        return Vec2(this->x - other.x, this->y - other.y);
    }

    Vec2& Vec2::operator-=(const Vec2& other) noexcept {
        this->x -= other.x;
        this->y -= other.y;

        return *this;
    }

    Vec2 Vec2::operator*(float scalar) const noexcept {
        return Vec2(this->x * scalar, this->y * scalar);
    }

    Vec2& Vec2::operator*=(float scalar) noexcept {
        this->x *= scalar;
        this->y *= scalar;

        return *this;
    }

    Vec2 Vec2::operator/(float scalar) const {
        if (scalar == 0.f) throw std::domain_error("Vec2: division by zero");

        return Vec2(this->x / scalar, this->y / scalar);
    }

    Vec2& Vec2::operator/=(float scalar) {
        if (scalar == 0.f) throw std::domain_error("Vec2: division by zero");

        this->x /= scalar;
        this->y /= scalar;

        return *this;
    }


    /// -------- Vec3 --------

    /// Конструкторы

    Vec3::Vec3(float x, float y, float z) noexcept : x(x), y(y), z(z) {}

    Vec3::Vec3(const Vec2& vec2, float z) noexcept : x(vec2.x), y(vec2.y), z(z) {}

    /// Операторы индексации

    float& Vec3::operator()(std::size_t idx) {
        if (idx >= 3) throw std::out_of_range("Vec3: index out of range");

        if (idx == 0) return this->x;
        if (idx == 1) return this->y;

        return this->z;
    }

    float Vec3::operator()(std::size_t idx) const {
        if (idx >= 3) throw std::out_of_range("Vec3: index out of range");

        if (idx == 0) return this->x;
        if (idx == 1) return this->y;

        return this->z;
    }

    /// Вспомогательные методы

    float Vec3::length() const noexcept {
        return std::sqrt(this->x * this->x + this->y * this->y + this->z * this->z);
    }

    float Vec3::dot(const Vec3& other) const noexcept {
        return this->x * other.x + this->y * other.y + this->z * other.z;
    }

    Vec3 Vec3::cross(const Vec3& other) const noexcept {
        return Vec3(
            this->y * other.z - this->z * other.y,
            -(this->x * other.z - this->z * other.x),
            this->x * other.y - this->y * other.x
        );
    }

    Vec3 Vec3::normalize() const noexcept {
        float len = this->length();

        if (len <= EPSILON) return Vec3(0.f, 0.f, 0.f);

        return Vec3(this->x / len, this->y / len, this->z / len);
    }

    /// Операции с векторами

    Vec3 Vec3::operator+() const noexcept {
        return *this;
    }

    Vec3 Vec3::operator-() const noexcept {
        return Vec3(-this->x, -this->y, -this->z);
    }

    Vec3 Vec3::operator+(const Vec3& other) const noexcept {
        return Vec3(this->x + other.x, this->y + other.y, this->z + other.z);
    }

    Vec3& Vec3::operator+=(const Vec3& other) noexcept {
        this->x += other.x;
        this->y += other.y;
        this->z += other.z;

        return *this;
    }

    Vec3 Vec3::operator-(const Vec3& other) const noexcept {
        return Vec3(this->x - other.x, this->y - other.y, this->z - other.z);
    }

    Vec3& Vec3::operator-=(const Vec3& other) noexcept {
        this->x -= other.x;
        this->y -= other.y;
        this->z -= other.z;

        return *this;
    }

    Vec3 Vec3::operator*(float scalar) const noexcept {
        return Vec3(this->x * scalar, this->y * scalar, this->z * scalar);
    }

    Vec3& Vec3::operator*=(float scalar) noexcept {
        this->x *= scalar;
        this->y *= scalar;
        this->z *= scalar;

        return *this;
    }

    Vec3 Vec3::operator/(float scalar) const {
        if (scalar == 0.f) throw std::domain_error("Vec3: division by zero");

        return Vec3(this->x / scalar, this->y / scalar, this->z / scalar);
    }

    Vec3& Vec3::operator/=(float scalar) {
        if (scalar == 0.f) throw std::domain_error("Vec3: division by zero");

        this->x /= scalar;
        this->y /= scalar;
        this->z /= scalar;

        return *this;
    }


    /// -------- Vec4 --------

    /// Конструкторы

    Vec4::Vec4(float x, float y, float z, float w) noexcept : x(x), y(y), z(z), w(w) {}

    Vec4::Vec4(const Vec3& vec3, float w) noexcept : x(vec3.x), y(vec3.y), z(vec3.z), w(w) {}

    /// Операторы индексации

    float& Vec4::operator()(std::size_t idx) {
        if (idx >= 4) throw std::out_of_range("Vec4: index out of range");

        if (idx == 0) return this->x;
        if (idx == 1) return this->y;
        if (idx == 2) return this->z;

        return this->w;
    }

    float Vec4::operator()(std::size_t idx) const {
        if (idx >= 4) throw std::out_of_range("Vec4: index out of range");

        if (idx == 0) return this->x;
        if (idx == 1) return this->y;
        if (idx == 2) return this->z;

        return this->w;
    }

    /// Вспомогательные методы

    float Vec4::length() const noexcept {
        return std::sqrt(
            this->x * this->x +
            this->y * this->y +
            this->z * this->z +
            this->w * this->w
        );
    }

    float Vec4::dot(const Vec4& other) const noexcept {
        return this->x * other.x +
               this->y * other.y +
               this->z * other.z +
               this->w * other.w;
    }

    Vec4 Vec4::normalize() const noexcept {
        float len = this->length();

        if (len <= EPSILON) return Vec4(0.f, 0.f, 0.f, 0.f);

        return Vec4(
            this->x / len,
            this->y / len,
            this->z / len,
            this->w / len
        );
    }

    /// Операции с векторами

    Vec4 Vec4::operator+() const noexcept {
        return *this;
    }

    Vec4 Vec4::operator-() const noexcept {
        return Vec4(-this->x, -this->y, -this->z, -this->w);
    }

    Vec4 Vec4::operator+(const Vec4& other) const noexcept {
        return Vec4(
            this->x + other.x,
            this->y + other.y,
            this->z + other.z,
            this->w + other.w
        );
    }

    Vec4& Vec4::operator+=(const Vec4& other) noexcept {
        this->x += other.x;
        this->y += other.y;
        this->z += other.z;
        this->w += other.w;

        return *this;
    }

    Vec4 Vec4::operator-(const Vec4& other) const noexcept {
        return Vec4(
            this->x - other.x,
            this->y - other.y,
            this->z - other.z,
            this->w - other.w
        );
    }

    Vec4& Vec4::operator-=(const Vec4& other) noexcept {
        this->x -= other.x;
        this->y -= other.y;
        this->z -= other.z;
        this->w -= other.w;

        return *this;
    }

    Vec4 Vec4::operator*(float scalar) const noexcept {
        return Vec4(
            this->x * scalar,
            this->y * scalar,
            this->z * scalar,
            this->w * scalar
        );
    }

    Vec4& Vec4::operator*=(float scalar) noexcept {
        this->x *= scalar;
        this->y *= scalar;
        this->z *= scalar;
        this->w *= scalar;

        return *this;
    }

    Vec4 Vec4::operator/(float scalar) const {
        if (scalar == 0.f) throw std::domain_error("Vec4: division by zero");

        return Vec4(
            this->x / scalar,
            this->y / scalar,
            this->z / scalar,
            this->w / scalar
        );
    }

    Vec4& Vec4::operator/=(float scalar) {
        if (scalar == 0.f) throw std::domain_error("Vec4: division by zero");

        this->x /= scalar;
        this->y /= scalar;
        this->z /= scalar;
        this->w /= scalar;

        return *this;
    }
}
