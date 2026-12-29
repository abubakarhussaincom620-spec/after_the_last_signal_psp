#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../src/config.h"
#include "../src/palette.h"
#include "../src/player.h"
#include "../src/save.h"
#include "../src/textures.h"
#include "../src/world.h"

int main(void) {
    World w;
    Player p;
    FollowCamera cam;
    InputState in = {0};
    ProceduralTextures tex;

    /* 1. World & collider invariants */
    world_init(&w);
    assert(w.collider_count >= 10);
    assert(w.interactable_count == 4);
    assert(!world_all_objectives_done(&w));

    /* 2. Wall collision containment */
    float x = 50.0f, z = -50.0f;
    world_resolve_circle_xz(&w, &x, &z, PLAYER_RADIUS);
    /* Pushing from far outside shouldn't produce NaN */
    assert(!isnan(x) && !isnan(z));

    /* Starting slightly inside the west wall must push Ethan back inside */
    x = -ROOM_HALF_W + 0.05f;
    z = 0.0f;
    world_resolve_circle_xz(&w, &x, &z, PLAYER_RADIUS);
    assert(x >= -ROOM_HALF_W + PLAYER_RADIUS - 1e-4f);

    /* 3. Lamp flicker curve stays bounded */
    world_update(&w, FIXED_DT, 6.0f);
    assert(w.lamp_flicker >= 0.0f && w.lamp_flicker <= 1.0f);
    world_update(&w, FIXED_DT, 1.0f);
    assert(fabsf(w.lamp_flicker - 1.0f) < 1e-5f);

    /* 4. Player movement, sprint stamina, distance-driven walk cycle */
    player_init(&p);
    camera_init(&cam, &p);
    float start_z = p.pos.z;
    in.stick_y = 1.0f;
    in.square = 1;
    for (int i = 0; i < 30; ++i) {
        player_update(&p, &cam, &in, &w, FIXED_DT);
    }
    assert(p.pos.z < start_z);
    assert(p.stamina < 100.0f);
    assert(p.walk_cycle > 0.0f);
    assert(p.blend_move > 0.5f);

    /* 5. Interactable detection */
    Vec3 near_note = { 2.25f, 0.0f, -2.25f };
    int idx = world_find_nearest_interactable(&w, &near_note, 1.55f);
    assert(idx == 0);
    w.interactables[0].triggered = 1;
    w.interactables[1].triggered = 1;
    assert(world_all_objectives_done(&w));

    /* 6. Procedural textures & radial contact shadow falloff */
    textures_generate(&tex);
    uint32_t center_px = tex.shadow[(TEX_SIZE / 2) * TEX_SIZE + (TEX_SIZE / 2)];
    uint32_t corner_px = tex.shadow[0];
    uint8_t center_a = (uint8_t)(center_px >> 24);
    uint8_t corner_a = (uint8_t)(corner_px >> 24);
    assert(center_a > 120);
    assert(corner_a == 0);

    /* 7. Save/load serialization & corruption rejection */
    SaveData sd;
    save_pack(&sd, &p, &w);
    assert(save_validate(&sd));
    assert(save_write_file(&p, &w));

    Player p2;
    World w2;
    world_init(&w2);
    player_init(&p2);
    assert(save_read_file(&p2, &w2));
    assert(fabsf(p2.pos.z - p.pos.z) < 1e-4f);
    assert(world_all_objectives_done(&w2));

    sd.health = 1.0f;
    assert(!save_validate(&sd)); /* Checksum must catch tampering */

    remove("SAVE.DAT");
    printf("HOST CHECK PASSED: world, collision, player, lamp, textures, save/checksum verified.\n");
    return 0;
}
