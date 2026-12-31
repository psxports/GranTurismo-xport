#include "batch.h"

static uint32 gtmenu_frame_invoke(uint32 callback)
{
    switch (callback) {
    case 0x80030E28:
        return sub_80030E28();
    case 0x80030E58:
        return sub_80030E58();
    case 0x80030E74:
        return sub_80030E74();
    case 0x80035FB8:
        gtend_runtime_noop();
        return callback;
    default:
        gt_draft_failure("GTMENU frame callback", callback);
        return callback;
    }
}

uint32 sub_80036010(uint32 context)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 callback, result;
    sint32 required;
    FUNCTION_MARKER(0x80036010, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(16, 0x80036010);
    callback = r_u32(context);
    w_u32(0x800A8580, context);
    w_u32(0x800A857C, 0);
    w_u32(0x800A8578, callback ? callback : 0x80035FB8);
    w_u32(0x800A8584, 0);
    w_u32(frame.address + 8, 0x80035FC0);
    w_u32(frame.address + 12, 0);
    (void)sub_80040A24(frame.address);
    (void)VSync(0);
    (void)gtmenu_renderer_reset();
    for (;;) {
        callback = r_u32(context + 4);
        if (callback) {
            (void)gtmenu_frame_invoke(callback);
        }
        if (!r_u8(context + 38)) {
            (void)sub_80034C24(0);
        }
        callback = r_u32(context + 8);
        if (callback) {
            (void)gtmenu_frame_invoke(callback);
        }
        callback = r_u32(context + 12);
        if (callback) {
            result = gtmenu_frame_invoke(callback);
            if (result) {
                break;
            }
        }
        callback = r_u32(context + 16);
        if (callback) {
            (void)gtmenu_frame_invoke(callback);
        }
        if (!r_u8(context + 36)) {
            (void)DrawSync(0);
        }
        callback = r_u32(context + 20);
        if (callback) {
            (void)gtmenu_frame_invoke(callback);
        }
        required = r_s32(0x800A8554);
        while (r_s32(0x800A8584) < required) {
            (void)VSync(-1);
        }
        if (r_u8(context + 37)) {
            w_u32(0x800A8584, 0);
            while (!r_u32(0x800A8584)) {
                callback = r_u32(context + 24);
                if (callback) {
                    (void)gtmenu_frame_invoke(callback);
                }
                (void)VSync(-1);
            }
        }
        w_u32(0x800A8584, 0);
        if (r_u8(context + 36)) {
            gtmenu_gpu_graph_reset(1);
        }
        callback = r_u32(context + 28);
        if (callback) {
            (void)gtmenu_frame_invoke(callback);
        }
        sub_80032390(0);
        callback = r_u32(context + 32);
        if (callback) {
            (void)gtmenu_frame_invoke(callback);
        }
        if (!r_u8(context + 38)) {
            sub_80032350(1);
        }
    }
    (void)DrawSync(0);
    (void)sub_80041558(frame.address);
    gtmenu_local_stack_pop(frame);
    return result;
}
