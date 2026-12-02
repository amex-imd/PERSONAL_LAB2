#ifndef __IMD_MAT_H__
#define __IMD_MAT_H__

#include "vec.h"

#include <cstddef>

namespace IMD
{
    struct Mat3 // Структура матрица размера 3x3
    {
    private:
        static constexpr size_t SIZE = 9; // Размер массива матрицы 3x3
        float* __data; // Массив элементов матрицы, порядок по строкам
    public:
        Mat3(); // Создаёт нулевую матрицу
        Mat3(const Mat3& other); // Создаёт копию матрицы
        Mat3(Mat3&& other) noexcept; // Перемещает данные матрицы
        ~Mat3(); // Освобождает память матрицы

        Mat3& operator=(const Mat3& other); // Копирует значения другой матрицы
        Mat3& operator=(Mat3&& other) noexcept; // Перемещает значения другой матрицы

        // Индексация
        float& operator()(size_t row, size_t col); // Возвращает ссылку на элемент матрицы
        float operator()(size_t row, size_t col) const; // Возвращает значение элемента матрицы

        // Единичная матрица
        static Mat3 identity(); // Создаёт единичную матрицу

        // Произведение матриц
        Mat3 operator*(const Mat3& other) const; // Возвращает произведение двух матриц
    };

    struct Mat4 // Структура матрица размера 4x4
    {
    private:
        static constexpr size_t SIZE = 16; // Размер массива матрицы 4x4
        float* __data; // Массив элементов матрицы, порядок по строкам
    public:
        Mat4(); // Создаёт нулевую матрицу
        Mat4(const Mat4& other); // Создаёт копию матрицы
        Mat4(Mat4&& other) noexcept; // Перемещает данные матрицы
        ~Mat4(); // Освобождает память матрицы

        Mat4& operator=(const Mat4& other); // Копирует значения другой матрицы
        Mat4& operator=(Mat4&& other) noexcept; // Перемещает значения другой матрицы

        // Индексация
        float& operator()(size_t row, size_t col); // Возвращает ссылку на элемент матрицы
        float operator()(size_t row, size_t col) const; // Возвращает значение элемента матрицы

        // Единичная матрица
        static Mat4 identity(); // Создаёт единичную матрицу

        // Произведение матриц
        Mat4 operator*(const Mat4& other) const; // Возвращает произведение двух матриц

        friend Vec4 operator*(const Vec4& vec4, const Mat4& mat4); // Умножает вектор на матрицу
    };
}

#endif