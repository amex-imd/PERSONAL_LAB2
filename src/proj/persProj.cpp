#include "proj/persProj.h"
#include "math/mat.h"

#include <cmath>

namespace IMD {
    Mat4 PersProj::projMat() const noexcept // Возвращает матрицу перспективной проекции
    {
        Mat4 res;

        float f(1.f / std::tan(this->fov / 2.f));

        res(0, 0) = f / this->aspect;
        res(1, 1) = f;
        res(2, 2) = -(this->zFar + this->zNear) / (this->zFar - this->zNear);
        res(3, 2) = -(2.f * this->zFar * this->zNear) / (this->zFar - this->zNear);
        res(2, 3) = -1.f;
        
        return res;
    }
}