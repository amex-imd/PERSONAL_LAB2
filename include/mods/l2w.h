#ifndef __IMD_L2W_H__
#define __IMD_L2W_H__

#include "math/vec.h"
#include "baseMod.h"
#include "math/mat.h"

namespace IMD
{
    class L2W : public baseMod // Обёртка Local to World
    {
    public:
        Mat4 modelMat;
        Vec4 modify(const Vec4& vec4) const noexcept override;
    };
}

#endif