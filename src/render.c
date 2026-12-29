#include "render.h"
#include "config.h"
#include "palette.h"
#include "world.h"
#include <math.h>
#include <string.h>

#ifdef PSP
#include <pspgu.h>
#include <pspgum.h>
#include <pspdisplay.h>
#include <pspkernel.h>
#include <psputils.h>

static unsigned int __attribute__((aligned(16))) gu_list[GU_LIST_SIZE / sizeof(unsigned int)];
static ProceduralTextures *g_tex = NULL;

/* Basic 3D vertex with UV, color, normal (for GU hardware lighting + texturing) */
typedef struct {
    float u, v;
    uint32_t color;
    float nx, ny, nz;
    float x, y, z;
} LitVertex;

/* Unlit 3D vertex (sky, emissive windows, contact shadow decals, rain) */
typedef struct {
    float u, v;
    uint32_t color;
    float x, y, z;
} UnlitVertex;

/* 2D screen-space HUD vertex */
typedef struct {
    uint32_t color;
    float x, y, z;
} Vertex2D;

static void *vram_fbp0 = (void *)0;
static void *vram_fbp1 = (void *)FB_FRAME_SIZE;
static void *vram_zbp  = (void *)(FB_FRAME_SIZE * 2);

/* Upload/bind a 64x64 linear RGBA8888 procedural texture */
static void bind_texture(uint32_t *pixels, int repeat) {
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, TEX_SIZE, TEX_SIZE, TEX_SIZE, pixels);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(repeat ? GU_REPEAT : GU_CLAMP, repeat ? GU_REPEAT : GU_CLAMP);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
}

static void draw_quad_lit(float x0, float y0, float z0,
                          float x1, float y1, float z1,
                          float x2, float y2, float z2,
                          float x3, float y3, float z3,
                          float u0, float v0, float u1, float v1,
                          float nx, float ny, float nz,
                          uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3) {
    LitVertex *v = (LitVertex *)sceGuGetMemory(6 * sizeof(LitVertex));
    v[0] = (LitVertex){u0, v0, c0, nx, ny, nz, x0, y0, z0};
    v[1] = (LitVertex){u1, v0, c1, nx, ny, nz, x1, y1, z1};
    v[2] = (LitVertex){u1, v1, c2, nx, ny, nz, x2, y2, z2};
    v[3] = (LitVertex){u0, v0, c0, nx, ny, nz, x0, y0, z0};
    v[4] = (LitVertex){u1, v1, c2, nx, ny, nz, x2, y2, z2};
    v[5] = (LitVertex){u0, v1, c3, nx, ny, nz, x3, y3, z3};
    sceGumDrawArray(GU_TRIANGLES,
        GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_NORMAL_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        6, 0, v);
}

static void draw_quad_unlit(float x0, float y0, float z0,
                            float x1, float y1, float z1,
                            float x2, float y2, float z2,
                            float x3, float y3, float z3,
                            float u0, float v0, float u1, float v1,
                            uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3) {
    UnlitVertex *v = (UnlitVertex *)sceGuGetMemory(6 * sizeof(UnlitVertex));
    v[0] = (UnlitVertex){u0, v0, c0, x0, y0, z0};
    v[1] = (UnlitVertex){u1, v0, c1, x1, y1, z1};
    v[2] = (UnlitVertex){u1, v1, c2, x2, y2, z2};
    v[3] = (UnlitVertex){u0, v0, c0, x0, y0, z0};
    v[4] = (UnlitVertex){u1, v1, c2, x2, y2, z2};
    v[5] = (UnlitVertex){u0, v1, c3, x3, y3, z3};
    sceGumDrawArray(GU_TRIANGLES,
        GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        6, 0, v);
}

static void draw_box_lit(float cx, float cy, float cz,
                         float sx, float sy, float sz,
                         uint32_t col, float uv_scale) {
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    float x0 = cx - hx, x1 = cx + hx;
    float y0 = cy - hy, y1 = cy + hy;
    float z0 = cz - hz, z1 = cz + hz;
    float u = sx * uv_scale;
    float v = sy * uv_scale;
    float w = sz * uv_scale;

    /* Front (+Z) */
    draw_quad_lit(x0, y0, z1, x1, y0, z1, x1, y1, z1, x0, y1, z1, 0, 0, u, v, 0, 0, 1, col, col, col, col);
    /* Back (-Z) */
    draw_quad_lit(x1, y0, z0, x0, y0, z0, x0, y1, z0, x1, y1, z0, 0, 0, u, v, 0, 0, -1, col, col, col, col);
    /* Left (-X) */
    draw_quad_lit(x0, y0, z0, x0, y0, z1, x0, y1, z1, x0, y1, z0, 0, 0, w, v, -1, 0, 0, col, col, col, col);
    /* Right (+X) */
    draw_quad_lit(x1, y0, z1, x1, y0, z0, x1, y1, z0, x1, y1, z1, 0, 0, w, v, 1, 0, 0, col, col, col, col);
    /* Top (+Y) */
    draw_quad_lit(x0, y1, z1, x1, y1, z1, x1, y1, z0, x0, y1, z0, 0, 0, u, w, 0, 1, 0, col, col, col, col);
    /* Bottom (-Y) */
    draw_quad_lit(x0, y0, z0, x1, y0, z0, x1, y0, z1, x0, y0, z1, 0, 0, u, w, 0, -1, 0, col, col, col, col);
}

static void draw_contact_shadow(float x, float z, float y, float radius_x, float radius_z) {
    if (!g_tex) return;
    sceGuDisable(GU_LIGHTING);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuDepthMask(GU_TRUE);
    bind_texture(g_tex->shadow, 0);
    draw_quad_unlit(x - radius_x, y, z + radius_z,
                    x + radius_x, y, z + radius_z,
                    x + radius_x, y, z - radius_z,
                    x - radius_x, y, z - radius_z,
                    0, 0, 1, 1,
                    0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu);
    sceGuDepthMask(GU_FALSE);
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_LIGHTING);
}

static void draw_apartment(const World *world) {
    /* Floorboards with baked corner darkening via vertex colors */
    if (g_tex) bind_texture(g_tex->wood, 1);
    draw_quad_lit(-ROOM_HALF_W, 0.0f, ROOM_MIN_Z,
                   ROOM_HALF_W, 0.0f, ROOM_MIN_Z,
                   ROOM_HALF_W, 0.0f, ROOM_MAX_Z,
                  -ROOM_HALF_W, 0.0f, ROOM_MAX_Z,
                  0.0f, 0.0f, 3.8f, 3.4f,
                  0.0f, 1.0f, 0.0f,
                  COL_FLOOR_DARK, COL_FLOOR_DARK, 0xFFFFFFFFu, 0xFFFFFFFFu);

    /* Ceiling */
    sceGuDisable(GU_TEXTURE_2D);
    draw_quad_lit(-ROOM_HALF_W, ROOM_HEIGHT, ROOM_MAX_Z,
                   ROOM_HALF_W, ROOM_HEIGHT, ROOM_MAX_Z,
                   ROOM_HALF_W, ROOM_HEIGHT, ROOM_MIN_Z,
                  -ROOM_HALF_W, ROOM_HEIGHT, ROOM_MIN_Z,
                  0, 0, 1, 1,
                  0.0f, -1.0f, 0.0f,
                  COL_CEILING, COL_CEILING, COL_CEILING, COL_CEILING);

    /* Two-tone apartment walls using procedural plaster texture */
    if (g_tex) bind_texture(g_tex->plaster, 1);
    /* West wall */
    draw_quad_lit(-ROOM_HALF_W, 0.0f, ROOM_MIN_Z,
                  -ROOM_HALF_W, 0.0f, ROOM_MAX_Z,
                  -ROOM_HALF_W, ROOM_HEIGHT, ROOM_MAX_Z,
                  -ROOM_HALF_W, ROOM_HEIGHT, ROOM_MIN_Z,
                  0.0f, 0.0f, 3.0f, 1.0f,
                  1.0f, 0.0f, 0.0f,
                  COL_WALL_GRIME, COL_WALL_GRIME, 0xFFFFFFFFu, 0xFFFFFFFFu);
    /* East wall */
    draw_quad_lit(ROOM_HALF_W, 0.0f, ROOM_MAX_Z,
                  ROOM_HALF_W, 0.0f, ROOM_MIN_Z,
                  ROOM_HALF_W, ROOM_HEIGHT, ROOM_MIN_Z,
                  ROOM_HALF_W, ROOM_HEIGHT, ROOM_MAX_Z,
                  0.0f, 0.0f, 3.0f, 1.0f,
                  -1.0f, 0.0f, 0.0f,
                  COL_WALL_GRIME, COL_WALL_GRIME, 0xFFFFFFFFu, 0xFFFFFFFFu);
    /* South wall (entry door side) */
    draw_quad_lit(ROOM_HALF_W, 0.0f, ROOM_MAX_Z,
                 -ROOM_HALF_W, 0.0f, ROOM_MAX_Z,
                 -ROOM_HALF_W, ROOM_HEIGHT, ROOM_MAX_Z,
                  ROOM_HALF_W, ROOM_HEIGHT, ROOM_MAX_Z,
                  0.0f, 0.0f, 3.2f, 1.0f,
                  0.0f, 0.0f, -1.0f,
                  COL_WALL_GRIME, COL_WALL_GRIME, 0xFFFFFFFFu, 0xFFFFFFFFu);

    /* North wall with real window cutout looking out over Greyhaven */
    /* Left segment */
    draw_box_lit(-2.65f, ROOM_HEIGHT * 0.5f, ROOM_MIN_Z - 0.12f, 2.3f, ROOM_HEIGHT, 0.24f, 0xFFEAEAEA, 0.35f);
    /* Right segment */
    draw_box_lit( 2.65f, ROOM_HEIGHT * 0.5f, ROOM_MIN_Z - 0.12f, 2.3f, ROOM_HEIGHT, 0.24f, 0xFFEAEAEA, 0.35f);
    /* Sill below window */
    draw_box_lit( 0.0f, 0.45f, ROOM_MIN_Z - 0.12f, 3.0f, 0.90f, 0.24f, 0xFFDADADA, 0.35f);
    /* Lintel above window */
    draw_box_lit( 0.0f, 2.55f, ROOM_MIN_Z - 0.12f, 3.0f, 0.60f, 0.24f, 0xFFDADADA, 0.35f);

    /* Window frame mullions (depth offset so silhouette reads cleanly) */
    sceGuDisable(GU_TEXTURE_2D);
    draw_box_lit( 0.0f, 1.57f, ROOM_MIN_Z - 0.04f, 0.08f, 1.38f, 0.08f, COL_METAL_DARK, 1.0f);
    draw_box_lit( 0.0f, 0.91f, ROOM_MIN_Z + 0.05f, 3.12f, 0.06f, 0.24f, COL_WALL_TRIM, 1.0f);

    /* Apartment door on south wall */
    draw_box_lit(0.0f, 1.02f, ROOM_MAX_Z - 0.04f, 0.94f, 2.04f, 0.08f, COL_DOOR_WOOD, 1.0f);
    draw_box_lit(0.32f, 0.98f, ROOM_MAX_Z - 0.10f, 0.08f, 0.06f, 0.08f, COL_METAL_RUST, 1.0f);

    /* Muted woven rug under coffee table */
    draw_box_lit(-0.28f, 0.01f, 0.95f, 2.35f, 0.02f, 1.65f, COL_RUG_MUTED, 1.0f);

    /* Furniture: Bed (NW corner) */
    draw_box_lit(-2.60f, 0.22f, -2.32f, 1.80f, 0.44f, 1.22f, COL_DOOR_WOOD, 1.0f);
    draw_box_lit(-2.60f, 0.48f, -2.32f, 1.72f, 0.14f, 1.14f, COL_BED_SHEET, 1.0f);
    draw_box_lit(-2.85f, 0.56f, -2.32f, 1.18f, 0.08f, 1.16f, COL_BED_BLANKET, 1.0f);

    /* Nightstand + portable radio + failing warm lamp */
    draw_box_lit(-3.22f, 0.27f, -1.28f, 0.52f, 0.54f, 0.52f, COL_DOOR_WOOD, 1.0f);
    draw_box_lit(-3.16f, 0.61f, -1.26f, 0.26f, 0.14f, 0.12f, COL_METAL_DARK, 1.0f); /* Radio body */
    uint8_t lamp_r = (uint8_t)(240.0f * world->lamp_flicker);
    uint8_t lamp_g = (uint8_t)(188.0f * world->lamp_flicker);
    uint8_t lamp_b = (uint8_t)(122.0f * world->lamp_flicker);
    draw_box_lit(-3.32f, 0.72f, -1.42f, 0.16f, 0.20f, 0.16f, RGBA8888(lamp_r, lamp_g, lamp_b, 255), 1.0f);

    /* Desk under east window + Nancy's note paper */
    draw_box_lit(2.30f, 0.72f, -2.78f, 2.02f, 0.06f, 0.78f, COL_DOOR_WOOD, 1.0f);
    draw_box_lit(1.38f, 0.36f, -2.78f, 0.08f, 0.72f, 0.70f, COL_METAL_DARK, 1.0f);
    draw_box_lit(3.22f, 0.36f, -2.78f, 0.08f, 0.72f, 0.70f, COL_METAL_DARK, 1.0f);
    draw_box_lit(2.25f, 0.76f, -2.68f, 0.26f, 0.01f, 0.34f, COL_BED_SHEET, 1.0f); /* Nancy's note */

    /* Wardrobe (east wall) */
    draw_box_lit(3.20f, 0.96f, 1.32f, 0.68f, 1.92f, 1.80f, COL_DOOR_WOOD, 1.0f);

    /* Low coffee table */
    draw_box_lit(-0.28f, 0.40f, 0.95f, 1.56f, 0.05f, 0.76f, COL_FLOOR_DARK, 1.0f);
    draw_box_lit(-0.96f, 0.20f, 0.64f, 0.07f, 0.40f, 0.07f, COL_METAL_DARK, 1.0f);
    draw_box_lit( 0.40f, 0.20f, 0.64f, 0.07f, 0.40f, 0.07f, COL_METAL_DARK, 1.0f);
    draw_box_lit(-0.96f, 0.20f, 1.26f, 0.07f, 0.40f, 0.07f, COL_METAL_DARK, 1.0f);
    draw_box_lit( 0.40f, 0.20f, 1.26f, 0.07f, 0.40f, 0.07f, COL_METAL_DARK, 1.0f);

    /* Sofa (west wall) */
    draw_box_lit(-3.05f, 0.24f, 1.72f, 0.76f, 0.44f, 1.80f, COL_BED_BLANKET, 1.0f);
    draw_box_lit(-3.34f, 0.60f, 1.72f, 0.18f, 0.48f, 1.80f, COL_BED_BLANKET, 1.0f);

    /* Window daylight patch projected onto apartment floor (Make-It-Realistic #6) */
    sceGuDisable(GU_LIGHTING);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_FIX, 0, 0x00FFFFFF);
    sceGuDepthMask(GU_TRUE);
    draw_quad_unlit(-1.25f, 0.015f, -3.20f,
                     1.25f, 0.015f, -3.20f,
                     1.65f, 0.015f, -0.45f,
                    -0.85f, 0.015f, -0.45f,
                    0, 0, 1, 1,
                    RGBA8888(48, 52, 56, 80), RGBA8888(48, 52, 56, 80),
                    RGBA8888(18, 20, 22, 16), RGBA8888(18, 20, 22, 16));
    sceGuDepthMask(GU_FALSE);
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_LIGHTING);

    /* Furniture contact shade blobs */
    draw_contact_shadow(-2.60f, -2.32f, 0.012f, 1.15f, 0.85f);
    draw_contact_shadow(-0.28f,  0.95f, 0.014f, 1.05f, 0.60f);
    draw_contact_shadow( 2.30f, -2.78f, 0.012f, 1.25f, 0.55f);
}

static void draw_greyhaven_exterior(float elapsed_time) {
    /* Overcast sky backdrop gradient beyond the street */
    sceGuDisable(GU_LIGHTING);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_FOG);
    draw_quad_unlit(-70.0f, -8.0f, -56.0f,
                     70.0f, -8.0f, -56.0f,
                     70.0f, 36.0f, -56.0f,
                    -70.0f, 36.0f, -56.0f,
                    0, 0, 1, 1,
                    COL_FOG_COASTAL, COL_FOG_COASTAL,
                    COL_SKY_ZENITH,  COL_SKY_ZENITH);
    sceGuEnable(GU_FOG);
    sceGuEnable(GU_LIGHTING);

    /* Street level sits ~6m below Ethan's 3rd-floor apartment */
    const float sy = -5.8f;

    /* Wet coastal asphalt road */
    if (g_tex) bind_texture(g_tex->asphalt, 1);
    draw_quad_lit(-46.0f, sy, -38.0f,
                   46.0f, sy, -38.0f,
                   46.0f, sy, -6.0f,
                  -46.0f, sy, -6.0f,
                  0.0f, 0.0f, 16.0f, 6.0f,
                  0.0f, 1.0f, 0.0f,
                  COL_ASPHALT, COL_ASPHALT, COL_ASPHALT_WET, COL_ASPHALT_WET);

    /* Faded dashed road markings */
    sceGuDisable(GU_TEXTURE_2D);
    int i;
    for (i = -28; i <= 28; i += 7) {
        draw_box_lit((float)i, sy + 0.02f, -18.5f, 3.2f, 0.03f, 0.18f, COL_ROAD_MARKING, 1.0f);
    }

    /* Sidewalks */
    draw_box_lit(0.0f, sy + 0.06f, -26.5f, 92.0f, 0.12f, 4.0f, COL_SIDEWALK, 1.0f);
    draw_box_lit(0.0f, sy + 0.06f, -10.5f, 92.0f, 0.12f, 3.5f, COL_SIDEWALK, 1.0f);

    /* Varied Greyhaven building silhouettes across Harbor Avenue */
    const struct { float x, z, w, h, d; uint32_t col; } bldgs[] = {
        { -22.0f, -34.0f, 11.0f, 16.5f, 10.0f, COL_BLDG_BRICK },
        {  -9.5f, -33.0f, 10.0f, 21.0f,  9.5f, COL_BLDG_CONCRETE },
        {   3.0f, -35.0f, 12.5f, 14.2f, 11.0f, COL_BLDG_PLASTER },
        {  16.5f, -33.5f, 10.5f, 19.5f,  9.0f, COL_BLDG_BRICK },
        {  29.0f, -35.0f, 11.0f, 15.0f, 10.0f, COL_BLDG_CONCRETE }
    };
    if (g_tex) bind_texture(g_tex->brick, 1);
    for (i = 0; i < 5; ++i) {
        draw_box_lit(bldgs[i].x, sy + bldgs[i].h * 0.5f, bldgs[i].z,
                     bldgs[i].w, bldgs[i].h, bldgs[i].d, bldgs[i].col, 0.2f);
    }

    /* Dark/lit distant windows (Make-It-Realistic #9) */
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_LIGHTING);
    for (i = 0; i < 5; ++i) {
        int r, c;
        float front_z = bldgs[i].z + bldgs[i].d * 0.5f + 0.06f;
        for (r = 0; r < 3; ++r) {
            for (c = -1; c <= 1; ++c) {
                int lit = ((i * 7 + r * 3 + c + 4) % 5 == 0);
                uint32_t wc = lit ? COL_WINDOW_LIT : COL_WINDOW_DARK;
                draw_box_lit(bldgs[i].x + (float)c * 2.6f,
                             sy + 4.5f + (float)r * 3.8f,
                             front_z, 1.3f, 1.8f, 0.08f, wc, 1.0f);
            }
        }
    }

    /* Distant street lamps */
    for (i = -18; i <= 18; i += 12) {
        draw_box_lit((float)i, sy + 3.4f, -24.5f, 0.16f, 6.8f, 0.16f, COL_METAL_DARK, 1.0f);
        draw_box_lit((float)i, sy + 6.8f, -23.7f, 0.42f, 0.18f, 1.2f, COL_LAMP_WARM, 1.0f);
    }

    /* Subtle diagonal coastal rain streaks outside the window */
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    for (i = 0; i < 18; ++i) {
        float rx = -5.5f + (float)((i * 19) % 110) * 0.1f;
        float ry = 4.0f - fmodf(elapsed_time * 9.5f + (float)i * 1.7f, 6.5f);
        float rz = -6.0f - (float)(i % 4) * 1.5f;
        draw_quad_unlit(rx, ry, rz, rx + 0.03f, ry, rz,
                        rx - 0.05f, ry + 0.55f, rz, rx - 0.08f, ry + 0.55f, rz,
                        0, 0, 1, 1,
                        RGBA8888(180, 194, 206, 85), RGBA8888(180, 194, 206, 85),
                        RGBA8888(180, 194, 206, 0),  RGBA8888(180, 194, 206, 0));
    }
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_LIGHTING);
}

/* Articulated low-poly Ethan with distance-driven walk-with-weight gait */
static void draw_ethan(const Player *p) {
    float swing = sinf(p->walk_cycle) * p->blend_move * (0.48f + 0.28f * p->blend_run);
    float bob   = fabsf(cosf(p->walk_cycle)) * p->blend_move * 0.035f;
    float breath = sinf(p->idle_time * 1.8f) * 0.012f * (1.0f - p->blend_move);
    float lean  = p->blend_move * (0.05f + 0.08f * p->blend_run);

    /* Grounding contact shadow directly under Ethan's boots */
    draw_contact_shadow(p->pos.x, p->pos.z, p->pos.y + 0.018f, 0.36f, 0.30f);

    sceGuDisable(GU_TEXTURE_2D);
    sceGumPushMatrix();
    ScePspFVector3 pos = { p->pos.x, p->pos.y + bob, p->pos.z };
    sceGumTranslate(&pos);
    sceGumRotateY(p->yaw);

    /* Legs + darker boots */
    int side;
    for (side = -1; side <= 1; side += 2) {
        float lx = (float)side * 0.11f;
        float leg_rot = (side < 0) ? swing : -swing;
        sceGumPushMatrix();
        ScePspFVector3 hip = { lx, 0.88f, 0.0f };
        sceGumTranslate(&hip);
        sceGumRotateX(leg_rot);
        draw_box_lit(0.0f, -0.38f, 0.0f, 0.16f, 0.72f, 0.17f, COL_ETHAN_JEANS, 1.0f);
        draw_box_lit(0.0f, -0.80f, 0.04f, 0.17f, 0.14f, 0.26f, COL_ETHAN_BOOTS, 1.0f);
        sceGumPopMatrix();
    }

    /* Upper body (slight forward lean when moving, slow idle breath) */
    sceGumPushMatrix();
    ScePspFVector3 torso_p = { 0.0f, 0.92f + breath, 0.0f };
    sceGumTranslate(&torso_p);
    sceGumRotateX(lean);

    /* Jacket & visible shirt collar */
    draw_box_lit(0.0f, 0.26f, 0.0f, 0.42f, 0.52f, 0.24f, COL_ETHAN_JACKET, 1.0f);
    draw_box_lit(0.0f, 0.51f, -0.02f, 0.18f, 0.08f, 0.16f, COL_ETHAN_SHIRT, 1.0f);

    /* Head + distinctive dark hair */
    draw_box_lit(0.0f, 0.67f, 0.0f, 0.22f, 0.25f, 0.22f, COL_ETHAN_SKIN, 1.0f);
    draw_box_lit(0.0f, 0.78f, 0.01f, 0.24f, 0.10f, 0.24f, COL_ETHAN_HAIR, 1.0f);

    /* Arms (opposite swing to legs) */
    for (side = -1; side <= 1; side += 2) {
        float ax = (float)side * 0.27f;
        float arm_rot = (side < 0) ? -swing * 0.85f : swing * 0.85f;
        sceGumPushMatrix();
        ScePspFVector3 sh = { ax, 0.46f, 0.0f };
        sceGumTranslate(&sh);
        sceGumRotateX(arm_rot);
        draw_box_lit(0.0f, -0.24f, 0.0f, 0.12f, 0.48f, 0.13f, COL_ETHAN_JACKET, 1.0f);
        draw_box_lit(0.0f, -0.50f, 0.0f, 0.10f, 0.10f, 0.10f, COL_ETHAN_SKIN, 1.0f);
        sceGumPopMatrix();
    }

    sceGumPopMatrix();
    sceGumPopMatrix();
}

int render_init(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, gu_list);
    sceGuDrawBuffer(GU_PSM_8888, vram_fbp0, BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT, vram_fbp1, BUF_WIDTH);
    sceGuDepthBuffer(vram_zbp, BUF_WIDTH);
    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuFrontFace(GU_CCW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_CULL_FACE);
    sceGuEnable(GU_CLIP_PLANES);
    sceGuFinish();
    sceGuSync(0, 0);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    return 1;
}

void render_shutdown(void) {
    sceGuTerm();
}

void render_set_textures(ProceduralTextures *tex) {
    g_tex = tex;
}

void render_begin_frame(const World *world, const FollowCamera *cam) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(COL_FOG_COASTAL);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(CAM_FOV_DEG, 16.0f / 9.0f, CAM_NEAR, CAM_FAR);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    ScePspFVector3 eye = { cam->pos.x, cam->pos.y, cam->pos.z };
    ScePspFVector3 ctr = { cam->target.x, cam->target.y, cam->target.z };
    ScePspFVector3 up  = { 0.0f, 1.0f, 0.0f };
    sceGumLookAt(&eye, &ctr, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    /* Native PSP hardware fog matching overcast coastal horizon */
    sceGuEnable(GU_FOG);
    sceGuFog(FOG_NEAR_INDOOR, FOG_FAR_INDOOR, COL_FOG_COASTAL);

    /* One dominant directional light + weak cool ambient + failing lamp */
    sceGuEnable(GU_LIGHTING);
    sceGuEnable(GU_LIGHT0);
    sceGuEnable(GU_LIGHT1);
    sceGuAmbient(COL_AMBIENT_INDOOR);

    ScePspFVector3 sun_dir = { 0.38f, 0.52f, -0.76f };
    sceGuLight(0, GU_DIRECTIONAL, GU_DIFFUSE_AND_SPECULAR, &sun_dir);
    sceGuLightColor(0, GU_DIFFUSE, COL_SUN_DIFFUSE);
    sceGuLightColor(0, GU_SPECULAR, COL_SUN_SPECULAR);

    ScePspFVector3 lamp_pos = { -3.32f, 0.85f, -1.42f };
    float fl = world->lamp_flicker;
    uint32_t lc = RGBA8888((uint8_t)(240.0f * fl), (uint8_t)(188.0f * fl), (uint8_t)(122.0f * fl), 255);
    sceGuLight(1, GU_POINTLIGHT, GU_DIFFUSE, &lamp_pos);
    sceGuLightColor(1, GU_DIFFUSE, lc);
    sceGuLightAtt(1, 0.6f, 0.45f, 0.14f);
}

void render_scene(const World *world, const Player *player, float elapsed_time) {
    draw_greyhaven_exterior(elapsed_time);
    draw_apartment(world);
    draw_ethan(player);
}

void render_begin_2d(void) {
    sceGuDisable(GU_LIGHTING);
    sceGuDisable(GU_FOG);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumOrtho(0.0f, (float)SCR_WIDTH, (float)SCR_HEIGHT, 0.0f, -1.0f, 1.0f);
    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();
}

void render_rect_2d(float x, float y, float w, float h, uint32_t col) {
    Vertex2D *v = (Vertex2D *)sceGuGetMemory(6 * sizeof(Vertex2D));
    v[0] = (Vertex2D){col, x,     y,     0.0f};
    v[1] = (Vertex2D){col, x + w, y,     0.0f};
    v[2] = (Vertex2D){col, x + w, y + h, 0.0f};
    v[3] = (Vertex2D){col, x,     y,     0.0f};
    v[4] = (Vertex2D){col, x + w, y + h, 0.0f};
    v[5] = (Vertex2D){col, x,     y + h, 0.0f};
    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 6, 0, v);
}

/* Minimal crisp 3x5 bitmap font glyphs (A-Z, 0-9, punctuation) for GU overlay */
static uint16_t glyph_bits(char ch) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    switch (ch) {
        case 'A': return 0x5BEF; case 'B': return 0x7AEF; case 'C': return 0x724F;
        case 'D': return 0x3B6B; case 'E': return 0x72CF; case 'F': return 0x72C9;
        case 'G': return 0x72DF; case 'H': return 0x5BED; case 'I': return 0x7497;
        case 'J': return 0x124F; case 'K': return 0x5AED; case 'L': return 0x4927;
        case 'M': return 0x5F6D; case 'N': return 0x5FFD; case 'O': return 0x7B6F;
        case 'P': return 0x7BE9; case 'Q': return 0x7B6B; case 'R': return 0x7AED;
        case 'S': return 0x79CF; case 'T': return 0x7492; case 'U': return 0x5B6F;
        case 'V': return 0x5B6A; case 'W': return 0x5B7D; case 'X': return 0x5555;
        case 'Y': return 0x5552; case 'Z': return 0x7117;
        case '0': return 0x7B6F; case '1': return 0x2492; case '2': return 0x73E7;
        case '3': return 0x73CF; case '4': return 0x5BC9; case '5': return 0x79CF;
        case '6': return 0x79EF; case '7': return 0x7249; case '8': return 0x7BEF;
        case '9': return 0x7BCF;
        case '-': return 0x01C0; case ':': return 0x0410; case '.': return 0x0002;
        case '[': return 0x6246; case ']': return 0x6486; case '/': return 0x1248;
        default:  return 0x0000;
    }
}

void render_text_2d(float x, float y, const char *text, uint32_t col, float scale) {
    float cx = x;
    float cy = y;
    const float pw = scale;
    while (*text) {
        if (*text == '\n') {
            cx = x;
            cy += 7.0f * scale;
            ++text;
            continue;
        }
        uint16_t bits = glyph_bits(*text);
        int row, col_i;
        for (row = 0; row < 5; ++row) {
            for (col_i = 0; col_i < 3; ++col_i) {
                int bit = 14 - (row * 3 + col_i);
                if (bits & (1u << bit)) {
                    render_rect_2d(cx + (float)col_i * pw, cy + (float)row * pw, pw, pw, col);
                }
            }
        }
        cx += 4.5f * scale;
        ++text;
    }
}

void render_end_frame(void) {
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDisable(GU_BLEND);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

#else
/* Host stub declarations for syntax verification when compiling tests on Linux x86_64 */
int render_init(void) { return 1; }
void render_shutdown(void) {}
void render_set_textures(ProceduralTextures *tex) { (void)tex; }
void render_begin_frame(const World *world, const FollowCamera *cam) { (void)world; (void)cam; }
void render_scene(const World *world, const Player *player, float elapsed_time) { (void)world; (void)player; (void)elapsed_time; }
void render_begin_2d(void) {}
void render_rect_2d(float x, float y, float w, float h, uint32_t col) { (void)x; (void)y; (void)w; (void)h; (void)col; }
void render_text_2d(float x, float y, const char *text, uint32_t col, float scale) { (void)x; (void)y; (void)text; (void)col; (void)scale; }
void render_end_frame(void) {}
#endif
