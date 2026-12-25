#include "batch.h"
#include "game_local_stack.h"
#include <stdio.h>

void gt_settings_payload_copy96(uint32 destination, uint32 source)
{
    uint32 offset, word, lane, base, count, shift, words[4], index;
    uint32 unaligned = (source | destination) & 3;
    for (offset = 0; offset < 96; offset += 16) {
        if (unaligned) {
            for (index = 0; index < 4; ++index) {
                word = source + offset + index * 4;
                base = (word + 3) & ~3u;
                count = ((word + 3) & 3) + 1;
                shift = (4 - count) * 8;
                words[index] = 0;
                for (lane = 0; lane < count; ++lane)
                    words[index] |= (uint32)r_u8(base + lane) << (shift + lane * 8);
                base = word & ~3u;
                count = word & 3;
                for (lane = count; lane < 4; ++lane) {
                    shift = (lane - count) * 8;
                    words[index] = (words[index] & ~(255u << shift)) |
                        ((uint32)r_u8(base + lane) << shift);
                }
            }
            for (index = 0; index < 4; ++index) {
                word = destination + offset + index * 4;
                base = (word + 3) & ~3u;
                count = ((word + 3) & 3) + 1;
                shift = (4 - count) * 8;
                for (lane = 0; lane < count; ++lane)
                    w_u8(base + lane, words[index] >> (shift + lane * 8));
                base = word & ~3u;
                count = word & 3;
                for (lane = count; lane < 4; ++lane)
                    w_u8(base + lane, words[index] >> ((lane - count) * 8));
            }
        } else {
            words[0] = r_u32(source + offset);
            words[1] = r_u32(source + offset + 4);
            words[2] = r_u32(source + offset + 8);
            words[3] = r_u32(source + offset + 12);
            w_u32(destination + offset, words[0]);
            w_u32(destination + offset + 4, words[1]);
            w_u32(destination + offset + 8, words[2]);
            w_u32(destination + offset + 12, words[3]);
        }
    }
}

uint32 sub_8001EF30(uint32 ordering, sint32 x, sint32 y, sint32 width, sint32 height,
    sint32 intensity, uint8 r0, uint8 g0, uint8 b0, uint8 r1, uint8 g1, uint8 b1)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 red0, green0, blue0, red1, green1, blue1, right, bottom, first, second, result;
    FUNCTION_MARKER(0x8001EF30, "GTOS.EXE");
    frame = gtos_local_stack_push(0x30, 0x8001EF30);
    red0 = r0 * (uint32)intensity;
    green0 = g0 * (uint32)intensity;
    blue0 = b0 * (uint32)intensity;
    red1 = r1 * (uint32)intensity;
    green1 = g1 * (uint32)intensity;
    right = (uint32)x + (uint32)width;
    w_u16(frame.address + 0x12, y);
    w_u16(frame.address + 0x16, y);
    bottom = (uint32)y + (uint32)height;
    w_u16(frame.address + 0x10, x);
    w_u16(frame.address + 0x18, x);
    w_u16(frame.address + 0x1A, bottom);
    w_u16(frame.address + 0x1E, bottom);
    blue1 = b1 * (uint32)intensity;
    w_u8(frame.address + 0x23, 0x38);
    w_u8(frame.address + 0x20, (sint32)red0 >> 8);
    w_u8(frame.address + 0x21, (sint32)green0 >> 8);
    w_u8(frame.address + 0x22, (sint32)blue0 >> 8);
    w_u8(frame.address + 0x28, (sint32)red1 >> 8);
    w_u8(frame.address + 0x29, (sint32)green1 >> 8);
    w_u8(frame.address + 0x2A, (sint32)blue1 >> 8);
    /* the original leaves the fourth byte of this color unchanged */
    first = r_u32(frame.address + 0x20);
    second = r_u32(frame.address + 0x28);
    w_u16(frame.address + 0x14, right);
    w_u16(frame.address + 0x1C, right);
    w_u32(frame.address + 0x24, first);
    w_u32(frame.address + 0x2C, second);
    result = sub_8001EE84(ordering, frame.address + 0x10, frame.address + 0x20);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001F7AC(uint32 owner, sint32 index)
{
    uint32 entry, source;
    FUNCTION_MARKER(0x8001F7AC, "GTOS.EXE");
    entry = owner + 512 + 116 * (uint32)index;
    source = r_u32(0x80079EE4);
    gt_settings_payload_copy96(entry + 18, source);
    gtmain_string_copy(entry, 0x80076304);
    w_u16(entry + 114, 1);
    return 1;
}

uint32 sub_8001F8C0(uint32 owner, sint32 index)
{
    uint32 target, entry;
    FUNCTION_MARKER(0x8001F8C0, "GTOS.EXE");
    if (index >= 120) return 0;
    target = r_u32(0x80079EE4);
    entry = owner + 512 + 116 * (uint32)index + 18;
    gt_settings_payload_copy96(target, entry);
    printf((const char *)psx_addr(0x8004C230, 68), index);
    return 1;
}

uint32 sub_8001F9B8(uint32 data)
{
    uint32 checksum;
    FUNCTION_MARKER(0x8001F9B8, "GTOS.EXE");
    checksum = gtend_data_checksum(data, 14432);
    w_u32(data + 14432, checksum);
    return checksum;
}

sint32 sub_8001F9E4(uint32 data)
{
    uint32 checksum, stored;
    FUNCTION_MARKER(0x8001F9E4, "GTOS.EXE");
    checksum = gtend_data_checksum(data, 14432);
    stored = r_u32(data + 14432);
    return stored == checksum ? 0 : -1;
}
