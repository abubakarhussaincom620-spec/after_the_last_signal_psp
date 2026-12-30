#include "config.h"
#include "types.h"
#include "textures.h"
#include "render.h"
#include "world.h"
#include "player.h"
#include "save.h"
#include "ui.h"

#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psprtc.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("AfterTheLastSignal", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static volatile int g_running = 1;
static ProceduralTextures __attribute__((aligned(16))) g_textures;

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    g_running = 0;
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("update_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) {
        sceKernelStartThread(thid, 0, 0);
    }
}

static void poll_input(InputState *in, SceCtrlData *prev) {
    SceCtrlData pad;
    sceCtrlReadBufferPositive(&pad, 1);

    unsigned int pressed = pad.Buttons & (~prev->Buttons);

    in->left      = (pad.Buttons & PSP_CTRL_LEFT) != 0;
    in->right     = (pad.Buttons & PSP_CTRL_RIGHT) != 0;
    in->up        = (pad.Buttons & PSP_CTRL_UP) != 0;
    in->down      = (pad.Buttons & PSP_CTRL_DOWN) != 0;
    in->cross     = (pad.Buttons & PSP_CTRL_CROSS) != 0;
    in->circle    = (pad.Buttons & PSP_CTRL_CIRCLE) != 0;
    in->square    = (pad.Buttons & PSP_CTRL_SQUARE) != 0;
    in->triangle  = (pad.Buttons & PSP_CTRL_TRIANGLE) != 0;
    in->l_trigger = (pad.Buttons & PSP_CTRL_LTRIGGER) != 0;
    in->r_trigger = (pad.Buttons & PSP_CTRL_RTRIGGER) != 0;
    in->start     = (pad.Buttons & PSP_CTRL_START) != 0;
    in->select    = (pad.Buttons & PSP_CTRL_SELECT) != 0;

    in->cross_pressed  = (pressed & PSP_CTRL_CROSS) != 0;
    in->circle_pressed = (pressed & PSP_CTRL_CIRCLE) != 0;
    in->start_pressed  = (pressed & PSP_CTRL_START) != 0;
    in->select_pressed = (pressed & PSP_CTRL_SELECT) != 0;
    in->up_pressed     = (pressed & PSP_CTRL_UP) != 0;
    in->down_pressed   = (pressed & PSP_CTRL_DOWN) != 0;

    /* Normalize analog nub with deadzone */
    float ax = ((float)pad.Lx - 128.0f) / 128.0f;
    float ay = (128.0f - (float)pad.Ly) / 128.0f; /* +1 push up */
    const float dead = 0.16f;
    if (fabsf(ax) < dead) ax = 0.0f;
    if (fabsf(ay) < dead) ay = 0.0f;
    in->stick_x = ax;
    in->stick_y = ay;

    *prev = pad;
}

int main(void) {
    setup_callbacks();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    textures_generate(&g_textures);
    render_init();
    render_set_textures(&g_textures);

    World world;
    Player player;
    FollowCamera cam;
    world_init(&world);
    player_init(&player);
    camera_init(&cam, &player);

    GameState state = STATE_TITLE;
    int pause_cursor = 0;
    int active_dialogue = -1;
    const char *toast_text = "";
    float toast_timer = 0.0f;
    const char *pause_status = "";

    SceCtrlData prev_pad;
    memset(&prev_pad, 0, sizeof(prev_pad));
    InputState in;
    memset(&in, 0, sizeof(in));

    u64 prev_tick = 0;
    u32 tick_res = sceRtcGetTickResolution();
    sceRtcGetCurrentTick(&prev_tick);
    float elapsed = 0.0f;

    while (g_running) {
        u64 now_tick = 0;
        sceRtcGetCurrentTick(&now_tick);
        float dt = (float)(now_tick - prev_tick) / (float)tick_res;
        prev_tick = now_tick;
        if (dt <= 0.0f || dt > MAX_DT) dt = FIXED_DT;
        elapsed += dt;

        if (toast_timer > 0.0f) {
            toast_timer -= dt;
            if (toast_timer < 0.0f) toast_timer = 0.0f;
        }

        poll_input(&in, &prev_pad);
        world_update(&world, dt, elapsed);

        int near_idx = world_find_nearest_interactable(&world, &player.pos, 1.55f);

        switch (state) {
            case STATE_TITLE: {
                /* Slow cinematic orbit inside Greyhaven apartment (Make-It-Realistic #89) */
                float t = elapsed * 0.16f;
                cam.pos.x = sinf(t) * 2.4f;
                cam.pos.y = 1.68f + sinf(t * 0.7f) * 0.08f;
                cam.pos.z = 1.85f + cosf(t) * 0.65f;
                cam.target.x = 0.0f;
                cam.target.y = 1.15f;
                cam.target.z = -3.6f;

                if (in.cross_pressed) {
                    world_init(&world);
                    player_init(&player);
                    camera_init(&cam, &player);
                    state = STATE_PLAYING;
                    toast_text = "EPISODE 1: BEFORE EVERYTHING";
                    toast_timer = 3.0f;
                } else if (in.circle_pressed) {
                    if (save_read_file(&player, &world)) {
                        camera_init(&cam, &player);
                        state = STATE_PLAYING;
                        toast_text = "SAVE LOADED";
                        toast_timer = 2.5f;
                    } else {
                        toast_text = "NO SAVE FOUND";
                        toast_timer = 2.0f;
                    }
                }
                break;
            }

            case STATE_PLAYING: {
                player_update(&player, &cam, &in, &world, dt);

                if (in.start_pressed) {
                    state = STATE_PAUSED;
                    pause_cursor = 0;
                    pause_status = "";
                } else if (in.cross_pressed && near_idx >= 0) {
                    world.interactables[near_idx].triggered = 1;
                    active_dialogue = near_idx;
                    state = STATE_DIALOGUE;
                }
                break;
            }

            case STATE_DIALOGUE: {
                if (in.cross_pressed || in.circle_pressed || in.start_pressed) {
                    state = STATE_PLAYING;
                    active_dialogue = -1;
                }
                break;
            }

            case STATE_PAUSED: {
                if (in.up_pressed) {
                    pause_cursor = (pause_cursor + 3) % 4;
                } else if (in.down_pressed) {
                    pause_cursor = (pause_cursor + 1) % 4;
                } else if (in.start_pressed || in.circle_pressed) {
                    state = STATE_PLAYING;
                } else if (in.cross_pressed) {
                    if (pause_cursor == 0) {
                        state = STATE_PLAYING;
                    } else if (pause_cursor == 1) {
                        pause_status = save_write_file(&player, &world) ? "SAVED TO MS0:/" : "SAVE FAILED";
                    } else if (pause_cursor == 2) {
                        if (save_read_file(&player, &world)) {
                            camera_init(&cam, &player);
                            pause_status = "SAVE LOADED";
                        } else {
                            pause_status = "NO SAVE FOUND";
                        }
                    } else if (pause_cursor == 3) {
                        state = STATE_TITLE;
                    }
                }
                break;
            }
        }

        render_begin_frame(&world, &cam);
        /* TEMP TEST: scene rendering disabled */

        render_begin_2d();
        if (state == STATE_TITLE) {
            ui_draw_title();
        } else if (state == STATE_PLAYING) {
            ui_draw_hud(&player, &world, near_idx, toast_text, toast_timer);
        } else if (state == STATE_DIALOGUE && active_dialogue >= 0) {
            ui_draw_dialogue(&world.interactables[active_dialogue]);
        } else if (state == STATE_PAUSED) {
            ui_draw_pause(pause_cursor, pause_status);
        }
        render_end_frame();
    }

    render_shutdown();
    sceKernelExitGame();
    return 0;
}
