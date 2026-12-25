#include "game_local_stack.h"

static uint32 scus_local_stack_cursor;

GT_LOCAL_STACK_FRAME scus_local_stack_push(uint32 bytes, uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 launch = r_u32(0x8001E9BC);
    uint32 alternate = r_u32(0x8003642C);
    uint32 reserve = r_u32(0x8003643C);
    uint32 baseline = alternate ? alternate : launch;
    uint32 low, top;
    if (launch < 0x800A84A0 || launch > 0x80200000 ||
        reserve > launch - 0x800A84A0 || bytes > 0x200000 - 7)
        gt_draft_failure("SCUS local stack reservation", owner);
    /* original1687C ends the heap at this reserved-stack boundary */
    low = (launch - reserve) & ~15;
    if (low < 0x800A84A0 || baseline < low || baseline > launch || (baseline & 7))
        gt_draft_failure("SCUS local stack memory layout", owner);
    top = scus_local_stack_cursor ? scus_local_stack_cursor : baseline;
    bytes = (bytes + 7) & ~7;
    if (top < low || top > baseline || bytes > top - low)
        gt_draft_failure("SCUS local stack capacity", owner);
    frame.previous = scus_local_stack_cursor;
    frame.address = top - bytes;
    scus_local_stack_cursor = frame.address;
    return frame;
}

void scus_local_stack_pop(GT_LOCAL_STACK_FRAME frame)
{
    if (scus_local_stack_cursor != frame.address)
        gt_draft_failure("SCUS local stack allocation order", frame.address);
    scus_local_stack_cursor = frame.previous;
}
