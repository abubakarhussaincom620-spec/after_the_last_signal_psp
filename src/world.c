#include "world.h"
#include <math.h>
#include <string.h>

static void add_collider(World *w, float min_x, float min_y, float min_z,
                         float max_x, float max_y, float max_z) {
    if (w->collider_count >= MAX_COLLIDERS) return;
    AABB *b = &w->colliders[w->collider_count++];
    b->min_x = min_x;
    b->min_y = min_y;
    b->min_z = min_z;
    b->max_x = max_x;
    b->max_y = max_y;
    b->max_z = max_z;
    b->active = 1;
}

static void add_interactable(World *w, float x, float y, float z, float radius,
                             InteractType type, const char *prompt,
                             const char *title, const char *message) {
    if (w->interactable_count >= MAX_INTERACTABLES) return;
    Interactable *it = &w->interactables[w->interactable_count++];
    it->pos.x = x;
    it->pos.y = y;
    it->pos.z = z;
    it->radius = radius;
    it->type = type;
    it->prompt = prompt;
    it->title = title;
    it->message = message;
    it->triggered = 0;
}

void world_init(World *w) {
    memset(w, 0, sizeof(*w));
    w->time_of_day = 16.5f;   /* Late afternoon coastal overcast */
    w->rain_alpha = 0.25f;
    w->lamp_flicker = 1.0f;

    /* Outer apartment walls */
    add_collider(w, -ROOM_HALF_W - 0.3f, 0.0f, ROOM_MIN_Z - 0.3f,  ROOM_HALF_W + 0.3f, ROOM_HEIGHT, ROOM_MIN_Z);      /* North (window wall) */
    add_collider(w, -ROOM_HALF_W - 0.3f, 0.0f, ROOM_MAX_Z,         ROOM_HALF_W + 0.3f, ROOM_HEIGHT, ROOM_MAX_Z + 0.3f); /* South (door wall) */
    add_collider(w, -ROOM_HALF_W - 0.3f, 0.0f, ROOM_MIN_Z,        -ROOM_HALF_W,        ROOM_HEIGHT, ROOM_MAX_Z);        /* West */
    add_collider(w,  ROOM_HALF_W,        0.0f, ROOM_MIN_Z,         ROOM_HALF_W + 0.3f, ROOM_HEIGHT, ROOM_MAX_Z);        /* East */

    /* Furniture footprints (logical apartment plan) */
    add_collider(w, -3.55f, 0.0f, -2.95f, -1.65f, 0.65f, -1.70f); /* Bed (northwest) */
    add_collider(w, -3.50f, 0.0f, -1.55f, -2.95f, 0.58f, -1.00f); /* Nightstand + lamp */
    add_collider(w,  1.25f, 0.0f, -3.20f,  3.35f, 0.78f, -2.35f); /* Desk under east side of window */
    add_collider(w,  2.85f, 0.0f,  0.40f,  3.55f, 1.95f,  2.25f); /* Storage wardrobe */
    add_collider(w, -1.10f, 0.0f,  0.55f,  0.55f, 0.45f,  1.35f); /* Low coffee table */
    add_collider(w, -3.45f, 0.0f,  0.80f, -2.65f, 0.85f,  2.65f); /* Sofa against west wall */

    /* Story-critical interactables for Episode 1 / Milestone 1 */
    add_interactable(
        w, 2.25f, 0.80f, -2.25f, 1.35f,
        INTERACT_NANCY_NOTE,
        "[X] Read note on desk",
        "NOTE FROM NANCY",
        "Ethan - sirens started near the harbor.\n"
        "Stay off Harbor Rd. Meet me on Floor 4\n"
        "if the stairwell power stays up. - N."
    );
    add_interactable(
        w, -3.00f, 0.60f, -1.25f, 1.30f,
        INTERACT_RADIO,
        "[X] Check portable radio",
        "EMERGENCY BROADCAST",
        "...Greyhaven Harbor District under alert.\n"
        "Residents remain indoors. Do not open...\n"
        "[static cuts the transmission]"
    );
    add_interactable(
        w, 0.0f, 1.15f, -2.85f, 1.55f,
        INTERACT_WINDOW_LOOK,
        "[X] Look out over Greyhaven",
        "GREYHAVEN — 16:30",
        "Coastal haze blankets Harbor Avenue.\n"
        "Distant street lamps flicker in the rain.\n"
        "No rescue convoy in sight."
    );
    add_interactable(
        w, 0.0f, 1.00f, 2.95f, 1.35f,
        INTERACT_DOOR_LOCKED,
        "[X] Check apartment door",
        "APARTMENT 3B — DEADBOLT",
        "The corridor outside is quiet for now.\n"
        "Check Nancy's note and the radio before\n"
        "leaving the apartment."
    );
}

/*
 * Failing lamp intensity curve inspired by Make-It-Realistic #8:
 * Mostly steady, then a short burst of brief drops every ~7 seconds.
 */
void world_update(World *w, float dt, float elapsed_time) {
    (void)dt;
    float cycle = fmodf(elapsed_time, 7.2f);
    if (cycle > 5.8f && cycle < 6.45f) {
        float t = (cycle - 5.8f) / 0.65f;
        float s = sinf(t * 24.0f);
        w->lamp_flicker = (s > 0.25f) ? 1.0f : (0.28f + 0.16f * (s + 1.0f));
    } else {
        w->lamp_flicker = 1.0f;
    }
}

/* Push XZ circle out of all active AABB colliders (two iterations for corners) */
void world_resolve_circle_xz(const World *w, float *x, float *z, float radius) {
    int iter, i;
    for (iter = 0; iter < 2; ++iter) {
        for (i = 0; i < w->collider_count; ++i) {
            const AABB *b = &w->colliders[i];
            if (!b->active) continue;

            float cx = *x;
            float cz = *z;
            if (cx < b->min_x) cx = b->min_x;
            else if (cx > b->max_x) cx = b->max_x;
            if (cz < b->min_z) cz = b->min_z;
            else if (cz > b->max_z) cz = b->max_z;

            float dx = *x - cx;
            float dz = *z - cz;
            float dist2 = dx * dx + dz * dz;

            if (dist2 < radius * radius) {
                if (dist2 > 1e-6f) {
                    float dist = sqrtf(dist2);
                    float push = radius - dist;
                    *x += (dx / dist) * push;
                    *z += (dz / dist) * push;
                } else {
                    /* Center inside box: push out along shallowest axis */
                    float dl = fabsf(*x - b->min_x);
                    float dr = fabsf(b->max_x - *x);
                    float dn = fabsf(*z - b->min_z);
                    float ds = fabsf(b->max_z - *z);
                    float m = dl;
                    if (dr < m) m = dr;
                    if (dn < m) m = dn;
                    if (ds < m) m = ds;
                    if (m == dl) *x = b->min_x - radius;
                    else if (m == dr) *x = b->max_x + radius;
                    else if (m == dn) *z = b->min_z - radius;
                    else *z = b->max_z + radius;
                }
            }
        }
    }
}

int world_find_nearest_interactable(const World *w, const Vec3 *pos, float max_dist) {
    int best = -1;
    float best_d2 = max_dist * max_dist;
    int i;
    for (i = 0; i < w->interactable_count; ++i) {
        const Interactable *it = &w->interactables[i];
        float dx = pos->x - it->pos.x;
        float dz = pos->z - it->pos.z;
        float d2 = dx * dx + dz * dz;
        float r = (it->radius < max_dist) ? it->radius : max_dist;
        if (d2 <= r * r && d2 < best_d2) {
            best_d2 = d2;
            best = i;
        }
    }
    return best;
}

int world_all_objectives_done(const World *w) {
    if (w->interactable_count < 2) return 0;
    return (w->interactables[0].triggered && w->interactables[1].triggered) ? 1 : 0;
}
