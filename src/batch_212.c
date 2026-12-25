#include "batch.h"

uint32 sub_80035FE4(uint32 previous_count, uint32 callback_token)
{
    uint32 next_count = previous_count + 1;

    FUNCTION_MARKER(0x80035FE4, "GTMENU.EXE");
    w_u32(0x800A857C, next_count);
    if (callback_token != 0x80035FB8) {
        gt_draft_failure("GTMENU frame callback target", callback_token);
    }
    gtend_runtime_noop();
    return next_count;
}
