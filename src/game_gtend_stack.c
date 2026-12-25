#include "game_local_stack.h"

static uint32 gtend_local_stack_cursor;

GT_LOCAL_STACK_FRAME gtend_local_stack_push(uint32 bytes, uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 launch = r_u32(0x80025608);
    uint32 alternate = r_u32(0x80040A3C);
    uint32 reserve = r_u32(0x80025650);
    uint32 baseline = alternate ? alternate : launch;
    uint32 low, top;
    if (launch < 0x8005D870 || launch > 0x80200000 ||
        reserve > launch - 0x8005D870 || bytes > 0x200000 - 7)
        gt_draft_failure("GTEND local stack reservation", owner);
    /* original1D310 ends the heap at this reserved-stack boundary */
    low = (launch - reserve) & ~15;
    if (low < 0x8005D870 || baseline < low || baseline > launch || (baseline & 7))
        gt_draft_failure("GTEND local stack memory layout", owner);
    top = gtend_local_stack_cursor ? gtend_local_stack_cursor : baseline;
    bytes = (bytes + 7) & ~7;
    if (top < low || top > baseline || bytes > top - low)
        gt_draft_failure("GTEND local stack capacity", owner);
    frame.previous = gtend_local_stack_cursor;
    frame.address = top - bytes;
    gtend_local_stack_cursor = frame.address;
    return frame;
}

void gtend_local_stack_pop(GT_LOCAL_STACK_FRAME frame)
{
    if (gtend_local_stack_cursor != frame.address)
        gt_draft_failure("GTEND local stack allocation order", frame.address);
    gtend_local_stack_cursor = frame.previous;
}
