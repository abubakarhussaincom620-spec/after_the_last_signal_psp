#ifndef PALETTE_H
#define PALETTE_H

#include <stdint.h>

/*
 * ABGR 8888 packing macro matching PSP GU_COLOR / GU_PSM_8888 byte order.
 * Inspired by Make-It-Realistic visual rules:
 * - Natural/outdoor tones stay desaturated (under ~60% saturation)
 * - No neon greens or pure white (#FFFFFF) walls
 * - Warm muted interior light vs. cool slate coastal daylight
 */
#define RGBA8888(r, g, b, a) \
    (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

/* Coastal overcast sky & fog (blended seamlessly at horizon) */
#define COL_SKY_ZENITH      RGBA8888(74,  92, 108, 255)
#define COL_SKY_HORIZON     RGBA8888(136, 146, 152, 255)
#define COL_FOG_COASTAL     RGBA8888(122, 132, 138, 255)

/* Dominant directional light & weak ambient (high figure-ground contrast) */
#define COL_SUN_DIFFUSE     RGBA8888(232, 206, 174, 255) /* Late afternoon muted amber */
#define COL_SUN_SPECULAR    RGBA8888(210, 198, 180, 255)
#define COL_AMBIENT_INDOOR  RGBA8888(66,  72,  82,  255) /* Weak cool fill so dark corners read */
#define COL_AMBIENT_OUTDOOR RGBA8888(84,  94, 106,  255)
#define COL_LAMP_WARM       RGBA8888(240, 188, 122, 255) /* Apartment table lamp */

/* Apartment interior — two-tone weathered plaster, worn wood, dull fabric */
#define COL_WALL_UPPER      RGBA8888(168, 162, 148, 255) /* Aged off-white plaster */
#define COL_WALL_LOWER      RGBA8888(92,  106, 100, 255) /* Oil-paint muted sage dado */
#define COL_WALL_TRIM       RGBA8888(72,  66,  58,  255) /* Dark skirting / stripe */
#define COL_WALL_GRIME      RGBA8888(62,  58,  52,  255) /* Floor-corner vertex grime */
#define COL_CEILING         RGBA8888(126, 124, 118, 255)
#define COL_FLOOR_WOOD      RGBA8888(102, 82,  64,  255)
#define COL_FLOOR_DARK      RGBA8888(70,  56,  44,  255)
#define COL_RUG_MUTED       RGBA8888(96,  68,  60,  255)
#define COL_DOOR_WOOD       RGBA8888(84,  64,  48,  255)
#define COL_METAL_RUST      RGBA8888(96,  78,  68,  255)
#define COL_METAL_DARK      RGBA8888(46,  48,  52,  255)
#define COL_BED_SHEET       RGBA8888(152, 146, 134, 255)
#define COL_BED_BLANKET     RGBA8888(68,  78,  86,  255)

/* Greyhaven exterior — weathered asphalt, concrete, brick, coastal foliage */
#define COL_ASPHALT         RGBA8888(86,  86,  84,  255)
#define COL_ASPHALT_WET     RGBA8888(58,  60,  62,  255)
#define COL_SIDEWALK        RGBA8888(126, 124, 116, 255)
#define COL_ROAD_MARKING    RGBA8888(178, 174, 158, 255) /* Faded, never pure white */
#define COL_GRASS_DULL      RGBA8888(74,  88,  48,  255)
#define COL_BLDG_BRICK      RGBA8888(116, 82,  70,  255)
#define COL_BLDG_CONCRETE   RGBA8888(118, 118, 112, 255)
#define COL_BLDG_PLASTER    RGBA8888(138, 132, 118, 255)
#define COL_WINDOW_DARK     RGBA8888(34,  42,  48,  255)
#define COL_WINDOW_LIT      RGBA8888(212, 178, 118, 255)

/* Ethan (protagonist) — readable silhouette against muted backgrounds */
#define COL_ETHAN_SKIN      RGBA8888(188, 148, 122, 255)
#define COL_ETHAN_HAIR      RGBA8888(52,  40,  32,  255)
#define COL_ETHAN_JACKET    RGBA8888(62,  74,  64,  255) /* Olive-slate jacket */
#define COL_ETHAN_SHIRT     RGBA8888(144, 140, 128, 255)
#define COL_ETHAN_JEANS     RGBA8888(54,  62,  74,  255) /* Worn denim */
#define COL_ETHAN_BOOTS     RGBA8888(36,  30,  26,  255) /* Darker than trousers */

/* Contact shadow & UI */
#define COL_SHADOW_BLOB     RGBA8888(16,  18,  20,  150)
#define COL_UI_BG           RGBA8888(14,  18,  22,  190)
#define COL_UI_TEXT         RGBA8888(226, 224, 214, 235)
#define COL_UI_DIM          RGBA8888(154, 158, 160, 210)
#define COL_UI_ACCENT       RGBA8888(212, 162, 92,  255)
#define COL_UI_HEALTH       RGBA8888(168, 72,  64,  255)
#define COL_UI_STAMINA      RGBA8888(102, 148, 112, 255)

#endif /* PALETTE_H */
