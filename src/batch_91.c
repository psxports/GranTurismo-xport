#include "batch.h"
#include "game_local_stack.h"

uint32 sub_80027704(sint32 value, sint32 lower, sint32 upper,
    sint32 inner, sint32 outer, uint32 ordering, sint32 x, sint32 y,
    sint32 intensity, uint32 selection, uint32 label)
{
    sint32 half = intensity >> 1, brightness, clamped;
    uint32 range, offset, position, first, second, color, result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80027704, "GTOS.EXE");
    sub_8002B460(2);
    sub_8002B530(0);
    sub_8002B544(sub_80013CBC(7, half));
    sub_8001F16C(ordering, x, (uint32)y + 9, label, 0);
    if (value < 0) {
        sub_8002B544(gtmain_menu_gray(half));
        return sub_8001F16C(ordering, (uint32)x + 128,
            (uint32)y + 9, 0x80078F9E, 0);
    }
    range = (uint32)upper - (uint32)lower;
    clamped = sub_80026290(value, lower, upper);
    offset = (uint32)clamped - (uint32)lower;
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    frame = gtos_local_stack_push(0x38, 0x80027704);
    w_u16(frame.address + 0x30, position);
    w_u16(frame.address + 0x32, (uint32)y + 1);
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    w_u16(frame.address + 0x34, position);
    w_u16(frame.address + 0x36, (uint32)y + 6);
    first = r_u32(frame.address + 0x30);
    second = r_u32(frame.address + 0x34);
    w_u32(frame.address + 0x28, first);
    w_u32(frame.address + 0x2C, second);
    brightness = selection < 2 ? sub_80013F2C(0, half) : half;
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    sub_8001E4F4(0x8004ED30, ordering, position - 3, (uint32)y + 1, brightness);
    sub_8002B460(1);
    sub_8002B530(0);
    sub_80026D14(ordering, 0, inner, lower, upper, x, range, y, 5, intensity);
    sub_80026C14(ordering, 0x80078EBA, (uint32)x + 192, (uint32)y + 17,
        inner, intensity, selection == 1);
    sub_80026D14(ordering, inner, outer, lower, upper, x, range, y, 4, intensity);
    sub_80026C14(ordering, 0x80078ECD, (uint32)x + 192, (uint32)y + 9,
        outer, intensity, selection == 0);
    w_u16(frame.address + 0x30, x);
    w_u16(frame.address + 0x32, (uint32)y + 1);
    w_u16(frame.address + 0x34, (uint32)x + 255);
    w_u16(frame.address + 0x36, (uint32)y + 6);
    first = r_u32(frame.address + 0x30);
    second = r_u32(frame.address + 0x34);
    w_u32(frame.address + 0x28, first);
    w_u32(frame.address + 0x2C, second);
    sub_8002CB00(ordering, frame.address + 0x28, 0x02000000);
    w_u16(frame.address + 0x30, (uint32)x - 1);
    w_u16(frame.address + 0x32, y);
    w_u16(frame.address + 0x34, (uint32)x + 257);
    w_u16(frame.address + 0x36, (uint32)y + 7);
    first = r_u32(frame.address + 0x30);
    second = r_u32(frame.address + 0x34);
    w_u32(frame.address + 0x28, first);
    w_u32(frame.address + 0x2C, second);
    color = gtmain_menu_gray(intensity);
    sub_8002CB00(ordering, frame.address + 0x28, color);
    result = sub_8002A00C(ordering, 0x200);
    gt_local_stack_pop(frame);
    return result;
}
