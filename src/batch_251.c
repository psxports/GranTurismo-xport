#include "batch.h"
#include "game_gpu_queue.h"

static void gtend_gpu_queue_pump(void)
{
    (void)sub_8001C28C();
}
static void gtmenu_gpu_queue_pump(void)
{
    (void)sub_8004CDFC();
}
static void gtos_gpu_queue_pump(void)
{
    (void)sub_800485EC();
}
static void scus_gpu_queue_pump(void)
{
    (void)sub_8001C4BC();
}

static const GT_GPU_QUEUE_PROFILE gtend_gpu_queue_profile = {
    0x8004091C, 0x800596B0, 0x8001C28C,
    gtend_gpu_alarm_begin, sub_8001C7AC, gtend_gpu_queue_pump,
    gtend_gpu_intr_mask, gtend_gpu_dma_callback, gtend_gpu_queue_callback
};
static const GT_GPU_QUEUE_PROFILE gtmenu_gpu_queue_profile = {
    0x8007BDF4, 0x800AC880, 0x8004CDFC,
    gtmenu_gpu_alarm_begin, sub_8004D31C, gtmenu_gpu_queue_pump,
    gtmenu_gpu_intr_mask, gtmenu_gpu_dma_callback, gtmenu_gpu_queue_callback
};
static const GT_GPU_QUEUE_PROFILE gtos_gpu_queue_profile = {
    0x80074284, 0x800783C0, 0x800485EC,
    gtos_gpu_alarm_begin, sub_80048B0C, gtos_gpu_queue_pump,
    gtos_gpu_intr_mask, gtos_gpu_dma_callback, gtos_gpu_queue_callback
};
static const GT_GPU_QUEUE_PROFILE scus_gpu_queue_profile = {
    0x80036A14, 0x800A8320, 0x8001C4BC,
    scus_gpu_alarm_begin, sub_8001C9DC, scus_gpu_queue_pump,
    scus_gpu_intr_mask, scus_gpu_dma_callback, scus_gpu_queue_callback
};

sint32 sub_8001BFDC(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument)
{
    FUNCTION_MARKER(0x8001BFDC, "GTEND.EXE");
    return gt_gpu_command_enqueue(callback_token, data, copy_bytes, argument, &gtend_gpu_queue_profile);
}

sint32 sub_8004CB4C(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument)
{
    FUNCTION_MARKER(0x8004CB4C, "GTMENU.EXE");
    return gt_gpu_command_enqueue(callback_token, data, copy_bytes, argument, &gtmenu_gpu_queue_profile);
}

sint32 sub_8004833C(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument)
{
    FUNCTION_MARKER(0x8004833C, "GTOS.EXE");
    return gt_gpu_command_enqueue(callback_token, data, copy_bytes, argument, &gtos_gpu_queue_profile);
}

sint32 sub_8001C20C(uint32 callback_token, uint32 data, sint32 copy_bytes, uint32 argument)
{
    FUNCTION_MARKER(0x8001C20C, "SCUS_941.94");
    return gt_gpu_command_enqueue(callback_token, data, copy_bytes, argument, &scus_gpu_queue_profile);
}
