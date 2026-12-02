#ifndef __IMD_BARYCENTRIC_RASTERIZER_H__
#define __IMD_BARYCENTRIC_RASTERIZER_H__

#include "irender.h"
#include "iLightingModel.h"

namespace IMD {

    class BarycentricRasterizer final : public IRender // Класс растеризатора по барицентрическим координатам
    {
    private:
        const ILightingModel* __lightingModel = nullptr; // Используемая модель освещения

    public:
        BarycentricRasterizer() = default; // Конструктор по умолчанию

        explicit BarycentricRasterizer(const ILightingModel* lightingModel) noexcept; // Создаёт растеризатор с заданной моделью освещения

        void lightingModel(const ILightingModel* lightingModel) noexcept; // Устанавливает модель освещения

        const ILightingModel* lightingModel() const noexcept; // Возвращает используемую модель освещения

        void render(const RenderContext& context) override; // Выполняет растеризацию сцены
    };

}

#endif