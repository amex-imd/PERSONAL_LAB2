#ifndef __IMD_IRENDER_H__
#define __IMD_IRENDER_H__

#include "renderContext.h"

namespace IMD {

    class IRender {
    public:
        virtual ~IRender() = default;
        virtual void render(const RenderContext& context) = 0; // Рендеринг
    };

}

#endif