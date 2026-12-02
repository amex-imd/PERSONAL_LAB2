#include "mods/baseMod.h"
#include "mods/l2w.h"
#include "math/vec.h"

namespace IMD {
    Vec4 L2W::modify(const Vec4& vec4) const noexcept
    {
        return baseMod::modify(vec4 * this->modelMat);
    }
}