#ifndef __IMD_MOD_H__
#define __IMD_MOD_H__

#include "math/vec.h"

namespace IMD
{
    class IMod // Интерфейс класс-обёртки преобразования
    {
    public:
        virtual Vec4 modify(const Vec4& vec4) const noexcept = 0; // Модифицирует точку с координатами vec4
    };
}

#endif