#ifndef CONFIG_H
#define CONFIG_H

#define GAME_TITLE          "AFTER THE LAST SIGNAL"
#define GAME_VERSION        "0.1.0-m1"
#define GAME_SUBTITLE       "GREYHAVEN — MILESTONE 1"

/* Native PSP display dimensions */
#define SCR_WIDTH           480
#define SCR_HEIGHT          272
#define BUF_WIDTH           512

/* VRAM offsets (in pixels for 32-bit GU_PSM_8888, 4 bytes/px) */
#define FB_FRAME_SIZE       (BUF_WIDTH * SCR_HEIGHT * 4)
#define ZB_FRAME_SIZE       (BUF_WIDTH * SCR_HEIGHT * 2)

/* Fixed-timestep simulation ceiling */
#define FIXED_DT            (1.0f / 60.0f)
#define MAX_DT              0.05f

/* PSP filesystem save path (PPSSPP maps ms0:/ to memstick/) */
#define SAVE_DIR            "ms0:/PSP/SAVEDATA/ATLS00001"
#define SAVE_PATH           "ms0:/PSP/SAVEDATA/ATLS00001/SAVE.DAT"
#define SAVE_MAGIC          0x534C5441u /* 'ATLS' */
#define SAVE_VERSION        1u

/* Player physical metrics (metres, inspired by real-world proportions) */
#define PLAYER_HEIGHT       1.75f
#define PLAYER_RADIUS       0.32f
#define PLAYER_WALK_SPEED   2.35f
#define PLAYER_RUN_SPEED    4.45f
#define PLAYER_TURN_SPEED   3.2f
#define EYE_HEIGHT          1.56f

/* Camera lens (PSP 16:9 widescreen, narrower natural lens) */
#define CAM_FOV_DEG         50.0f
#define CAM_NEAR            0.25f
#define CAM_FAR             140.0f
#define CAM_DIST_DEFAULT    3.3f
#define CAM_HEIGHT_DEFAULT  1.85f

/* Atmospheric fog (coastal Greyhaven overcast haze) */
#define FOG_NEAR_INDOOR     6.5f
#define FOG_FAR_INDOOR      26.0f
#define FOG_NEAR_OUTDOOR    11.0f
#define FOG_FAR_OUTDOOR     58.0f

/* World limits */
#define MAX_COLLIDERS       64
#define MAX_INTERACTABLES   16
#define MAX_LIGHTS          4

/* Memory pool / display list size (256 KB aligned) */
#define GU_LIST_SIZE        (256 * 1024)

#endif /* CONFIG_H */
