#ifndef SAVE_H
#define SAVE_H

#include "types.h"

uint32_t save_compute_checksum(const SaveData *data);
void save_pack(SaveData *out, const Player *player, const World *world);
int save_validate(const SaveData *data);
void save_apply(const SaveData *in, Player *player, World *world);

/* PSP Memory Stick filesystem I/O */
int save_write_file(const Player *player, const World *world);
int save_read_file(Player *player, World *world);

#endif /* SAVE_H */
