#include "batch.h"
#include "game_runtime_bootstrap.h"

uint32 sub_8004520C(void)
{
    FUNCTION_MARKER(0x8004520C, "GTMENU.EXE");
    return gt_runtime_heap_reset(&gtmenu_runtime_bootstrap_profile);
}

uint32 sub_80045D28(void)
{
    FUNCTION_MARKER(0x80045D28, "GTMENU.EXE");
    return gt_runtime_environment_reset(0x800A8850, 0x8007B638);
}
