#ifndef __IMD_BASE_MOD_H__
#define __IMD_BASE_MOD_H__

#include "imod.h"
#include "math/vec.h"

namespace IMD
{
    class baseMod : public IMod // Класс базовой обёртки, который делегирует выполнение другой обёртке
    {
    public:
        IMod* wrapper = nullptr;
        Vec4 modify(const Vec4& vec4) const noexcept override;
    };
}

#endif