#include "batch.h"

static void gtend_movie_start(void)
{
    w_u32(0x8002565C, 1);
    if (xport_fmv_open_decoded("DATA/VIDEO_SOURCE/GT_09.STR", gtend_movie_decode) <= 0)
        gt_draft_failure("GTEND movie open", 9);
}

uint32 gtend_render_initialize(void)
{
    w_u8(0x800589FC, 0);
    xport_fmv_close();
    return 0;
}

uint32 gtend_render_enable(uint8 clip)
{
    uint32 result;
    if (clip != 9) gt_draft_failure("GTEND movie clip", clip);
    w_u8(0x800589FC, 1);
    w_u8(0x800589FD, 15);
    w_u8(0x80058980, 2);
    w_u8(0x800589F4, 0);
    w_u32(0x80042BE0, 0);
    w_u32(0x80042BE4, 1);
    result = VSync(-1);
    w_u32(0x800589F8, result);
    return result;
}

uint32 gtend_render_tick(void)
{
    XportFmvFrame frame;
    PSX_RECT rectangle;
    sint32 delay, status;
    uint32 slot, result;
    if (!r_s8(0x800589FC)) return 0;
    delay = r_s8(0x800589FD);
    if (delay > 0) {
        w_u8(0x800589FD, delay - 1);
        if (delay == 1) gtend_movie_start();
        return 0;
    }
    slot = r_u32(0x80042BE4);
    if (slot >= 2) gt_draft_failure("GTEND movie texture slot", slot);
    rectangle.x = r_s16(0x80025654 + slot * 4);
    rectangle.y = r_s16(0x80025656 + slot * 4);
    status = xport_fmv_next_vram(rectangle.x, rectangle.y, 256, 160, &frame);
    if (status == 1) {
        w_u32(0x80042BE4, slot + 1 == 2 ? 0 : slot + 1);
        gtend_frame_tick();
    } else if (status != 0 && status != 2)
        gt_draft_failure("GTEND movie frame", 9);
    result = VSync(-1);
    w_u32(0x800589F8, result);
    return result;
}

uint32 gtend_render_disable(void)
{
    w_u8(0x800589FC, 0);
    xport_fmv_close();
    return 0;
}

uint32 gtend_render_wait(void)
{
    xport_fmv_close();
    return 0;
}

uint32 gtend_reject_movie_cd_callback(uint32 callback)
{
    gt_draft_failure("GTEND retired movie CD callback", callback);
}
