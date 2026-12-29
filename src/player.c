#include "player.h"
#include "world.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float angle_diff(float target, float current) {
    float d = target - current;
    while (d > M_PI) d -= 2.0f * M_PI;
    while (d < -M_PI) d += 2.0f * M_PI;
    return d;
}

void player_init(Player *p) {
    memset(p, 0, sizeof(*p));
    p->pos.x = 0.0f;
    p->pos.y = 0.0f;
    p->pos.z = 0.1f;
    p->yaw = 0.0f;       /* Facing north toward Greyhaven window */
    p->health = 100.0f;
    p->stamina = 100.0f;
}

void camera_init(FollowCamera *cam, const Player *p) {
    memset(cam, 0, sizeof(*cam));
    cam->yaw = p->yaw;
    cam->pitch = 0.18f;
    cam->dist = CAM_DIST_DEFAULT;
    cam->target.x = p->pos.x;
    cam->target.y = p->pos.y + 1.25f;
    cam->target.z = p->pos.z;
    cam->pos.x = p->pos.x + sinf(cam->yaw) * cam->dist;
    cam->pos.y = p->pos.y + CAM_HEIGHT_DEFAULT;
    cam->pos.z = p->pos.z + cosf(cam->yaw) * cam->dist;
}

void player_update(Player *p, FollowCamera *cam, const InputState *in,
                   const World *world, float dt) {
    /* L/R shoulder buttons smoothly orbit camera around Ethan */
    float cam_turn = 0.0f;
    if (in->l_trigger) cam_turn += 1.0f;
    if (in->r_trigger) cam_turn -= 1.0f;
    cam->yaw += cam_turn * 1.9f * dt;

    /* Analog nub movement relative to camera yaw */
    float mx = in->stick_x;
    float my = in->stick_y; /* +1 forward (stick up), -1 back */
    float mag = sqrtf(mx * mx + my * my);
    if (mag > 1.0f) {
        mx /= mag;
        my /= mag;
        mag = 1.0f;
    }

    int want_sprint = (in->square && mag > 0.25f && p->stamina > 6.0f);
    p->sprinting = (uint8_t)want_sprint;

    if (want_sprint) {
        p->stamina = clampf(p->stamina - 22.0f * dt, 0.0f, 100.0f);
    } else {
        float regen = (mag > 0.1f) ? 8.0f : 16.0f;
        p->stamina = clampf(p->stamina + regen * dt, 0.0f, 100.0f);
    }

    float max_speed = want_sprint ? PLAYER_RUN_SPEED : PLAYER_WALK_SPEED;
    float forward_x = -sinf(cam->yaw);
    float forward_z = -cosf(cam->yaw);
    float right_x = cosf(cam->yaw);
    float right_z = -sinf(cam->yaw);

    float move_x = forward_x * my + right_x * mx;
    float move_z = forward_z * my + right_z * mx;

    /* Smooth acceleration / deceleration so Ethan has weight */
    float target_vx = move_x * max_speed;
    float target_vz = move_z * max_speed;
    float accel = (mag > 0.05f) ? 10.0f : 12.0f;
    float alpha = clampf(accel * dt, 0.0f, 1.0f);
    p->vx += (target_vx - p->vx) * alpha;
    p->vz += (target_vz - p->vz) * alpha;

    float prev_x = p->pos.x;
    float prev_z = p->pos.z;
    p->pos.x += p->vx * dt;
    p->pos.z += p->vz * dt;

    world_resolve_circle_xz(world, &p->pos.x, &p->pos.z, PLAYER_RADIUS);

    float dx = p->pos.x - prev_x;
    float dz = p->pos.z - prev_z;
    float actual_step = sqrtf(dx * dx + dz * dz);
    float actual_speed = (dt > 1e-5f) ? (actual_step / dt) : 0.0f;

    /* Distance-driven gait cycle (Make-It-Realistic #62: zero foot sliding) */
    float step_len = want_sprint ? 1.1f : 0.72f;
    p->walk_cycle += (actual_step / step_len) * (float)M_PI;

    float target_move = clampf(actual_speed / PLAYER_WALK_SPEED, 0.0f, 1.0f);
    float target_run = want_sprint ? 1.0f : 0.0f;
    float blend_rate = clampf(dt / 0.22f, 0.0f, 1.0f);
    p->blend_move += (target_move - p->blend_move) * blend_rate;
    p->blend_run += (target_run - p->blend_run) * blend_rate;

    if (actual_speed > 0.15f) {
        float target_yaw = atan2f(-p->vx, -p->vz);
        p->yaw += angle_diff(target_yaw, p->yaw) * clampf(10.0f * dt, 0.0f, 1.0f);
        p->idle_time = 0.0f;
    } else {
        p->idle_time += dt;
    }

    /* Spring-follow camera with subtle handheld micro-sway (#85) */
    cam->sway_time += dt * (1.0f + 0.8f * p->blend_move);
    float sway_x = sinf(cam->sway_time * 1.7f) * (0.012f + 0.018f * p->blend_move);
    float sway_y = sinf(cam->sway_time * 2.9f) * (0.008f + 0.014f * p->blend_move);

    float desired_tx = p->pos.x;
    float desired_ty = p->pos.y + 1.24f + sway_y;
    float desired_tz = p->pos.z;

    float desired_px = p->pos.x + sinf(cam->yaw) * cam->dist + sway_x;
    float desired_py = p->pos.y + CAM_HEIGHT_DEFAULT + sway_y;
    float desired_pz = p->pos.z + cosf(cam->yaw) * cam->dist;

    /* Clamp camera slightly inside apartment walls so it never clips outside */
    desired_px = clampf(desired_px, -ROOM_HALF_W + 0.35f, ROOM_HALF_W - 0.35f);
    desired_pz = clampf(desired_pz, ROOM_MIN_Z + 0.45f, ROOM_MAX_Z - 0.35f);

    float cam_follow = clampf(8.5f * dt, 0.0f, 1.0f);
    cam->target.x += (desired_tx - cam->target.x) * cam_follow;
    cam->target.y += (desired_ty - cam->target.y) * cam_follow;
    cam->target.z += (desired_tz - cam->target.z) * cam_follow;

    cam->pos.x += (desired_px - cam->pos.x) * cam_follow;
    cam->pos.y += (desired_py - cam->pos.y) * cam_follow;
    cam->pos.z += (desired_pz - cam->pos.z) * cam_follow;
}
