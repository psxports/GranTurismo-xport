#include "batch.h"
#include "psx.h"
#include "psx_gpu.h"

static uint32 gt_gpu_alarm_begin(uint32 deadline, uint32 polls, uint32 owner,
    GT_LOCAL_STACK_FRAME (*reserve)(uint32 bytes, uint32 owner),
    void (*release)(GT_LOCAL_STACK_FRAME frame))
{
    GT_LOCAL_STACK_FRAME frame;
    GpuPsyqTimeout binding;
    uint32 sample = (uint32)VSync(-1);
    uint32 result;

    frame = reserve(4u, owner);
    w_u32(frame.address, sample);
    binding.vblank_counter = frame.address;
    binding.deadline = deadline;
    binding.polls = polls;
    if (gpu_psyq_timeout_begin(&binding) != 1) {
        release(frame);
        gt_draft_failure("GPU alarm timeout binding", owner);
    }
    result = r_u32(deadline);
    release(frame);
    return result;
}

uint32 gtend_gpu_alarm_begin(void)
{
    return gt_gpu_alarm_begin(0x80040A28u, 0x80040A2Cu, 0x8001C778u,
        gtend_local_stack_push, gtend_local_stack_pop);
}

uint32 gtmenu_gpu_alarm_begin(void)
{
    return gt_gpu_alarm_begin(0x8007BF00u, 0x8007BF04u, 0x8004D2E8u,
        gtmenu_local_stack_push, gtmenu_local_stack_pop);
}

uint32 gtos_gpu_alarm_begin(void)
{
    return gt_gpu_alarm_begin(0x80074390u, 0x80074394u, 0x80048AD8u,
        gtos_local_stack_push, gtos_local_stack_pop);
}

uint32 scus_gpu_alarm_begin(void)
{
    return gt_gpu_alarm_begin(0x80036B20u, 0x80036B24u, 0x8001C9A8u,
        scus_local_stack_push, scus_local_stack_pop);
}
