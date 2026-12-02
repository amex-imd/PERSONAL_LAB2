#ifndef __IMD_IPROJ_H__
#define __IMD_IPROJ_H__

#include "math/mat.h"

namespace IMD {
    class IProj { // Интерфейс проекции
    public:
        virtual ~IProj() = default;

        virtual Mat4 projMat() const noexcept = 0; // Возвращает матрицу проекции
    };
}

#endif
