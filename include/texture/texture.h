
#ifndef __IMD_TEXTURE_H__
#define __IMD_TEXTURE_H__

#include "math/vec.h"

#include <vector>
#include <cstddef>

namespace IMD {

    enum class TextureAddressMode {
        Repeat,
        Clamp
    };

    enum class TextureFilter {
        Nearest,
        Bilinear
    };

    class Texture {
    private:
        size_t width = 0;
        size_t height = 0;

        // RGB-пиксели в линейном порядке: сверху вниз, слева направо.
        std::vector<Vec3> pixels;

        TextureAddressMode addressMode = TextureAddressMode::Repeat;
        TextureFilter filter = TextureFilter::Bilinear;

        float address(float value) const noexcept;

        Vec3 getPixel(
            int x,
            int y
        ) const noexcept;

        Vec3 sampleNearest(
            float u,
            float v
        ) const noexcept;

        Vec3 sampleBilinear(
            float u,
            float v
        ) const noexcept;

    public:
        Texture() = default;

        Texture(
            size_t width,
            size_t height,
            const std::vector<Vec3>& pixels
        );

        bool create(
            size_t width,
            size_t height,
            const std::vector<Vec3>& pixels
        );

        void clear() noexcept;

        bool empty() const noexcept;

        size_t getWidth() const noexcept;
        size_t getHeight() const noexcept;

        void setAddressMode(TextureAddressMode mode) noexcept;
        void setFilter(TextureFilter filter) noexcept;

        Vec3 sample(float u, float v) const noexcept;
    };

}

#endif
