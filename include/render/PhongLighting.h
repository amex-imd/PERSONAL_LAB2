
#ifndef __IMD_PHONG_LIGHTING_H__
#define __IMD_PHONG_LIGHTING_H__

#include "ilightingModel.h"
#include "renderContext.h"
#include "math/vec.h"

namespace IMD {
    class PhongLighting final : public ILightingModel // Модель Фонга
    {
    public:
        Vec3 illuminate(const RenderContext& context, const Vec3& position, const Vec3& normal, size_t materialIndex) const override; // Вычисляет итоговый цвет точки с учётом освещения
    };
}

#endif
