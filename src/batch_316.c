#include "batch.h"

uint32 gt_frame_callbacks_run(uint32 head_slot, uint32 first_slot,
    uint32 second_slot, void (*dispatch)(uint32))
{
    uint32 node = r_u32(head_slot);
    uint32 first_ticks, second_ticks;
    while (node) {
        uint32 callback = r_u32(node + 8);
        uint32 next = r_u32(node + 4);
        if (callback) {
            dispatch(callback);
        }
        node = next;
    }
    first_ticks = r_u32(first_slot);
    second_ticks = r_u32(second_slot);
    first_ticks += 1;
    second_ticks += 1;
    w_u32(first_slot, first_ticks);
    w_u32(second_slot, second_ticks);
    return first_ticks;
}

static void gtos_list_dispatch(uint32 callback)
{
    if (callback == 0x80010154) {
        (void)sub_80010154();
    } else if (callback == 0x8002A47C) {
        sub_8002A47C();
    } else {
        gt_draft_failure("GTOS frame callback identity", callback);
    }
}

static void scus_list_dispatch(uint32 callback)
{
    if (callback == 0x80011550) {
        sub_80011550();
    } else {
        gt_draft_failure("SCUS frame callback identity", callback);
    }
}

uint32 sub_8003AB08(void)
{
    FUNCTION_MARKER(0x8003AB08, "GTOS.EXE");
    return gt_frame_callbacks_run(0x800736A0, 0x8007AA24, 0x8007AA28,
        gtos_list_dispatch);
}

uint32 sub_80013204(void)
{
    FUNCTION_MARKER(0x80013204, "SCUS_941.94");
    return gt_frame_callbacks_run(0x80036370, 0x800A41C4, 0x800A41C8,
        scus_list_dispatch);
}
