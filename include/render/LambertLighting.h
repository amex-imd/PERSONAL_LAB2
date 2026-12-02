
#ifndef __IMD_LAMBERT_LIGHTING_H__
#define __IMD_LAMBERT_LIGHTING_H__

#include "ilightingModel.h"
#include "math/vec.h"
#include "renderContext.h"

namespace IMD {
    class LambertLighting final : public ILightingModel // Модель освщения Ламберта
    {
    public:
        Vec3 illuminate(const RenderContext& context, const Vec3& position, const Vec3& normal, size_t materialIndex) const override; // Вычисляет итоговый цвет точки с учётом освещения
    };
}

#endif
