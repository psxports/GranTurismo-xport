#include "batch.h"
#include "game_local_stack.h"

typedef struct {
    uint32 value;
    uint32 cursor;
    sint32 remaining;
} GTOS_IMAGE_BITS;

static void gtos_image_consume(GTOS_IMAGE_BITS *bits, uint32 count)
{
    uint32 part;
    bits->remaining = (sint32)((uint32)bits->remaining - count);
    bits->value <<= count & 31;
    if (bits->remaining <= 0) {
        bits->remaining = (sint32)((uint32)bits->remaining + 16);
        part = r_u16(bits->cursor);
        bits->cursor += 2;
        bits->value |= part << ((16 - (uint32)bits->remaining) & 31);
    }
}

uint32 sub_8002AF9C(uint32 frame, uint32 output)
{
    GT_LOCAL_STACK_FRAME workspace;
    GTOS_IMAGE_BITS bits;
    uint32 width, height, blocks, dc_size, compressed_size, dc, low_plane;
    uint32 block, high, low, out, end, value, count, zeros, shift;
    FUNCTION_MARKER(0x8002AF9C, "GTOS.EXE");
    w_u16(output, r_u16(frame));
    w_u16(output + 2, r_u16(frame + 2));
    width = r_u16(frame + 4);
    height = r_u16(frame + 6);
    blocks = 6 * ((width + 15) >> 4) * ((height + 15) >> 4);
    compressed_size = r_u16(frame + 8);
    dc_size = blocks * 2;
    workspace = gtos_local_stack_push(0x28 + ((dc_size + 14) & ~7), 0x8002AF9C);
    dc = workspace.address + 0x10;
    gtmain_lz_decode((uint8 *)psx_addr(dc, dc_size ? dc_size : 1), dc_size,
        (const uint8 *)psx_addr(frame + 10, compressed_size ? compressed_size : 1),
        compressed_size, dc_size);
    bits.cursor = frame + 10 + compressed_size;
    high = r_u16(bits.cursor);
    low = r_u16(bits.cursor + 2);
    bits.value = (high << 16) | low;
    bits.cursor += 4;
    bits.remaining = 16;
    low_plane = dc + blocks;
    out = output + 4;
    for (block = 0; block < blocks; ++block) {
        low = r_u8(low_plane++);
        high = r_u8(dc++);
        w_u16(out, low | (high << 8));
        out += 2;
        for (;;) {
            xport_gte_write_data(30, bits.value);
            if (bits.value & 0x80000000) {
                if ((bits.value >> 29) < 6) {
                    w_u16(out, 0xFE00);
                    out += 2;
                    gtos_image_consume(&bits, 2);
                    break;
                }
                value = (bits.value >> 29) == 6 ? 1 : 1023;
                count = 3;
            } else {
                zeros = xport_gte_read_data(31);
                if (!(bits.value >> 23)) {
                    gtos_image_consume(&bits, 9);
                    shift = 23 - (zeros - 9);
                } else if (zeros == 5) {
                    gtos_image_consume(&bits, 6);
                    value = bits.value >> 16;
                    count = 16;
                    goto emit;
                } else shift = 23 - zeros;
                value = r_u32(0x800526CC + zeros * 256 + ((bits.value >> (shift & 31)) & 252));
                count = value >> 26;
            }
emit:
            w_u16(out, value);
            out += 2;
            gtos_image_consume(&bits, count);
        }
    }
    end = output + 4 * r_u16(output) + 4;
    while (out < end) {
        w_u16(out, 0xFE00);
        out += 2;
    }
    gtos_local_stack_pop(workspace);
    return 0;
}

void sub_800109A0(void)
{
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    sint32 result;
    presentation.width = 320;
    presentation.height = 240;
    presentation.video_y = 24;
    presentation.interlace = 1;
    presentation.controllers = 1;
    presentation.skip_buttons = PADstart | PADRdown;
    playback.presentation = &presentation;
    playback.preserve_volume = 1;
    playback.preserve_vsync = 1;
    gtos_input_reset();
    sub_80010928();
    result = xport_fmv_play_configured("DATA/VIDEO_SOURCE/GT_10.STR", 0, 0, &playback);
    sub_80010928();
    if (result != 1 && result != 2)
        gt_draft_failure("GTOS intro playback", 0x800109A0);
}
