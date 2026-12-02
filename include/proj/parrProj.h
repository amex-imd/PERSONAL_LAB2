#ifndef __IMD_PARR_PROJ_H__
#define __IMD_PARR_PROJ_H__

#include "iproj.h"
#include "math/mat.h"

namespace IMD {
    class ParrProj final : public IProj { // Класс параллельной проекции
    public:
        float left, right;
        float bottom, top;
        float zNear, zFar;

        Mat4 projMat() const noexcept override; // Возвращает матрицу параллельной проекции
    };
}

#endif
