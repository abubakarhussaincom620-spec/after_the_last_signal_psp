#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include "config.h"

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float min_x, min_y, min_z;
    float max_x, max_y, max_z;
    uint8_t active;
} AABB;

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_DIALOGUE
} GameState;

typedef enum {
    INTERACT_NONE = 0,
    INTERACT_NANCY_NOTE,
    INTERACT_RADIO,
    INTERACT_WINDOW_LOOK,
    INTERACT_DOOR_LOCKED
} InteractType;

typedef struct {
    Vec3 pos;
    float radius;
    InteractType type;
    const char *prompt;
    const char *title;
    const char *message;
    uint8_t triggered;
} Interactable;

typedef struct {
    Vec3 pos;
    float yaw;          /* Radians, 0 faces -Z */
    float vx, vz;
    float health;       /* 0..100 */
    float stamina;      /* 0..100 */
    float walk_cycle;   /* Distance-driven gait phase (prevents foot sliding) */
    float blend_move;   /* 0=idle, 1=moving */
    float blend_run;    /* 0=walk, 1=run */
    float idle_time;
    uint8_t sprinting;
} Player;

typedef struct {
    Vec3 pos;
    Vec3 target;
    float yaw;
    float pitch;
    float dist;
    float sway_time;
} FollowCamera;

typedef struct {
    AABB colliders[MAX_COLLIDERS];
    int collider_count;
    Interactable interactables[MAX_INTERACTABLES];
    int interactable_count;
    float time_of_day;  /* 0..24 hours, default 16.5 (late afternoon coastal haze) */
    float rain_alpha;   /* 0..1 subtle drizzle effect */
    float lamp_flicker; /* Failing lamp intensity curve */
} World;

typedef struct {
    uint32_t magic;
    uint32_t version;
    float player_x;
    float player_y;
    float player_z;
    float player_yaw;
    float health;
    float stamina;
    uint32_t flags;     /* bit 0: read note, bit 1: checked radio, bit 2: looked outside */
    uint32_t chapter;
    uint32_t checksum;
} SaveData;

typedef struct {
    int left, right, up, down;
    int cross, circle, square, triangle;
    int l_trigger, r_trigger;
    int start, select;
    int cross_pressed, circle_pressed, start_pressed, select_pressed;
    int up_pressed, down_pressed;
    float stick_x;      /* -1.0 .. +1.0 */
    float stick_y;      /* -1.0 .. +1.0 */
} InputState;

#endif /* TYPES_H */
