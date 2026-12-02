#ifndef __IMD_ILIGHTING_MODEL_H__
#define __IMD_ILIGHTING_MODEL_H__

#include "render/renderContext.h"
#include "math/vec.h"

#include <cstddef>

namespace IMD
{
    class ILightingModel // Интерфейс модели освещения realtime
    {
    public:
        virtual ~ILightingModel() = default;
        virtual Vec3 illuminate(const RenderContext& context, const Vec3& position, const Vec3& normal,size_t materialIndex) const = 0; // Вычисляет итоговый цвет точки с учётом освещения
    };
}

#endif
