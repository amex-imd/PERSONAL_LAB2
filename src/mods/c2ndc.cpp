#include "mods/c2ndc.h"
#include "mods/baseMod.h"
#include "math/vec.h"

namespace IMD {
    Vec4 C2NDC::modify(const Vec4& vec4) const noexcept
    {
        return baseMod::modify(vec4 / vec4.w);
    }
}