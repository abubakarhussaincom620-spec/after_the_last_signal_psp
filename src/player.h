#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"

void player_init(Player *p);
void camera_init(FollowCamera *cam, const Player *p);
void player_update(Player *p, FollowCamera *cam, const InputState *in,
                   const World *world, float dt);

#endif /* PLAYER_H */
