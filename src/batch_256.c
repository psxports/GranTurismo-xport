#include "batch.h"
#include "game_runtime_finalize.h"

uint32 sub_8001D224(void)
{
    FUNCTION_MARKER(0x8001D224, "GTEND.EXE");
    return gt_runtime_finalize(0x8004544C, sub_8001D188);
}

uint32 sub_80044AC0(void)
{
    FUNCTION_MARKER(0x80044AC0, "GTMENU.EXE");
    return gt_runtime_finalize(0x8009B640, sub_80044A24);
}

uint32 sub_80040CA4(void)
{
    FUNCTION_MARKER(0x80040CA4, "GTOS.EXE");
    return gt_runtime_finalize(0x80076CCC, sub_80040C08);
}
