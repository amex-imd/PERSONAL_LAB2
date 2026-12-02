
#ifndef __IMD_RADIOSITY_H__
#define __IMD_RADIOSITY_H__

#include "irender.h"
#include "renderContext.h"
#include "patch.h"

#include <cstddef>
#include <vector>

namespace IMD
{
    class Radiosity final : public IRender
    {
    private:
        std::vector<Patch> __patches;

        size_t __subdivisions = 64;
        size_t __maxIterations = 16192;
        float __energyThreshold = 1e-12f;

        float __formFactor(const Patch& source, const Patch& receiver, const RenderContext& context);
        void __subdivPatch(const Patch& patch);
        void __genPatches(const RenderContext& context);
        void __calcStartCond(const RenderContext& context);
        void __propogateE(const RenderContext& context);
        void __renderPatches(const RenderContext& context);
        void __smoothPatches();

    public:
        void subdivisions(size_t value) noexcept;
        size_t subdivisions() const noexcept;

        void maxIterations(size_t value) noexcept;
        size_t maxIterations() const noexcept;

        void energyThreshold(float value) noexcept;
        float energyThreshold() const noexcept;

        void render(const RenderContext& context) override;
    };

}

#endif
