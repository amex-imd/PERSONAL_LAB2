#ifndef __IMD_C2NDC_H__
#define __IMD_C2NDC_H__

#include "baseMod.h"
#include "math/vec.h"

namespace IMD
{
    class C2NDC : public baseMod // Обёртка Clipping to NDC
    {
    public:
        Vec4 modify(const Vec4& vec4) const noexcept override;
    };
}

#endif