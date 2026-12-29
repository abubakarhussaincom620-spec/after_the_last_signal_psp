#ifndef WORLD_H
#define WORLD_H

#include "types.h"

/* Apartment room footprint in metres (matches realistic human scale) */
#define ROOM_HALF_W         3.8f   /* 7.6m wide */
#define ROOM_MIN_Z         -3.4f   /* 6.8m deep (north window wall) */
#define ROOM_MAX_Z          3.4f   /* South entry door wall */
#define ROOM_HEIGHT         2.85f  /* Realistic apartment ceiling height */

void world_init(World *w);
void world_update(World *w, float dt, float elapsed_time);
void world_resolve_circle_xz(const World *w, float *x, float *z, float radius);
int world_find_nearest_interactable(const World *w, const Vec3 *pos, float max_dist);
int world_all_objectives_done(const World *w);

#endif /* WORLD_H */
