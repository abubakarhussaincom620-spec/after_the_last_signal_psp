#include "save.h"
#include <stddef.h>
#include <string.h>

#ifdef PSP
#include <pspiofilemgr.h>
#else
#include <stdio.h>
#endif

uint32_t save_compute_checksum(const SaveData *data) {
    const uint8_t *bytes = (const uint8_t *)data;
    size_t len = offsetof(SaveData, checksum);
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < len; ++i) {
        h ^= (uint32_t)bytes[i];
        h *= 16777619u;
    }
    return h;
}

void save_pack(SaveData *out, const Player *player, const World *world) {
    uint32_t flags = 0;
    int i;
    memset(out, 0, sizeof(*out));
    out->magic = SAVE_MAGIC;
    out->version = SAVE_VERSION;
    out->player_x = player->pos.x;
    out->player_y = player->pos.y;
    out->player_z = player->pos.z;
    out->player_yaw = player->yaw;
    out->health = player->health;
    out->stamina = player->stamina;
    out->chapter = 1;

    for (i = 0; i < world->interactable_count && i < 31; ++i) {
        if (world->interactables[i].triggered) {
            flags |= (1u << i);
        }
    }
    out->flags = flags;
    out->checksum = save_compute_checksum(out);
}

int save_validate(const SaveData *data) {
    if (!data) return 0;
    if (data->magic != SAVE_MAGIC) return 0;
    if (data->version != SAVE_VERSION) return 0;
    if (data->checksum != save_compute_checksum(data)) return 0;
    return 1;
}

void save_apply(const SaveData *in, Player *player, World *world) {
    int i;
    player->pos.x = in->player_x;
    player->pos.y = in->player_y;
    player->pos.z = in->player_z;
    player->yaw = in->player_yaw;
    player->health = in->health;
    player->stamina = in->stamina;
    player->vx = 0.0f;
    player->vz = 0.0f;

    for (i = 0; i < world->interactable_count && i < 31; ++i) {
        world->interactables[i].triggered = (uint8_t)((in->flags >> i) & 1u);
    }
}

int save_write_file(const Player *player, const World *world) {
    SaveData data;
    save_pack(&data, player, world);

#ifdef PSP
    sceIoMkdir("ms0:/PSP", 0777);
    sceIoMkdir("ms0:/PSP/SAVEDATA", 0777);
    sceIoMkdir(SAVE_DIR, 0777);
    SceUID fd = sceIoOpen(SAVE_PATH, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd < 0) return 0;
    int written = sceIoWrite(fd, &data, sizeof(data));
    sceIoClose(fd);
    return (written == (int)sizeof(data));
#else
    FILE *f = fopen("SAVE.DAT", "wb");
    if (!f) return 0;
    size_t written = fwrite(&data, 1, sizeof(data), f);
    fclose(f);
    return (written == sizeof(data));
#endif
}

int save_read_file(Player *player, World *world) {
    SaveData data;

#ifdef PSP
    SceUID fd = sceIoOpen(SAVE_PATH, PSP_O_RDONLY, 0777);
    if (fd < 0) return 0;
    int n = sceIoRead(fd, &data, sizeof(data));
    sceIoClose(fd);
    if (n != (int)sizeof(data)) return 0;
#else
    FILE *f = fopen("SAVE.DAT", "rb");
    if (!f) return 0;
    size_t n = fread(&data, 1, sizeof(data), f);
    fclose(f);
    if (n != sizeof(data)) return 0;
#endif

    if (!save_validate(&data)) return 0;
    save_apply(&data, player, world);
    return 1;
}
