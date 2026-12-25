#include "batch.h"

sint32 sub_8002499C(sint32 kind, sint32 direction, uint32 mapping)
{
    uint32 mode, index, second_index, pair_index, first, second, packed;
    uint8 updated;
    sint32 low, high;
    FUNCTION_MARKER(0x8002499C, "GTOS.EXE");
    if (kind == 2) {
        mode = r_u8(mapping + 2);
        if (mode == 7) {
            if (direction == -2) w_u8(mapping + 2, 18);
            else if (direction == -1) w_u8(mapping + 2, 16);
        } else if (mode == 16) {
            if (direction == -2) w_u8(mapping + 2, 7);
            else if (direction == -1) w_u8(mapping + 2, 18);
        } else if (mode == 18) {
            if (direction == -2) w_u8(mapping + 2, 16);
            else if (direction == -1) w_u8(mapping + 2, 7);
        } else w_u8(mapping + 2, 18);
        return 1;
    }
    if (kind < 3 || kind > 4) return 0;
    mode = r_u8(mapping + 3);
    if (mode < 16) {
        w_u8(mapping + 14, (mode << 4) | r_u8(mapping + 4));
        if (direction == -2) w_u8(mapping + 13, 1);
        else if (direction == -1) w_u8(mapping + 13, 8);
        index = r_u8(mapping + 13);
        second_index = r_u8(mapping + 13);
        first = r_u8(0x8004ED40 + index);
    } else {
        if (direction == -2) {
            updated = r_u8(mapping + 13) + 1;
            w_u8(mapping + 13, updated);
            if (updated >= 9) w_u8(mapping + 13, 0);
        } else if (direction == -1) w_u8(mapping + 13, r_u8(mapping + 13) - 1);
        index = r_u8(mapping + 13);
        if (!index) {
            first = r_u8(mapping + 14) >> 4;
            packed = r_u8(mapping + 14) & 15;
            w_u8(mapping + 3, first);
            w_u8(mapping + 4, packed);
            return 1;
        }
        first = r_u8(0x8004ED40 + index);
        second_index = r_u8(mapping + 13);
    }
    w_u8(mapping + 3, first);
    pair_index = r_u8(mapping + 13) * 2;
    second = r_u8(0x8004ED40 + second_index);
    w_u8(mapping + 4, second);
    low = r_s8(0x8004ED4C + pair_index);
    high = r_s8(0x8004ED4D + pair_index);
    w_u8(mapping + 9, low);
    w_u8(mapping + 10, high);
    pair_index = r_u8(mapping + 13) * 2;
    low = r_s8(0x8004ED60 + pair_index);
    high = r_s8(0x8004ED61 + pair_index);
    w_u8(mapping + 11, low);
    w_u8(mapping + 12, high);
    return 1;
}

uint32 sub_80024C20(uint32 original, uint32 replacement, uint32 mapping)
{
    uint32 mode, packed, upper, lower, result;
    FUNCTION_MARKER(0x80024C20, "GTOS.EXE");
    mode = r_u8(mapping + 3);
    if (mode >= 16) {
        packed = r_u8(mapping + 14);
        upper = packed >> 4;
        lower = packed & 15;
        if (upper == original) {
            result = lower | (replacement << 4);
            w_u8(mapping + 14, result);
            return result;
        }
        if (lower == original) {
            result = (upper << 4) | replacement;
            w_u8(mapping + 14, result);
            return result;
        }
    } else {
        if (mode == original) { w_u8(mapping + 3, replacement); return 1; }
        result = r_u8(mapping + 4);
        if (result == original) { w_u8(mapping + 4, replacement); return result; }
    }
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
