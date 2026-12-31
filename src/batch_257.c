#include "batch.h"
#include "game_runtime_bootstrap.h"

static const GT_RUNTIME_BOOTSTRAP_PROFILE gtend_runtime_bootstrap_profile = {
    0x8005D873, 0x80025608, 0x80025650, 0x80059840, 0x80040AE4,
    gtend_heap_initialize
};
const GT_RUNTIME_BOOTSTRAP_PROFILE gtmenu_runtime_bootstrap_profile = {
    0x800ACA0F, 0x800566AC, 0x8007B634, 0x800A8850, 0x8007B638,
    sub_8004518C
};
static const GT_RUNTIME_BOOTSTRAP_PROFILE gtos_runtime_bootstrap_profile = {
    0x801B56D3, 0x8004D924, 0x80073B5C, 0x801B16C0, 0x80073B60,
    sub_80040D10
};

uint32 sub_8001D260(void)
{
    FUNCTION_MARKER(0x8001D260, "GTEND.EXE");
    return gt_runtime_bootstrap(&gtend_runtime_bootstrap_profile);
}

uint32 sub_8004515C(void)
{
    FUNCTION_MARKER(0x8004515C, "GTMENU.EXE");
    return gt_runtime_bootstrap(&gtmenu_runtime_bootstrap_profile);
}

uint32 sub_80040CE0(void)
{
    FUNCTION_MARKER(0x80040CE0, "GTOS.EXE");
    return gt_runtime_bootstrap(&gtos_runtime_bootstrap_profile);
}

uint32 sub_8004518C(uint32 address, uint32 size)
{
    FUNCTION_MARKER(0x8004518C, "GTMENU.EXE");
    return gt_runtime_heap_initialize(address, size, 0x8007B628);
}
