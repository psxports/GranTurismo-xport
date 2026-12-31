#ifndef GT_GAME_LOADER_EXEC_H
#define GT_GAME_LOADER_EXEC_H

#include "game_local_stack.h"

sint32 gt_loader_copy_exec(uint32 image, uint32 stack_base,
    GT_LOCAL_STACK_FRAME (*push_frame)(uint32, uint32),
    void (*pop_frame)(GT_LOCAL_STACK_FRAME), uint32 owner);

#endif
