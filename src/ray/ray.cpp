#include "math/vec.h"
#include "ray/ray.h"

namespace IMD {

    Ray::Ray(const Vec3& origin, const Vec3& direction) noexcept : origin(origin), direction(direction.normalize()) {}

    Vec3 Ray::at(float distance) const noexcept // Возвращает точку на луче
    {
        return this->origin + this->direction * distance;
    }

}
