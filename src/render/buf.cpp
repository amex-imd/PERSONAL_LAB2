#include "render/buf.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace IMD {

    void Buf::__clear() noexcept // Освобождает память буферов
    {
        delete[] this->__depth;
        delete[] this->__color;

        this->__depth = nullptr;
        this->__color = nullptr;
    }

    void Buf::__allocate() // Выделяет память под буферы
    {
        size_t count(this->__width * this->__height);

        this->__depth = new float[count]();
        this->__color = new Vec3[count]();
    }

    Buf::Buf(int width, int height) : __width(width), __height(height), __depth(nullptr), __color(nullptr) // Создаёт буфер заданного размера
    {
        if (width <= 0 || height <= 0)
            throw std::invalid_argument("Buf: invalid dimensions");

        this->__allocate();
    }

    Buf::~Buf()
    {
        this->__clear();
    }

    Buf::Buf(Buf&& other) noexcept : __width(other.__width), __height(other.__height), __depth(other.__depth), __color(other.__color) // Перемещающий конструктор
    {
        other.__width = 0;
        other.__height = 0;
        other.__depth = nullptr;
        other.__color = nullptr;
    }

    Buf& Buf::operator=(Buf&& other) noexcept // Перемещающее присваивание
    {
        if (this != &other) {
            this->__clear();

            this->__width = other.__width;
            this->__height = other.__height;
            this->__depth = other.__depth;
            this->__color = other.__color;

            other.__width = 0;
            other.__height = 0;
            other.__depth = nullptr;
            other.__color = nullptr;
        }

        return *this;
    }

    void Buf::clearColor(const Vec3& color) // Очищает цветовой буфер
    {
        if (!this->__color) return;

        size_t count(this->__width * this->__height);

        std::fill(this->__color, this->__color + count, color);
    }

    void Buf::clearDepth() // Очищает буфер глубины
    {
        if (!this->__depth) return;

        size_t count(this->__width * this->__height);

        std::fill(this->__depth, this->__depth + count, std::numeric_limits<float>::infinity());
    }

    bool Buf::testAndSet(int x, int y, float depth) // Проверяет и записывает глубину пикселя
    {
        if (x < 0 || y < 0 || x >= this->__width || y >= this->__height) return false;
        if (!this->__depth) return false;
        if (!std::isfinite(depth) || depth < 0.f || depth > 1.f) return false;

        size_t idx(y * this->__width + x);

        // Чем меньше глубина, тем ближе фрагмент
        if (depth >= this->__depth[idx])
            return false;

        this->__depth[idx] = depth;

        return true;
    }

    void Buf::setPixel(int x, int y, const Vec3& color) // Записывает цвет пикселя
    {
        if (x < 0 || y < 0 || x >= this->__width || y >= this->__height)
            throw std::invalid_argument("The wrong position");

        if (!this->__color)
            throw std::runtime_error("Buf: color buffer is not allocated");

        size_t idx(y * this->__width + x);

        this->__color[idx] = color;
    }

    Vec3 Buf::getPixel(int x, int y) const // Возвращает цвет пикселя
    {
        if (x < 0 || y < 0 || x >= this->__width || y >= this->__height)
            throw std::invalid_argument("The wrong position");

        if (!this->__color)
            throw std::runtime_error("Buf: color buffer is not allocated");

        size_t idx(y * this->__width + x);

        return this->__color[idx];
    }

    int Buf::width() const noexcept // Возвращает ширину буфера
    {
        return this->__width;
    }

    int Buf::height() const noexcept // Возвращает высоту буфера
    {
        return this->__height;
    }
    void Buf::addPixel(int x, int y, const Vec3& color) // Аддитивно накапливает цвет пикселя
{
    if (x < 0 || y < 0 || x >= this->__width || y >= this->__height)
        throw std::invalid_argument("The wrong position");

    if (!this->__color)
        throw std::runtime_error("Buf: color buffer is not allocated");

    size_t idx(y * this->__width + x);

    this->__color[idx] += color;
}

}