#ifndef GT_GAME_SOUND_BANK_LOAD_H
#define GT_GAME_SOUND_BANK_LOAD_H
#include "game_local_stack.h"

typedef struct GT_SOUND_BANK_PROFILE
{
    GT_LOCAL_STACK_FRAME (*push)(uint32 bytes, uint32 owner);
    void (*pop)(GT_LOCAL_STACK_FRAME frame);
    uint32 (*path)(void);
    uint32 (*table)(uint32 path, uint32 sector_out, uint32 buffer, uint32 capacity);
    uint32 (*section)(uint32 path, uint32 directory, uint32 sector, uint32 index, uint32 destination, uint32 capacity);
    uint32 (*upload)(uint32 spu_address, uint32 source, uint32 bytes, uint32 empty_result);
    uint32 owner;
} GT_SOUND_BANK_PROFILE;

uint32 gt_sound_bank_load(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section, const GT_SOUND_BANK_PROFILE *profile);
#endif
