#include "ray/hit.h"
#include "math/vec.h"
#include "consts/consts.h"

namespace IMD {

    void Hit::faceNormal(const Vec3& rayDirection, const Vec3& outwardNormal) noexcept // Определяет ориентацию нормали относительно луча
    {
        this->frontFace = rayDirection.dot(outwardNormal) < EPSILON;
        this->geometricNormal = this->frontFace ? outwardNormal : outwardNormal * -1.f;
    }

}
