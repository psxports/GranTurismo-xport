#include "batch.h"
#include "game_local_stack.h"
#include "game_native_assets.h"
#include <stdlib.h>
#include <string.h>

static uint32 gtos_movie_bits(const uint8 *data, uint32 bytes, uint32 position)
{
    uint32 word = position / 16, shift = position & 15, value = 0, index;
    for (index = 0; index < 3; ++index)
    {
        uint32 offset = (word + index) * 2;
        uint32 part = offset + 1 < bytes ? data[offset] | ((uint32)data[offset + 1] << 8) : 0;
        if (index == 0)
        {
            value = part << (16 + shift);
        }
        else if (index == 1)
        {
            value |= part << shift;
        }
        else if (shift)
        {
            value |= part >> (16 - shift);
        }
    }
    return value;
}

/* native spans for the reviewed GTOS 8002AF9C container transform */
static sint32 gt_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity, uint32 table)
{
    const uint16 *header = (const uint16 *)source;
    const uint8 *tail;
    uint8 *dc, *packed;
    uint16 *cursor = (uint16 *)(output + 1), *end;
    uint32 blocks, compressed, block, position = 0, tail_bytes;
    sint32 result = -1;
    if (bytes < 14 || !header[2] || !header[3] || header[0] >= capacity)
    {
        return -1;
    }
    blocks = 6 * ((header[2] + 15) / 16) * ((header[3] + 15) / 16);
    compressed = header[4];
    if (blocks > 6 * 40 * 16 || compressed > bytes - 14)
    {
        return -1;
    }
    dc = (uint8 *)malloc(blocks * 2);
    packed = (uint8 *)calloc(1, compressed + 8);
    if (!dc || !packed)
    {
        free(dc);
        free(packed);
        return -1;
    }
    /* the original LWL/LWR loads include aligned lookahead */
    memcpy(packed, (const uint8 *)source + 10, compressed);
    gtmain_lz_decode(dc, blocks * 2, packed, compressed + 8, blocks * 2);
    free(packed);
    tail = (const uint8 *)source + 10 + compressed;
    tail_bytes = bytes - 10 - compressed;
    output[0] = source[0];
    end = (uint16 *)(output + header[0] + 1);
    for (block = 0; block < blocks; ++block)
    {
        if (cursor >= end)
        {
            goto done;
        }
        *cursor++ = ((uint16)dc[block] << 8) | dc[block + blocks];
        for (;;)
        {
            uint32 bits = gtos_movie_bits(tail, tail_bytes, position), value, count, zeros, shift;
            if (cursor >= end || position >= tail_bytes * 8)
            {
                goto done;
            }
            if (bits & 0x80000000)
            {
                if ((bits >> 29) < 6)
                {
                    *cursor++ = 0xFE00;
                    position += 2;
                    break;
                }
                value = (bits >> 29) == 6 ? 1 : 1023;
                count = 3;
            }
            else
            {
                for (zeros = 0; zeros < 32 && !(bits & (0x80000000 >> zeros)); ++zeros)
                {
                }
                if (zeros >= 32)
                {
                    goto done;
                }
                if (!(bits >> 23))
                {
                    position += 9;
                    bits = gtos_movie_bits(tail, tail_bytes, position);
                    shift = 23 - (zeros - 9);
                }
                else if (zeros == 5)
                {
                    position += 6;
                    bits = gtos_movie_bits(tail, tail_bytes, position);
                    value = bits >> 16;
                    count = 16;
                    goto emit;
                }
                else
                {
                    shift = 23 - zeros;
                }
                value = r_u32(table + zeros * 256 + ((bits >> (shift & 31)) & 252));
                count = value >> 26;
                if (!count)
                {
                    goto done;
                }
            }
        emit:
            if (position + count > tail_bytes * 8)
            {
                goto done;
            }
            *cursor++ = (uint16)value;
            position += count;
        }
    }
    while (cursor < end)
    {
        *cursor++ = 0xFE00;
    }
    result = 0;
done:
    free(dc);
    return result;
}

sint32 gtos_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity)
{
    return gt_movie_decode(source, bytes, output, capacity, 0x800526CC);
}

sint32 gtend_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity)
{
    return gt_movie_decode(source, bytes, output, capacity, 0x8003F944);
}

typedef struct
{
    uint32 value;
    uint32 cursor;
    sint32 remaining;
} GTOS_IMAGE_BITS;

static void gtos_image_consume(GTOS_IMAGE_BITS *bits, uint32 count)
{
    uint32 part;
    bits->remaining = (sint32)((uint32)bits->remaining - count);
    bits->value <<= count & 31;
    if (bits->remaining <= 0)
    {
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
    gtmain_lz_decode((uint8 *)psx_addr(dc, dc_size ? dc_size : 1), dc_size, (const uint8 *)psx_addr(frame + 10, compressed_size ? compressed_size : 1), compressed_size, dc_size);
    bits.cursor = frame + 10 + compressed_size;
    high = r_u16(bits.cursor);
    low = r_u16(bits.cursor + 2);
    bits.value = (high << 16) | low;
    bits.cursor += 4;
    bits.remaining = 16;
    low_plane = dc + blocks;
    out = output + 4;
    for (block = 0; block < blocks; ++block)
    {
        low = r_u8(low_plane++);
        high = r_u8(dc++);
        w_u16(out, low | (high << 8));
        out += 2;
        for (;;)
        {
            xport_gte_write_data(30, bits.value);
            if (bits.value & 0x80000000)
            {
                if ((bits.value >> 29) < 6)
                {
                    w_u16(out, 0xFE00);
                    out += 2;
                    gtos_image_consume(&bits, 2);
                    break;
                }
                value = (bits.value >> 29) == 6 ? 1 : 1023;
                count = 3;
            }
            else
            {
                zeros = xport_gte_read_data(31);
                if (!(bits.value >> 23))
                {
                    gtos_image_consume(&bits, 9);
                    shift = 23 - (zeros - 9);
                }
                else if (zeros == 5)
                {
                    gtos_image_consume(&bits, 6);
                    value = bits.value >> 16;
                    count = 16;
                    goto emit;
                }
                else
                    shift = 23 - zeros;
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
    while (out < end)
    {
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
    result = xport_fmv_play_decoded("DATA/VIDEO_SOURCE/GT_10.STR", 0, 0, &playback, gtos_movie_decode);
    gt_native_disc_mount();
    sub_80010928();
    if (result != 1 && result != 2)
        gt_draft_failure("GTOS intro playback", 0x800109A0);
}
