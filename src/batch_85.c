#include "batch.h"

sint32 sub_80026290(sint32 value, sint32 lower, sint32 upper)
{
    FUNCTION_MARKER(0x80026290, "GTOS.EXE");
    if (value < lower) return lower;
    if (upper < value) return upper;
    return value;
}

sint32 sub_800262B8(sint32 first, sint32 second)
{
    FUNCTION_MARKER(0x800262B8, "GTOS.EXE");
    return first < second ? first : second;
}

sint32 sub_800262D4(sint32 first, sint32 second)
{
    FUNCTION_MARKER(0x800262D4, "GTOS.EXE");
    return second < first ? first : second;
}

sint32 sub_800262F0(uint32 position, uint32 first_extent, uint32 second_extent,
    sint32 lower, sint32 upper)
{
    sint32 value, left, right, extent, result;
    FUNCTION_MARKER(0x800262F0, "GTOS.EXE");
    if (r_s32(position) < lower) w_u32(position, lower);
    if (upper < r_s32(position)) w_u32(position, upper);
    value = r_s32(position);
    left = (uint32)value - (uint32)lower;
    right = (uint32)upper - (uint32)value;
    extent = sub_800262B8(left, right);
    if (extent < r_s32(first_extent)) w_u32(first_extent, extent);
    result = extent < r_s32(second_extent);
    if (result) w_u32(second_extent, extent);
    return result;
}

sint32 sub_8002638C(sint32 value, sint32 lower, sint32 upper, uint32 decrement, uint32 increment)
{
    FUNCTION_MARKER(0x8002638C, "GTOS.EXE");
    if (decrement) {
        sub_8001409C(0);
        value = (uint32)value - 1;
        if (value < lower) value = lower;
    }
    if (increment) {
        sub_8001409C(0);
        value = (uint32)value + 1;
        if (upper < value) value = upper;
    }
    return value;
}

sint32 sub_80026418(uint32 player, uint32 settings)
{
    uint32 first, second, third;
    FUNCTION_MARKER(0x80026418, "GTOS.EXE");
    if (r_u8(0x8007633C + player) != 2) return 0;
    first = r_u8(settings + 12);
    second = r_u8(settings + 13);
    third = r_u8(settings + 14);
    if (first < 16 && second < 16 && third < 16) return 0;
    w_u8(0x8004EB1C, first < 16 ? 2 : 0);
    return 1;
}
