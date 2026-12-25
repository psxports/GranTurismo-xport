#include "batch.h"

static void gtend_draw_sync_empty(void)
{
}

static sint32 gtend_timer_event_native(void)
{
    return gtend_scene_timer_event();
}

static uint32 gtend_scene_callback(uint32 callback)
{
    switch (callback) {
    case 0x8001090C:
        return gtend_ending_input();
    case 0x80010958:
        return gtend_ending_complete();
    case 0x800107BC:
        return gtend_ending_draw();
    default:
        gt_draft_failure("GTEND scene callback", callback);
    }
}

uint32 sub_80010D0C(uint32 callbacks)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 callback, result;
    sint32 event;
    FUNCTION_MARKER(0x80010D0C, "GTEND.EXE");

    frame = gtend_local_stack_push(16, 0x80010D0C);
    w_u32(0x80058A08, callbacks);
    w_u32(0x80058A04, 0);
    w_u32(0x80058A0C, 0);
    w_u32(frame.address + 8, 0x80010CB0);
    w_u32(frame.address + 12, 0);
    gtend_80015e7c(frame.address);
    VSync(0);
    gtend_display_enable();
    DrawSyncCallback(gtend_draw_sync_empty);
    SetRCnt(0xF2000002, 0x1838, 0x2000);
    ResetRCnt(0xF2000002);
    gtend_native_counter_stop(0xF2000002);
    w_u32(0x8002566C, 0);
    event = OpenEvent(0xF2000002, 2, 0x1000, gtend_timer_event_native);
    if (event != -1)
        EnableEvent(event);
    w_u32(0x80042C04, event);

    if (r_s32(0x1F801814) >= 0) {
        while (!(r_u32(0x1F801814) & 0x80000000))
            gtend_native_idle();
    }
    while (r_u32(0x1F801814) & 0x80000000)
        gtend_native_idle();

    w_u32(0x80058A0C, 0);
    for (;;) {
        gtend_frame_clear(0);
        callback = r_u32(callbacks + 8);
        if (callback)
            gtend_scene_callback(callback);
        callback = r_u32(callbacks + 12);
        if (callback) {
            result = gtend_scene_callback(callback);
            if (result)
                break;
        }
        callback = r_u32(callbacks + 16);
        if (callback)
            gtend_scene_callback(callback);
        gtend_frame_swap(0);
        w_u32(0x8002566C, 2);
        while (r_s32(0x80058A0C) < 2)
            gtend_native_idle();
        w_u32(0x80058A0C, 0);
    }

    DrawSync(0);
    gtend_callback_remove(frame.address);
    gtend_native_counter_stop(0xF2000002);
    event = r_s32(0x80042C04);
    DisableEvent(event);
    CloseEvent(event);
    DrawSyncCallback(NULL);
    gtend_local_stack_pop(frame);
    return result;
}
