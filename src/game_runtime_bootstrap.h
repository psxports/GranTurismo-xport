#ifndef GT_GAME_RUNTIME_BOOTSTRAP_H
#define GT_GAME_RUNTIME_BOOTSTRAP_H

#include "xport.h"

typedef struct GT_RUNTIME_BOOTSTRAP_PROFILE {
    uint32 heap_floor;
    uint32 memory_end;
    uint32 reserved_bytes;
    uint32 clear_byte;
    uint32 enabled_word;
    uint32 (*initialize)(uint32 address, uint32 size);
} GT_RUNTIME_BOOTSTRAP_PROFILE;

extern const GT_RUNTIME_BOOTSTRAP_PROFILE gtmenu_runtime_bootstrap_profile;

uint32 gt_runtime_heap_initialize(uint32 address, uint32 size, uint32 state);
uint32 gt_runtime_heap_reset(const GT_RUNTIME_BOOTSTRAP_PROFILE *profile);
uint32 gt_runtime_bootstrap(const GT_RUNTIME_BOOTSTRAP_PROFILE *profile);

uint32 gt_runtime_environment_reset(uint32 clear_byte, uint32 enabled_word);

#endif
