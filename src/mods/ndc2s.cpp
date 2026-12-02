#include "mods/baseMod.h"
#include "mods/ndc2s.h"
#include "math/vec.h"

namespace IMD {
    Vec4 NDC2S::modify(const Vec4& vec4) const noexcept
    {
        return Vec4((vec4.x * 0.5f + 0.5f) * this->width, (vec4.y * 0.5f + 0.5f) * this->height, vec4.z, vec4.w);
    }
}