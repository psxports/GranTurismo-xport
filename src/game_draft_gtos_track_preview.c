#include "game_temp.h"
#include "batch.h"
#include "psx_mdec.h"
#include "game_native_assets.h"
#include <stdio.h>

static const char *const preview_paths[] = {"DATA/VIDEO_SOURCE/GT_00.STR", "DATA/VIDEO_SOURCE/GT_01.STR", "DATA/VIDEO_SOURCE/GT_02.STR", "DATA/VIDEO_SOURCE/GT_03.STR", "DATA/VIDEO_SOURCE/GT_04.STR", "DATA/VIDEO_SOURCE/GT_05.STR", "DATA/VIDEO_SOURCE/GT_06.STR", "DATA/VIDEO_SOURCE/GT_07.STR", "DATA/VIDEO_SOURCE/GT_08.STR"};

static void preview_restart(void)
{
    uint32 index, entry, base = r_u32(0x8004F6B0);
    uint32 selected = r_u32(0x8007A16C), table = r_u32(0x801B1700);
    for (index = 0; index < 9; ++index)
    {
        entry = table + index * 8;
        if (r_u32(entry) + base == selected && selected + r_u32(entry + 4) - 1 == r_u32(0x8007A170))
            break;
    }
    if (index == 9)
        gt_draft_failure("GTOS track movie source", selected);
    w_u32(0x800762D8, 0);
    w_u32(0x800762DC, 1);
    w_u32(0x80079260, 1);
    xport_fmv_close();
    if (xport_fmv_open_decoded(preview_paths[index], gtos_movie_decode) <= 0)
        gt_draft_failure("GTOS track movie open", index);
}

void gtos_arcade_track_preview_initialize(void)
{
    w_u8(0x80079250, 0);
    xport_fmv_close();
}

void gtos_arcade_track_preview_request(uint32 track)
{
    uint32 entry, start;
    track &= 255;
    if (track >= 9)
        gt_draft_failure("GTOS track movie index", track);
    entry = r_u32(0x801B1700) + track * 8;
    start = r_u32(entry) + r_u32(0x8004F6B0);
    w_u8(0x80079250, 1);
    w_u8(0x80079258, 15);
    w_u8(0x80079251, 0);
    w_u8(0x80079264, 2);
    w_u32(0x8007A16C, start);
    w_u32(0x8007A170, start + r_u32(entry + 4) - 1);
}

void gtos_arcade_track_preview_tick(void)
{
    uint8 *rgb;
    uint32 *pixels;
    XportFmvFrame frame;
    PSX_RECT rect;
    uint32 slot, index, color, next_color;
    sint32 status, delay;
    if (!r_s8(0x80079250))
        return;
    delay = r_s8(0x80079258);
    if (delay > 0)
    {
        w_u8(0x80079258, delay - 1);
        if (delay == 1)
            preview_restart();
        return;
    }
    rgb = gt_temp_acquire(160 * 80 * 5);
    pixels = (uint32 *)(rgb + 160 * 80 * 3);
    status = xport_fmv_next(rgb, 160 * 80 * 3, &frame);
    if (!status)
    {
        gt_temp_release(rgb);
        return;
    }
    if (status == 2)
    {
        gt_temp_release(rgb);
        preview_restart();
        return;
    }
    if (status != 1 || frame.width != 160 || frame.height != 80)
        gt_draft_failure("GTOS track movie frame", 0x80018BCC);
    slot = r_u32(0x800762DC);
    if (slot >= 2)
        gt_draft_failure("GTOS track movie texture slot", slot);
    for (index = 0; index < 160 * 80; index += 2)
    {
        color = rgb[index * 3] | ((uint32)rgb[index * 3 + 1] << 8) | ((uint32)rgb[index * 3 + 2] << 16);
        next_color = rgb[index * 3 + 3] | ((uint32)rgb[index * 3 + 4] << 8) | ((uint32)rgb[index * 3 + 5] << 16);
        pixels[index / 2] = mdec_rgb_fifteen(color, 0) | (mdec_rgb_fifteen(next_color, 0) << 16);
    }
    rect.x = r_s16(0x8004E328 + slot * 4);
    rect.y = r_s16(0x8004E32A + slot * 4);
    rect.w = 160;
    rect.h = 80;
    if (LoadImagePSX(&rect, pixels) < 0)
        gt_draft_failure("GTOS track movie texture upload", 0x8002AAF8);
    DrawSync(0);
    gt_temp_release(rgb);
    sub_80018A20();
    w_u32(0x800762DC, slot + 1 == 2 ? 0 : slot + 1);
}

sint32 sub_80018ADC(void)
{
    sint32 frame_ready, enabled;
    FUNCTION_MARKER(0x80018ADC, "GTOS.EXE");
    frame_ready = r_s8(0x80079251);
    enabled = r_s8(0x80079250);
    if (!frame_ready || !enabled)
        return -1;
    return sub_80018AFC();
}

void gtos_arcade_track_preview_stop(void)
{
    w_u8(0x80079250, 0);
    xport_fmv_close();
    gt_native_disc_mount();
    printf("movie stop\n");
}
