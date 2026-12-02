
#ifndef __IMD_IRAY_INTERSECT_H__
#define __IMD_IRAY_INTERSECT_H__

#include "ray.h"
#include "hit.h"

namespace IMD
{
    class IRayIntersect // Интерфейс поиска пересечения луча
    {
    public:
        virtual ~IRayIntersect() = default;

        virtual bool intersect(const Ray& ray, float minDistance, float maxDistance, Hit& hit) const = 0; // Проверяет пересечение луча с геометрией и сохраняет ближайшее пересечение    };
    };
}

#endif
