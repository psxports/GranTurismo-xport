#include "batch.h"
#include "game_gpu_queue.h"

static void gtend_gpu_sync_pump(void)
{
    (void)sub_8001C28C();
}
static void gtmenu_gpu_sync_pump(void)
{
    (void)sub_8004CDFC();
}
static void gtos_gpu_sync_pump(void)
{
    (void)sub_800485EC();
}
static void scus_gpu_sync_pump(void)
{
    (void)sub_8001C4BC();
}

static const GT_GPU_SYNC_PROFILE gtend_gpu_sync_profile = {
    0x8004091C, gtend_gpu_alarm_begin, sub_8001C7AC, gtend_gpu_sync_pump
};
static const GT_GPU_SYNC_PROFILE gtmenu_gpu_sync_profile = {
    0x8007BDF4, gtmenu_gpu_alarm_begin, sub_8004D31C, gtmenu_gpu_sync_pump
};
static const GT_GPU_SYNC_PROFILE gtos_gpu_sync_profile = {
    0x80074284, gtos_gpu_alarm_begin, sub_80048B0C, gtos_gpu_sync_pump
};
static const GT_GPU_SYNC_PROFILE scus_gpu_sync_profile = {
    0x80036A14, scus_gpu_alarm_begin, sub_8001C9DC, scus_gpu_sync_pump
};

sint32 sub_8001C63C(sint32 mode)
{
    FUNCTION_MARKER(0x8001C63C, "GTEND.EXE");
    return gt_gpu_queue_sync(mode, &gtend_gpu_sync_profile);
}

sint32 sub_8004D1AC(sint32 mode)
{
    FUNCTION_MARKER(0x8004D1AC, "GTMENU.EXE");
    return gt_gpu_queue_sync(mode, &gtmenu_gpu_sync_profile);
}

sint32 sub_8004899C(sint32 mode)
{
    FUNCTION_MARKER(0x8004899C, "GTOS.EXE");
    return gt_gpu_queue_sync(mode, &gtos_gpu_sync_profile);
}

sint32 sub_8001C86C(sint32 mode)
{
    FUNCTION_MARKER(0x8001C86C, "SCUS_941.94");
    return gt_gpu_queue_sync(mode, &scus_gpu_sync_profile);
}
