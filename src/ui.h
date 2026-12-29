#ifndef UI_H
#define UI_H

#include "types.h"

void ui_draw_title(void);
void ui_draw_hud(const Player *player, const World *world, int near_interact,
                 const char *toast_text, float toast_timer);
void ui_draw_dialogue(const Interactable *item);
void ui_draw_pause(int cursor, const char *status_text);

#endif /* UI_H */
