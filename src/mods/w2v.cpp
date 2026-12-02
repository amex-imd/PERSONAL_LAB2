#include "mods/baseMod.h"
#include "mods/w2v.h"
#include "math/vec.h"

namespace IMD {
    Vec4 W2V::modify(const Vec4& vec4) const noexcept
    {
        return baseMod::modify(vec4 * this->camera->viewMat());
    }
}