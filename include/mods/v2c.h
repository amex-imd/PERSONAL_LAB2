#ifndef __IMD_V2C_H__
#define __IMD_V2C_H__

#include "proj/iproj.h"
#include "baseMod.h"

namespace IMD {
    class V2C : public baseMod { // Обёртка View to Clip
    public:
        const IProj* proj;
        Vec4 modify(const Vec4& vec4) const noexcept override;
    };
}

#endif