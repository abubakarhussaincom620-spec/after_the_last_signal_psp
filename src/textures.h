#ifndef TEXTURES_H
#define TEXTURES_H

#include <stdint.h>

#define TEX_SIZE 64

typedef struct {
    uint32_t plaster[TEX_SIZE * TEX_SIZE];
    uint32_t wood[TEX_SIZE * TEX_SIZE];
    uint32_t asphalt[TEX_SIZE * TEX_SIZE];
    uint32_t brick[TEX_SIZE * TEX_SIZE];
    uint32_t shadow[TEX_SIZE * TEX_SIZE];
} ProceduralTextures;

void textures_generate(ProceduralTextures *tex);

#endif /* TEXTURES_H */
