#ifndef GT_GAME_FRAME_RUN_H
#define GT_GAME_FRAME_RUN_H

#include "game_local_stack.h"

typedef struct {
    uint32 descriptor_slot;
    uint32 frame_slot;
    uint32 callback_slot;
    uint32 tick_slot;
    uint32 minimum_slot;
    uint32 fallback;
    uint32 vblank;
    uint32 owner;
    GT_LOCAL_STACK_FRAME (*push)(uint32 bytes, uint32 owner);
    void (*pop)(GT_LOCAL_STACK_FRAME frame);
    void (*insert)(uint32 node);
    void (*remove)(uint32 node);
    void (*begin)(void);
    void (*prepare)(void);
    void (*swap)(void);
    void (*submit)(void);
    void (*dispatch)(uint32 callback);
    sint32 (*status)(uint32 callback);
} GT_FRAME_RUN_PROFILE;

sint32 gt_frame_run_with(uint32 descriptor, const GT_FRAME_RUN_PROFILE *profile);

#endif
