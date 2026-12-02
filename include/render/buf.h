#ifndef __IMD_BUF_H__
#define __IMD_BUF_H__

#include <cstddef>

#include "math/vec.h"

namespace IMD {

    class Buf // Класс буфера
    {
    private:
        int __width, __height;

        float* __depth;
        Vec3* __color;

        void __clear() noexcept; // Освобождает память буферов
        void __allocate(); // Выделяет память под буферы

    public:
        Buf(int width, int height); // Создаёт буфер заданного размера
        ~Buf();

        Buf(const Buf&) = delete;
        Buf& operator=(const Buf&) = delete;

        Buf(Buf&& other) noexcept; // Перемещающий конструктор
        Buf& operator=(Buf&& other) noexcept; // Перемещающее присваивание

        void clearColor(const Vec3& color = Vec3()); // Очищает цветовой буфер
        void clearDepth(); // Очищает буфер глубины

        bool testAndSet(int x, int y, float depth); // Проверяет и записывает глубину пикселя
        void setPixel(int x, int y, const Vec3& color); // Записывает цвет пикселя
        Vec3 getPixel(int x, int y) const; // Возвращает цвет пикселя

        int width() const noexcept; // Возвращает ширину буфера
        int height() const noexcept; // Возвращает высоту буфера
        void addPixel(int x, int y, const Vec3& color); // Аддитивно накапливает цвет пикселя
    };

}

#endif