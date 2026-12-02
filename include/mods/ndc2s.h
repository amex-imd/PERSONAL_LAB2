#ifndef __IMD_NDC2S_H__
#define __IMD_NDC2S_H__

#include "math/vec.h"
#include "baseMod.h"

namespace IMD
{
    class NDC2S : public baseMod // Обёртка NDC to Screen Coordinates
    {
    public:
        size_t width, height;
        Vec4 modify(const Vec4& vec4) const noexcept override;
    };
}

#endif