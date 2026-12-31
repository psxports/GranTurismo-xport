#include "batch.h"
#include "game_frame_wait.h"

void gtend_8001440c(void)
{
    FUNCTION_MARKER(0x8001440C, "GTEND.EXE");
    gt_frame_wait(0x80058C64);
}

void sub_8007A1FC(void)
{
    FUNCTION_MARKER(0x8007A1FC, "GTMAIN.EXE");
    gt_frame_wait(0x800BFF74);
}
