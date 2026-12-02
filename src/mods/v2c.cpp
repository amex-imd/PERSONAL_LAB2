#include "mods/baseMod.h"
#include "mods/v2c.h"
#include "math/vec.h"

namespace IMD {
    Vec4 V2C::modify(const Vec4& vec4) const noexcept
    {
        if (this->proj == nullptr) return Vec4();
        return baseMod::modify(vec4 * this->proj->projMat());
    }
}