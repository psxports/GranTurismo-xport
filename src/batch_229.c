#include "batch.h"
#include "game_frame_bind.h"

uint32 sub_800125D8(uint32 flags)
{
    FUNCTION_MARKER(0x800125D8, "GTEND.EXE");
    return gt_display_mode_init(flags, 0x80025FF8, 0x80058B60);
}
