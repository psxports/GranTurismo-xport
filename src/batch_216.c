#include "batch.h"

uint32 sub_80035FC0(void)
{
    uint32 frame_count, callback_token, callback_count;
    FUNCTION_MARKER(0x80035FC0, "GTMENU.EXE");
    frame_count = r_u32(0x800A8584);
    callback_token = r_u32(0x800A8578);
    w_u32(0x800A8584, frame_count + 1);
    callback_count = r_u32(0x800A857C);
    return sub_80035FE4(callback_count, callback_token);
}
