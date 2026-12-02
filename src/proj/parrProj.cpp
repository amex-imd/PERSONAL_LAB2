#include "proj/parrProj.h"
#include "math/mat.h"

namespace IMD {
    Mat4 ParrProj::projMat() const noexcept // Возвращает матрицу параллельной проекции
    {
        Mat4 res;

        res(0, 0) = 2.f / (this->right - this->left);
        res(1, 1) = 2.f / (this->top - this->bottom);
        res(2, 2) = -2.f / (this->zFar - this->zNear);

        res(3, 0) = -(this->right + this->left) / (this->right - this->left);
        res(3, 1) = -(this->top + this->bottom) / (this->top - this->bottom);
        res(3, 2) = -(this->zFar + this->zNear) / (this->zFar - this->zNear);

        res(3, 3) = 1.f;

        return res;
    }
}