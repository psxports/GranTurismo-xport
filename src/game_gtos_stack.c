#include "game_local_stack.h"

static uint32 gtos_local_stack_cursor;

void gtos_local_stack_reset(void)
{
    gtos_local_stack_cursor = 0;
}

GT_LOCAL_STACK_FRAME gtos_local_stack_push(uint32 bytes, uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 launch, alternate, baseline, reserve, low, top, heap, heap_bytes;
    launch = r_u32(0x8004D924);
    alternate = r_u32(0x80073AB4);
    reserve = r_u32(0x80073B5C);
    baseline = alternate ? alternate : launch;
    heap = r_u32(0x80073ABC);
    heap_bytes = r_u32(0x80073AB8);
    if (launch < 0x801B56D0 || launch > 0x80200000 || reserve > launch - 0x801B56D0 || bytes > 0x200000 - 7)
        gt_draft_failure("GTOS local stack reservation", owner);
    low = (launch - reserve) & ~15;
    if (low < 0x801B56D0 || baseline < low || baseline > launch || (baseline & 7) || heap < 0x801B56D0 || heap > low || heap_bytes > low - heap)
        gt_draft_failure("GTOS local stack memory layout", owner);
    top = gtos_local_stack_cursor ? gtos_local_stack_cursor : baseline;
    bytes = (bytes + 7) & ~7;
    if (top < low || top > baseline || bytes > top - low)
        gt_draft_failure("GTOS local stack capacity", owner);
    frame.previous = gtos_local_stack_cursor;
    frame.address = top - bytes;
    if (frame.address < heap + heap_bytes)
        gt_draft_failure("GTOS local stack heap overlap", owner);
    gtos_local_stack_cursor = frame.address;
    return frame;
}

void gtos_local_stack_pop(GT_LOCAL_STACK_FRAME frame)
{
    if (gtos_local_stack_cursor != frame.address)
        gt_draft_failure("GTOS local stack allocation order", frame.address);
    gtos_local_stack_cursor = frame.previous;
}
