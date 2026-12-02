
#ifndef __IMD_TEXTURE_RESOURCE_H__
#define __IMD_TEXTURE_RESOURCE_H__

#include "texture/texture.h"

#include <string>

namespace IMD {

    struct TextureResource {
        std::string filepath;
        Texture texture;
    };

}

#endif
