
#ifndef __IMD_BLINN_PHONG_LIGHTING_H__
#define __IMD_BLINN_PHONG_LIGHTING_H__

#include "iLightingModel.h"
#include "math/vec.h"
#include "renderContext.h"

namespace IMD {
    class BlinnPhongLighting final : public ILightingModel // Модель освещения Блинна-Фонга
    {
    public:
        Vec3 illuminate(const RenderContext& context, const Vec3& position, const Vec3& normal, size_t materialIndex) const override; // Вычисляет итоговый цвет точки с учётом освещения
    };
}

#endif
