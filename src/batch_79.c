#include "batch.h"
#include <stdio.h>

uint32 sub_800246B4(uint32 settings, sint32 kind)
{
    uint32 source, destination, first, second, word, lane, base, count, shift, index;
    sint32 tail;
    FUNCTION_MARKER(0x800246B4, "GTOS.EXE");
    if (!kind) {
        source = 0x8005237C;
        destination = settings + 1;
    } else if (kind == 1) {
        source = 0x80052398;
        destination = settings + 26;
    } else if (kind == 2) {
        source = 0x80052388;
        destination = settings + 10;
    } else return kind < 2 ? 1 : 2;
    first = r_u32(source);
    second = r_u32(source + 4);
    tail = r_s8(source + 8);
    for (index = 0; index < 2; ++index) {
        word = index ? second : first;
        base = (destination + 3) & ~3u;
        count = ((destination + 3) & 3) + 1;
        shift = (4 - count) * 8;
        for (lane = 0; lane < count; ++lane)
            w_u8(base + lane, word >> (shift + lane * 8));
        base = destination & ~3u;
        count = destination & 3;
        for (lane = count; lane < 4; ++lane)
            w_u8(base + lane, word >> ((lane - count) * 8));
        destination += 4;
    }
    w_u8(destination, tail);
    return first;
}

uint32 sub_80024790(uint32 original, uint32 replacement, uint32 mapping)
{
    uint32 result;
    FUNCTION_MARKER(0x80024790, "GTOS.EXE");
    result = r_u8(mapping + 3);
    if (result == original) { w_u8(mapping + 3, replacement); return result; }
    result = r_u8(mapping + 4);
    if (result == original) { w_u8(mapping + 4, replacement); return result; }
    result = r_u8(mapping + 5);
    if (result == original) { w_u8(mapping + 5, replacement); return result; }
    result = r_u8(mapping + 8);
    if (result == original) { w_u8(mapping + 8, replacement); return result; }
    result = r_u8(mapping + 6);
    if (result == original) { w_u8(mapping + 6, replacement); return result; }
    result = r_u8(mapping + 7);
    if (result == original) { w_u8(mapping + 7, replacement); return result; }
    result = r_u8(mapping);
    if (result == original) { w_u8(mapping, replacement); return result; }
    result = r_u8(mapping + 1);
    if (result == original) w_u8(mapping + 1, replacement);
    return result;
}

sint32 sub_80024854(sint32 button, sint32 action, uint32 mapping)
{
    uint32 offset, previous;
    sint32 result = 1;
    FUNCTION_MARKER(0x80024854, "GTOS.EXE");
    switch (button) {
    case 3: offset = 3; break;
    case 4: offset = 4; break;
    case 5: offset = 5; break;
    case 6: offset = 8; break;
    case 7: offset = 6; break;
    case 8: offset = 7; break;
    case 9: offset = 0; break;
    case 10: offset = 1; break;
    default: result = 0; break;
    }
    if (result) {
        previous = r_u8(mapping + offset);
        sub_80024790(action, previous, mapping);
        w_u8(mapping + offset, action);
    }
    printf((const char *)psx_addr(0x8004C5A4, 13), button, action);
    return result;
}
