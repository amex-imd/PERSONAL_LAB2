#include "math/mat.h"
#include "math/vec.h"

#include <stdexcept>

namespace IMD {
    Mat3::Mat3() : __data(new float[SIZE]()) {} // Создаёт нулевую матрицу

    Mat3::Mat3(const Mat3& other) : __data(new float[SIZE]()) // Создаёт копию матрицы
    {
        if (other.__data != nullptr)
            for(size_t i(0); i < SIZE; ++i)
                this->__data[i] = other.__data[i];
    }

    Mat3::Mat3(Mat3&& other) noexcept : __data(other.__data) // Перемещает данные матрицы
    {
        other.__data = nullptr;
    }

    Mat3::~Mat3() // Освобождает память матрицы
    {
        delete[] this->__data;
    }

    Mat3& Mat3::operator=(const Mat3& other) // Копирует значения другой матрицы
    {
        if (this != &other) {
            if (this->__data == nullptr)
                this->__data = new float[SIZE]();

            for(size_t i(0); i < SIZE; ++i)
                this->__data[i] = other.__data != nullptr ? other.__data[i] : 0.f;
        }
        return *this;
    }

    Mat3& Mat3::operator=(Mat3&& other) noexcept // Перемещает значения другой матрицы
    {
        if (this != &other) {
            delete[] this->__data;
            this->__data = other.__data;
            other.__data = nullptr;
        }
        return *this;
    }

    float& Mat3::operator()(size_t row, size_t col) // Возвращает ссылку на элемент матрицы
    {
        if (row >= 3 || col >= 3)
            throw std::out_of_range("Mat3: index out of range");

        if (this->__data == nullptr)
            throw std::runtime_error("Mat3: matrix data is unavailable");

        return this->__data[row * 3 + col];
    }

    float Mat3::operator()(size_t row, size_t col) const // Возвращает значение элемента матрицы
    {
        if (row >= 3 || col >= 3)
            throw std::out_of_range("Mat3: index out of range");

        if (this->__data == nullptr)
            throw std::runtime_error("Mat3: matrix data is unavailable");

        return this->__data[row * 3 + col];
    }

    Mat3 Mat3::identity() // Создаёт единичную матрицу
    {
        Mat3 res;
        res(0, 0) = 1.f;
        res(1, 1) = 1.f;
        res(2, 2) = 1.f;
        return res;
    }

    Mat3 Mat3::operator*(const Mat3& other) const // Возвращает произведение двух матриц
    {
        Mat3 res;
        for(size_t i(0); i < 3; ++i)
            for(size_t j(0); j < 3; ++j)
                for(size_t k(0); k < 3; ++k)
                    res(i, j) += this->operator()(i, k) * other(k, j);
        return res;
    }

    Mat4::Mat4() : __data(new float[SIZE]()) {} // Создаёт нулевую матрицу

    Mat4::Mat4(const Mat4& other) : __data(new float[SIZE]()) // Создаёт копию матрицы
    {
        if (other.__data != nullptr)
            for(size_t i(0); i < SIZE; ++i)
                this->__data[i] = other.__data[i];
    }

    Mat4::Mat4(Mat4&& other) noexcept : __data(other.__data) // Перемещает данные матрицы
    {
        other.__data = nullptr;
    }

    Mat4::~Mat4() // Освобождает память матрицы
    {
        delete[] this->__data;
    }

    Mat4& Mat4::operator=(const Mat4& other) // Копирует значения другой матрицы
    {
        if (this != &other) {
            if (this->__data == nullptr)
                this->__data = new float[SIZE]();

            for(size_t i(0); i < SIZE; ++i)
                this->__data[i] = other.__data != nullptr ? other.__data[i] : 0.f;
        }
        return *this;
    }

    Mat4& Mat4::operator=(Mat4&& other) noexcept // Перемещает значения другой матрицы
    {
        if (this != &other) {
            delete[] this->__data;
            this->__data = other.__data;
            other.__data = nullptr;
        }
        return *this;
    }

    float& Mat4::operator()(size_t row, size_t col) // Возвращает ссылку на элемент матрицы
    {
        if (row >= 4 || col >= 4)
            throw std::out_of_range("Mat4: index out of range");

        if (this->__data == nullptr)
            throw std::runtime_error("Mat4: matrix data is unavailable");

        return this->__data[row * 4 + col];
    }

    float Mat4::operator()(size_t row, size_t col) const // Возвращает значение элемента матрицы
    {
        if (row >= 4 || col >= 4)
            throw std::out_of_range("Mat4: index out of range");

        if (this->__data == nullptr)
            throw std::runtime_error("Mat4: matrix data is unavailable");

        return this->__data[row * 4 + col];
    }

    Mat4 Mat4::identity() // Создаёт единичную матрицу
    {
        Mat4 res;
        res(0, 0) = 1.f;
        res(1, 1) = 1.f;
        res(2, 2) = 1.f;
        res(3, 3) = 1.f;
        return res;
    }

    Mat4 Mat4::operator*(const Mat4& other) const // Возвращает произведение двух матриц
    {
        Mat4 res;
        for(size_t i(0); i < 4; ++i)
            for(size_t j(0); j < 4; ++j)
                for(size_t k(0); k < 4; ++k)
                    res(i, j) += (*this)(i, k) * other(k, j);
        return res;
    }

    Vec4 operator*(const Vec4& vec4, const Mat4& mat4) // Возвращает результат умножения вектора на матрицу
    {
        Vec4 res;
        for(size_t i(0); i < 4; ++i) {
            float tmp(0.f);
            for(size_t j(0); j < 4; ++j)
                tmp += vec4(j) * mat4(j, i);
            res(i) = tmp;
        }
        return res;
    }
}