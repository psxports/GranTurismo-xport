#include "batch.h"
#include "game_gpu_queue.h"

static const GT_GPU_TIMEOUT_PROFILE gtend_gpu_timeout_profile = {
    0x8004091C, gtend_gpu_intr_mask
};
static const GT_GPU_TIMEOUT_PROFILE gtmenu_gpu_timeout_profile = {
    0x8007BDF4, gtmenu_gpu_intr_mask
};
static const GT_GPU_TIMEOUT_PROFILE gtos_gpu_timeout_profile = {
    0x80074284, gtos_gpu_intr_mask
};
static const GT_GPU_TIMEOUT_PROFILE scus_gpu_timeout_profile = {
    0x80036A14, scus_gpu_intr_mask
};

sint32 sub_8001C7AC(void)
{
    FUNCTION_MARKER(0x8001C7AC, "GTEND.EXE");
    return gt_gpu_timeout_poll(&gtend_gpu_timeout_profile);
}

sint32 sub_8004D31C(void)
{
    FUNCTION_MARKER(0x8004D31C, "GTMENU.EXE");
    return gt_gpu_timeout_poll(&gtmenu_gpu_timeout_profile);
}

sint32 sub_80048B0C(void)
{
    FUNCTION_MARKER(0x80048B0C, "GTOS.EXE");
    return gt_gpu_timeout_poll(&gtos_gpu_timeout_profile);
}

sint32 sub_8001C9DC(void)
{
    FUNCTION_MARKER(0x8001C9DC, "SCUS_941.94");
    return gt_gpu_timeout_poll(&scus_gpu_timeout_profile);
}
