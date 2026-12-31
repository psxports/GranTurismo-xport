#include "batch.h"
#include "game_gpu_queue.h"

static const GT_GPU_RESET_PROFILE gtend_gpu_reset_profile = {
    0x8004091C, 0x80045344, 0x800596B0, 0x8001C4EC,
    gtend_gpu_intr_mask
};
static const GT_GPU_RESET_PROFILE gtmenu_gpu_reset_profile = {
    0x8007BDF4, 0x8009B6CC, 0x800AC880, 0x8004D05C,
    gtmenu_gpu_intr_mask
};
static const GT_GPU_RESET_PROFILE gtos_gpu_reset_profile = {
    0x80074284, 0x80076D58, 0x800783C0, 0x8004884C,
    gtos_gpu_intr_mask
};
static const GT_GPU_RESET_PROFILE scus_gpu_reset_profile = {
    0x80036A14, 0x80038078, 0x800A8320, 0x8001C71C,
    scus_gpu_intr_mask
};

sint32 sub_8001C4EC(uint32 mode)
{
    FUNCTION_MARKER(0x8001C4EC, "GTEND.EXE");
    return gt_gpu_device_reset(mode, &gtend_gpu_reset_profile);
}

sint32 sub_8004D05C(uint32 mode)
{
    FUNCTION_MARKER(0x8004D05C, "GTMENU.EXE");
    return gt_gpu_device_reset(mode, &gtmenu_gpu_reset_profile);
}

sint32 sub_8004884C(uint32 mode)
{
    FUNCTION_MARKER(0x8004884C, "GTOS.EXE");
    return gt_gpu_device_reset(mode, &gtos_gpu_reset_profile);
}

sint32 sub_8001C71C(uint32 mode)
{
    FUNCTION_MARKER(0x8001C71C, "SCUS_941.94");
    return gt_gpu_device_reset(mode, &scus_gpu_reset_profile);
}
