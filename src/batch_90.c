#include "batch.h"
#include "game_local_stack.h"

static void gtos_calibration_copy_endpoints(uint32 frame)
{
    uint32 first = r_u32(frame + 0x30);
    uint32 second = r_u32(frame + 0x34);
    w_u32(frame + 0x28, first);
    w_u32(frame + 0x2C, second);
}

uint32 sub_800270AC(sint32 value, sint32 lower, sint32 upper, sint32 center,
    sint32 inner, sint32 outer, uint32 ordering, sint32 x, sint32 y,
    sint32 intensity, uint32 selection, sint32 left_limit, sint32 right_limit)
{
    sint32 half = intensity >> 1, brightness, clamped;
    uint32 range, offset, position, fraction, connector_x, center_x;
    uint32 left_inner, right_inner, color, result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x800270AC, "GTOS.EXE");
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
    frame = gtos_local_stack_push(0x50, 0x800270AC);
    w_u16(frame.address + 0x30, position);
    w_u16(frame.address + 0x32, (uint32)y + 1);
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    w_u16(frame.address + 0x34, position);
    w_u16(frame.address + 0x36, (uint32)y + 6);
    gtos_calibration_copy_endpoints(frame.address);
    brightness = selection < 3 ? sub_80013F2C(0, half) : half;
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    sub_8001E4F4(0x8004ED30, ordering, position - 3, (uint32)y + 1, brightness);
    if (left_limit > 0) {
        clamped = sub_80026290(left_limit, lower, upper);
        offset = (uint32)clamped - (uint32)lower;
        w_u16(frame.address + 0x32, (uint32)y + 1);
        w_u16(frame.address + 0x30, x);
        position = (uint32)x + (uint32)sub_80026B1C(offset, range);
        w_u16(frame.address + 0x34, position - 1);
        w_u16(frame.address + 0x36, (uint32)y + 6);
        gtos_calibration_copy_endpoints(frame.address);
        color = sub_80013CBC(19, intensity);
        sub_8002A050(ordering, frame.address + 0x28, color);
    }
    if (right_limit > 0) {
        clamped = sub_80026290(right_limit, lower, upper);
        fraction = sub_80026B1C((uint32)clamped - (uint32)lower, range);
        if ((sint32)(256 - fraction) > 0) {
            w_u16(frame.address + 0x32, (uint32)y + 1);
            position = (uint32)x + fraction;
            w_u16(frame.address + 0x30, position + 1);
            w_u16(frame.address + 0x34, position - (fraction - 257) - 1);
            w_u16(frame.address + 0x36, (uint32)y + 6);
            gtos_calibration_copy_endpoints(frame.address);
            color = sub_80013CBC(19, intensity);
            sub_8002A050(ordering, frame.address + 0x28, color);
        }
    }
    sub_8002B460(1);
    sub_8002B530(0);
    offset = (uint32)center - (uint32)lower;
    fraction = sub_80026B1C(offset, range);
    connector_x = (uint32)x + 180;
    center_x = (uint32)x + fraction;
    w_u16(frame.address + 0x30, connector_x);
    w_u16(frame.address + 0x34, connector_x);
    w_u16(frame.address + 0x32, (uint32)y + 14);
    w_u16(frame.address + 0x36, (uint32)y + 12);
    gtos_calibration_copy_endpoints(frame.address);
    w_u16(frame.address + 0x48, y);
    color = sub_80013CBC(6, half);
    sub_8002E7FC(ordering, frame.address + 0x28, color);
    w_u16(frame.address + 0x30, connector_x);
    w_u16(frame.address + 0x32, (uint32)y + 12);
    w_u16(frame.address + 0x34, center_x);
    w_u16(frame.address + 0x36, (uint32)y + 12);
    gtos_calibration_copy_endpoints(frame.address);
    color = sub_80013CBC(6, half);
    sub_8002E7FC(ordering, frame.address + 0x28, color);
    w_u16(frame.address + 0x30, center_x);
    w_u16(frame.address + 0x32, (uint32)y + 12);
    w_u16(frame.address + 0x34, center_x);
    w_u16(frame.address + 0x36, (uint32)y + 8);
    gtos_calibration_copy_endpoints(frame.address);
    color = sub_80013CBC(6, half);
    sub_8002E7FC(ordering, frame.address + 0x28, color);
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    w_u16(frame.address + 0x30, position);
    w_u16(frame.address + 0x32, (uint32)y + 1);
    position = (uint32)x + (uint32)sub_80026B1C(offset, range);
    w_u16(frame.address + 0x34, position);
    w_u16(frame.address + 0x36, (uint32)y + 2);
    gtos_calibration_copy_endpoints(frame.address);
    color = sub_80013CBC(6, intensity);
    sub_8002A050(ordering, frame.address + 0x28, color);
    sub_80026C14(ordering, 0x80078EB2, (uint32)x + 192, (uint32)y + 14,
        (uint32)center - 128, intensity, selection == 0);
    left_inner = (uint32)center - (uint32)inner;
    right_inner = (uint32)center + (uint32)inner;
    sub_80026D14(ordering, left_inner, right_inner, lower, upper,
        x, range, y, 5, intensity);
    sub_80026C14(ordering, 0x80078EBA, (uint32)x + 192, (uint32)y + 30,
        inner, intensity, selection == 2);
    sub_80026D14(ordering, right_inner, (uint32)center + (uint32)outer,
        lower, upper, x, range, y, 4, intensity);
    sub_80026D14(ordering, (uint32)center - (uint32)outer, left_inner,
        lower, upper, x, range, y, 4, intensity);
    sub_80026C14(ordering, 0x80078ECD, (uint32)x + 192, (uint32)y + 22,
        outer, intensity, selection == 1);
    w_u16(frame.address + 0x30, (uint32)x - 1);
    w_u16(frame.address + 0x34, (uint32)x + 257);
    w_u16(frame.address + 0x36, (uint32)y + 7);
    w_u16(frame.address + 0x32, r_u16(frame.address + 0x48));
    gtos_calibration_copy_endpoints(frame.address);
    color = gtmain_menu_gray(intensity);
    sub_8002CB00(ordering, frame.address + 0x28, color);
    result = sub_8002A00C(ordering, 0x200);
    gt_local_stack_pop(frame);
    return result;
}
