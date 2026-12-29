#include "ui.h"
#include "config.h"
#include "palette.h"
#include "render.h"
#include "world.h"

void ui_draw_title(void) {
    /* Subtle dark lower-left gradient band over live 3D Greyhaven scene */
    render_rect_2d(0.0f, 0.0f, (float)SCR_WIDTH, (float)SCR_HEIGHT, RGBA8888(8, 12, 16, 108));
    render_rect_2d(24.0f, 164.0f, 340.0f, 2.0f, COL_UI_ACCENT);
    render_text_2d(24.0f, 118.0f, "AFTER THE LAST SIGNAL", COL_UI_TEXT, 3.0f);
    render_text_2d(24.0f, 146.0f, "GREYHAVEN - EPISODE 1 FOUNDATION", COL_UI_DIM, 1.5f);
    render_text_2d(24.0f, 184.0f, "[X] START", COL_UI_ACCENT, 2.0f);
    render_text_2d(24.0f, 212.0f, "[CIRCLE] LOAD SAVE", COL_UI_TEXT, 1.5f);
    render_text_2d(24.0f, 246.0f, "ANALOG MOVE  L/R CAMERA  SQUARE RUN  START PAUSE", COL_UI_DIM, 1.15f);
}

void ui_draw_hud(const Player *player, const World *world, int near_interact,
                 const char *toast_text, float toast_timer) {
    /* Minimal thin status bars (Make-It-Realistic #100: thin lines, no heavy boxes) */
    render_rect_2d(16.0f, 16.0f, 110.0f, 5.0f, COL_UI_BG);
    render_rect_2d(16.0f, 16.0f, 1.1f * player->health, 5.0f, COL_UI_HEALTH);

    render_rect_2d(16.0f, 25.0f, 92.0f, 4.0f, COL_UI_BG);
    render_rect_2d(16.0f, 25.0f, 0.92f * player->stamina, 4.0f, COL_UI_STAMINA);

    /* Current objective line top-right */
    if (world_all_objectives_done(world)) {
        render_text_2d(272.0f, 16.0f, "OBJECTIVE: CHECK DOOR", COL_UI_ACCENT, 1.25f);
    } else {
        render_text_2d(260.0f, 16.0f, "CHECK NOTE AND RADIO", COL_UI_TEXT, 1.25f);
    }

    /* Context-sensitive interaction prompt */
    if (near_interact >= 0 && near_interact < world->interactable_count) {
        const Interactable *it = &world->interactables[near_interact];
        render_rect_2d(120.0f, 224.0f, 240.0f, 26.0f, COL_UI_BG);
        render_rect_2d(120.0f, 224.0f, 2.0f, 26.0f, COL_UI_ACCENT);
        render_text_2d(132.0f, 232.0f, it->prompt, COL_UI_TEXT, 1.4f);
    }

    /* Transient toast notification (e.g. saved/loaded) */
    if (toast_timer > 0.0f && toast_text && toast_text[0]) {
        render_rect_2d(16.0f, 232.0f, 180.0f, 22.0f, COL_UI_BG);
        render_text_2d(24.0f, 239.0f, toast_text, COL_UI_ACCENT, 1.3f);
    }
}

void ui_draw_dialogue(const Interactable *item) {
    render_rect_2d(24.0f, 152.0f, 432.0f, 102.0f, RGBA8888(10, 14, 18, 224));
    render_rect_2d(24.0f, 152.0f, 432.0f, 2.0f, COL_UI_ACCENT);
    render_text_2d(38.0f, 164.0f, item->title, COL_UI_ACCENT, 1.6f);
    render_text_2d(38.0f, 186.0f, item->message, COL_UI_TEXT, 1.35f);
    render_text_2d(340.0f, 234.0f, "[X] CLOSE", COL_UI_DIM, 1.35f);
}

void ui_draw_pause(int cursor, const char *status_text) {
    const char *items[4] = {
        "RESUME",
        "SAVE GAME",
        "LOAD GAME",
        "RETURN TO TITLE"
    };
    int i;
    render_rect_2d(0.0f, 0.0f, (float)SCR_WIDTH, (float)SCR_HEIGHT, RGBA8888(8, 12, 16, 170));
    render_rect_2d(140.0f, 54.0f, 200.0f, 164.0f, COL_UI_BG);
    render_rect_2d(140.0f, 54.0f, 200.0f, 2.0f, COL_UI_ACCENT);
    render_text_2d(166.0f, 68.0f, "PAUSED", COL_UI_TEXT, 2.0f);

    for (i = 0; i < 4; ++i) {
        uint32_t col = (i == cursor) ? COL_UI_ACCENT : COL_UI_TEXT;
        float y = 104.0f + (float)i * 22.0f;
        if (i == cursor) {
            render_text_2d(156.0f, y, "-", COL_UI_ACCENT, 1.5f);
        }
        render_text_2d(172.0f, y, items[i], col, 1.5f);
    }

    if (status_text && status_text[0]) {
        render_text_2d(154.0f, 198.0f, status_text, COL_UI_DIM, 1.2f);
    }
}
