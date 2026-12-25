#include "batch.h"
#include "game_local_stack.h"

uint32 sub_80026D14(uint32 ordering, sint32 first, sint32 second,
    sint32 lower, sint32 upper, sint32 x, sint32 divisor, sint32 y,
    uint32 palette, sint32 intensity)
{
    sint32 first_value, second_value;
    uint32 first_x, second_x, span, color, result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80026D14, "GTOS.EXE");
    first_value = sub_80026290(first, lower, upper);
    second_value = sub_80026290(second, lower, upper);
    first_x = (uint32)x + (uint32)sub_80026B1C((uint32)first_value - (uint32)lower, divisor);
    second_x = (uint32)x + (uint32)sub_80026B1C((uint32)second_value - (uint32)lower, divisor);
    span = second_x - first_x;
    result = (uint32)y + 1;
    if ((sint32)(span + 1) <= 0)
        return result;
    frame = gtos_local_stack_push(0x20, 0x80026D14);
    w_u16(frame.address + 0x18, first_x);
    w_u16(frame.address + 0x1A, result);
    w_u16(frame.address + 0x1C, first_x + span);
    w_u16(frame.address + 0x1E, (uint32)y + 6);
    w_u32(frame.address + 0x10, r_u32(frame.address + 0x18));
    w_u32(frame.address + 0x14, r_u32(frame.address + 0x1C));
    color = sub_80013CBC(palette, intensity);
    sub_8002A050(ordering, frame.address + 0x10, color);
    result = sub_8002A00C(ordering, 0x200);
    gt_local_stack_pop(frame);
    return result;
}

uint32 sub_80026E30(sint32 value, sint32 lower, sint32 upper,
    uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 alternate)
{
    sint32 half = intensity >> 1, clamped;
    uint32 range, offset, position, color, result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80026E30, "GTOS.EXE");
    sub_8002B460(2);
    sub_8002B530(0);
    sub_8002B544(sub_80013CBC(7, half));
    sub_8001F16C(ordering, x, (uint32)y + 14, 0x80078ED2, 0);
    if (value < 0) {
        sub_8002B544(gtmain_menu_gray(half));
        return sub_8001F16C(ordering, (uint32)x + 128,
            (uint32)y + 14, 0x80078F9E, 0);
    }
    range = (uint32)upper - (uint32)lower;
    clamped = sub_80026290(value, lower, upper);
    offset = (uint32)clamped - (uint32)lower;
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    frame = gtos_local_stack_push(0x38, 0x80026E30);
    w_u16(frame.address + 0x20, position);
    w_u16(frame.address + 0x30, (uint32)y + 1);
    w_u16(frame.address + 0x22, (uint32)y + 1);
    w_u16(frame.address + 0x28, y);
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    w_u16(frame.address + 0x24, position);
    w_u16(frame.address + 0x26, (uint32)y + 6);
    w_u32(frame.address + 0x18, r_u32(frame.address + 0x20));
    w_u32(frame.address + 0x1C, r_u32(frame.address + 0x24));
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    sub_8001E4F4(0x8004ED30, ordering, position - 3, (uint32)y + 1, half);
    if (alternate >= 0) {
        clamped = sub_80026290(alternate, lower, upper);
        offset = (uint32)clamped - (uint32)lower;
        position = (uint32)x + (uint32)sub_80026B1C(offset, range);
        w_u16(frame.address + 0x20, position);
        w_u16(frame.address + 0x22, r_u16(frame.address + 0x30));
        position = (uint32)x + (uint32)sub_80026B1C(offset, range);
        w_u16(frame.address + 0x24, position);
        w_u16(frame.address + 0x26, (uint32)y + 6);
        w_u32(frame.address + 0x18, r_u32(frame.address + 0x20));
        w_u32(frame.address + 0x1C, r_u32(frame.address + 0x24));
        color = sub_80013CBC(19, intensity);
        sub_8002A050(ordering, frame.address + 0x18, color);
    }
    w_u16(frame.address + 0x20, (uint32)x - 1);
    w_u16(frame.address + 0x24, (uint32)x + 257);
    w_u16(frame.address + 0x26, (uint32)y + 7);
    w_u16(frame.address + 0x22, r_u16(frame.address + 0x28));
    w_u32(frame.address + 0x18, r_u32(frame.address + 0x20));
    w_u32(frame.address + 0x1C, r_u32(frame.address + 0x24));
    color = gtmain_menu_gray(intensity);
    sub_8002CB00(ordering, frame.address + 0x18, color);
    result = sub_8002A00C(ordering, 0x200);
    gt_local_stack_pop(frame);
    return result;
}
