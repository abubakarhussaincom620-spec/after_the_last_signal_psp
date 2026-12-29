#ifndef RENDER_H
#define RENDER_H

#include "types.h"
#include "textures.h"

int render_init(void);
void render_shutdown(void);
void render_set_textures(ProceduralTextures *tex);

void render_begin_frame(const World *world, const FollowCamera *cam);
void render_scene(const World *world, const Player *player, float elapsed_time);
void render_begin_2d(void);
void render_rect_2d(float x, float y, float w, float h, uint32_t col);
void render_text_2d(float x, float y, const char *text, uint32_t col, float scale);
void render_end_frame(void);

#endif /* RENDER_H */
