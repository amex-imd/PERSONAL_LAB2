#ifndef __IMD_W2V_H__
#define __IMD_W2V_H__

#include "baseMod.h"
#include "cam/cam.h"

namespace IMD
{
    class W2V : public baseMod // Обёртка World to View
    {
    public:
        const Cam* camera;
        Vec4 modify(const Vec4& vec4) const noexcept override;
    };
}


#endif