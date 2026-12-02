#ifndef __IMD_PRES_PROJ_H__
#define __IMD_PRES_PROJ_H__

#include "iproj.h"
#include "math/mat.h"

namespace IMD {
    class PersProj : public IProj { // Класс перспективной проекции
    public:
        float fov, aspect, zNear, zFar;

        Mat4 projMat() const noexcept override;
    };
}

#endif