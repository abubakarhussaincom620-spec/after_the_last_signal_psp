#include "textures.h"
#include "palette.h"
#include <math.h>

static uint32_t hash2i(int x, int y, uint32_t seed) {
    uint32_t h = ((uint32_t)x * 374761393u + (uint32_t)y * 668265263u) ^ seed;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static uint32_t scale_rgb(uint32_t col, float k, uint8_t alpha) {
    int r = (int)((col & 0xFFu) * k);
    int g = (int)(((col >> 8) & 0xFFu) * k);
    int b = (int)(((col >> 16) & 0xFFu) * k);
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    return RGBA8888(r, g, b, alpha);
}

void textures_generate(ProceduralTextures *tex) {
    int x, y;
    for (y = 0; y < TEX_SIZE; ++y) {
        for (x = 0; x < TEX_SIZE; ++x) {
            int idx = y * TEX_SIZE + x;
            float n = (float)(hash2i(x, y, 11u) & 0xFFu) / 255.0f;
            float coarse = (float)(hash2i(x / 4, y / 4, 29u) & 0xFFu) / 255.0f;

            /* 1. Two-tone weathered apartment wall (Make-It-Realistic #32 & #38) */
            {
                float grime = 1.0f;
                uint32_t base = COL_WALL_UPPER;
                if (y < 6) {
                    /* Dark baseboard skirting */
                    base = COL_WALL_TRIM;
                } else if (y < 24) {
                    /* Lower washable oil-paint dado */
                    base = COL_WALL_LOWER;
                    if (y < 12) {
                        grime = 0.72f + 0.023f * (float)(y - 6);
                    }
                } else if (y == 24 || y == 25) {
                    /* Subtle 3cm dividing painted stripe */
                    base = COL_WALL_TRIM;
                } else {
                    /* Upper peeling off-white plaster with faint vertical streaks */
                    float streak = (float)(hash2i(x / 2, 0, 53u) & 0xFFu) / 255.0f;
                    grime = 0.92f + (coarse - 0.5f) * 0.14f - (streak > 0.78f ? 0.08f : 0.0f);
                }
                tex->plaster[idx] = scale_rgb(base, grime + (n - 0.5f) * 0.07f, 255);
            }

            /* 2. Worn wooden floorboards (Make-It-Realistic #39) */
            {
                int plank = y / 8;
                int seam_y = y % 8;
                int joint_x = (x + plank * 23) % 32;
                float plank_tint = 0.88f + ((float)(hash2i(plank, 3, 71u) & 0xFFu) / 255.0f) * 0.24f;
                float grain = sinf((float)y * 1.9f + (float)x * 0.12f + coarse * 1.7f) * 0.05f;
                float gap = (seam_y == 0 || joint_x == 0) ? 0.56f : 1.0f;
                tex->wood[idx] = scale_rgb(COL_FLOOR_WOOD, (plank_tint + grain + (n - 0.5f) * 0.06f) * gap, 255);
            }

            /* 3. Cracked coastal asphalt (Make-It-Realistic #21 & #41) */
            {
                float grit = 0.86f + n * 0.24f + (coarse - 0.5f) * 0.14f;
                int crack = ((x + y / 3) % 31 == 0 && coarse > 0.45f) ||
                            ((x * 2 - y) % 47 == 0 && n > 0.60f);
                float wheel_dark = (x > 12 && x < 24) || (x > 40 && x < 52) ? 0.88f : 1.0f;
                uint32_t base = crack ? COL_ASPHALT_WET : COL_ASPHALT;
                tex->asphalt[idx] = scale_rgb(base, grit * wheel_dark, 255);
            }

            /* 4. Muted coastal brick / weathered concrete facade */
            {
                int row = y / 8;
                int mortar_y = (y % 8 == 0);
                int mortar_x = (((x + (row & 1) * 8) % 16) == 0);
                float block_var = 0.88f + ((float)(hash2i((x + (row & 1) * 8) / 16, row, 97u) & 0xFFu) / 255.0f) * 0.24f;
                float rain_stain = 1.0f - (float)(y > 46 ? (y - 46) : 0) * 0.012f;
                if (mortar_y || mortar_x) {
                    tex->brick[idx] = scale_rgb(COL_BLDG_CONCRETE, 0.72f + (n - 0.5f) * 0.08f, 255);
                } else {
                    tex->brick[idx] = scale_rgb(COL_BLDG_BRICK, (block_var + (n - 0.5f) * 0.09f) * rain_stain, 255);
                }
            }

            /* 5. Soft radial contact shadow blob (Make-It-Realistic #7) */
            {
                float u = ((float)x + 0.5f) / (float)TEX_SIZE * 2.0f - 1.0f;
                float v = ((float)y + 0.5f) / (float)TEX_SIZE * 2.0f - 1.0f;
                float r2 = u * u + v * v;
                float a = 0.0f;
                if (r2 < 1.0f) {
                    float falloff = 1.0f - r2;
                    a = falloff * falloff * 0.62f;
                }
                tex->shadow[idx] = RGBA8888(10, 12, 14, (uint8_t)(a * 255.0f));
            }
        }
    }
}
