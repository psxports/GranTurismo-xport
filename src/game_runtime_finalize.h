#ifndef GT_GAME_RUNTIME_FINALIZE_H
#define GT_GAME_RUNTIME_FINALIZE_H

#include "xport.h"

uint32 gt_runtime_exit(sint32 status, uint32 (*finalizers)(void));
uint32 gt_runtime_finalizers(uint32 first, void (*invoke)(uint32 callback));

typedef struct GT_RUNTIME_DESTRUCTOR_PROFILE {
    uint32 table;
    uint32 (*invoke)(uint32 callback);
} GT_RUNTIME_DESTRUCTOR_PROFILE;

uint32 gt_runtime_destructors(const GT_RUNTIME_DESTRUCTOR_PROFILE *profile);

uint32 gt_runtime_finalize(uint32 guard, uint32 (*destroy)(void));

#endif
