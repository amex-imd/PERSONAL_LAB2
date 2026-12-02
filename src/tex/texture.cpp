
#include "texture/texture.h"

#include <algorithm>
#include <cmath>

namespace IMD {

    Texture::Texture(
        size_t width,
        size_t height,
        const std::vector<Vec3>& pixels
    ) {
        create(width, height, pixels);
    }

    bool Texture::create(
        size_t width,
        size_t height,
        const std::vector<Vec3>& pixels
    ) {
        if (width == 0 || height == 0)
            return false;

        if (width > static_cast<size_t>(-1) / height)
            return false;

        if (pixels.size() != width * height)
            return false;

        this->width = width;
        this->height = height;
        this->pixels = pixels;

        return true;
    }

    void Texture::clear() noexcept {
        width = 0;
        height = 0;
        pixels.clear();
    }

    bool Texture::empty() const noexcept {
        return width == 0 || height == 0 || pixels.empty();
    }

    size_t Texture::getWidth() const noexcept {
        return width;
    }

    size_t Texture::getHeight() const noexcept {
        return height;
    }

    void Texture::setAddressMode(
        TextureAddressMode mode
    ) noexcept {
        addressMode = mode;
    }

    void Texture::setFilter(
        TextureFilter filter
    ) noexcept {
        this->filter = filter;
    }

    float Texture::address(float value) const noexcept {
        if (addressMode == TextureAddressMode::Repeat) {
            value -= std::floor(value);
            return value;
        }

        return std::clamp(value, 0.f, 1.f);
    }

    Vec3 Texture::getPixel(
        int x,
        int y
    ) const noexcept {
        x = std::clamp(x, 0, static_cast<int>(width) - 1);
        y = std::clamp(y, 0, static_cast<int>(height) - 1);

        return pixels[
            static_cast<size_t>(y) * width +
            static_cast<size_t>(x)
        ];
    }

    Vec3 Texture::sampleNearest(
        float u,
        float v
    ) const noexcept {
        const int x = static_cast<int>(
            u * static_cast<float>(width)
        );

        const int y = static_cast<int>(
            (1.f - v) * static_cast<float>(height)
        );

        return getPixel(x, y);
    }

    Vec3 Texture::sampleBilinear(
        float u,
        float v
    ) const noexcept {
        const float x = u * static_cast<float>(width - 1);
        const float y = (1.f - v) * static_cast<float>(height - 1);

        const int x0 = static_cast<int>(std::floor(x));
        const int y0 = static_cast<int>(std::floor(y));

        const int x1 = x0 + 1;
        const int y1 = y0 + 1;

        const float tx = x - static_cast<float>(x0);
        const float ty = y - static_cast<float>(y0);

        const Vec3 c00 = getPixel(x0, y0);
        const Vec3 c10 = getPixel(x1, y0);
        const Vec3 c01 = getPixel(x0, y1);
        const Vec3 c11 = getPixel(x1, y1);

        const Vec3 top = c00 * (1.f - tx) + c10 * tx;
        const Vec3 bottom = c01 * (1.f - tx) + c11 * tx;

        return top * (1.f - ty) + bottom * ty;
    }

    Vec3 Texture::sample(float u, float v) const noexcept {
        if (empty())
            return Vec3(1.f, 1.f, 1.f);

        if (!std::isfinite(u) || !std::isfinite(v))
            return Vec3(1.f, 1.f, 1.f);

        u = address(u);
        v = address(v);

        if (filter == TextureFilter::Nearest)
            return sampleNearest(u, v);

        return sampleBilinear(u, v);
    }

}
