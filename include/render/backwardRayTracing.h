#ifndef __IMD_BACKWARD_RAY_TRACING_H__
#define __IMD_BACKWARD_RAY_TRACING_H__

#include "irender.h"

#include <cstddef>

namespace IMD
{
    class BackwardRayTracing final : public IRender
    {
    private:
        size_t __maxReflectionDepth = 3; // Глубина рекурсии (отражения + преломления)
        bool __shadows = true; // Наличие теней
        size_t __raysPerPixel = 4; // Число лучей на пиксель
        size_t __diffuseSamples = 0; // Сколько лучей на диффузное отражение
        float __ior = 1.5f; // Показатель преломления по умолчанию (если в материале не задан)
    public:
        BackwardRayTracing() = default;

        void maxReflectionDepth(size_t depth) noexcept;
        size_t maxReflectionDepth() const noexcept;

        void shadows(bool enabled) noexcept;
        bool shadows() const noexcept;

        void raysPerPixel(size_t rays) noexcept;
        size_t raysPerPixel() const noexcept;

        void diffuseSamples(size_t samples) noexcept;
        size_t diffuseSamples() const noexcept;

        void ior(float value) noexcept;
        float ior() const noexcept;

        void render(const RenderContext& context) override;
    };
}

#endif