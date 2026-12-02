#include "mods/baseMod.h"
#include "math/vec.h"

namespace IMD {
    Vec4 baseMod::modify(const Vec4& vec4) const noexcept
    {
        if (this->wrapper == nullptr) return vec4;
        return this->wrapper->modify(vec4); // Делегирует работу другой обёртке
    }
}
