#include "batch.h"
#include "game_local_stack.h"

sint32 sub_80026B1C(sint32 value, sint32 divisor)
{
    sint32 scaled = (uint32)value << 8;
    FUNCTION_MARKER(0x80026B1C, "GTOS.EXE");
    if (!divisor)
        gt_draft_exception(7);
    if (divisor == -1 && scaled == (sint32)0x80000000)
        gt_draft_exception(6);
    return scaled / divisor;
}

uint32 sub_80026B54(sint32 value, uint32 output)
{
    sint32 quotient, hundreds = 0;
    uint32 result;
    FUNCTION_MARKER(0x80026B54, "GTOS.EXE");
    if (value < 0) {
        value = 0 - (uint32)value;
        w_u8(output++, 45);
    }
    if (value >= 100) {
        quotient = value / 100;
        w_u8(output++, (uint32)quotient + 48);
        value = (uint32)value - (uint32)quotient * 100;
        hundreds = 1;
    }
    if (value >= 10 || hundreds) {
        quotient = value / 10;
        w_u8(output++, (uint32)quotient + 48);
        value = (uint32)value - (uint32)quotient * 10;
    }
    result = (uint32)value + 48;
    w_u8(output, result);
    w_u8(output + 1, 0);
    return result;
}

sint32 sub_80026C14(uint32 ordering, uint32 text, sint32 x, sint32 y,
    sint32 number, sint32 intensity, uint32 pulse)
{
    sint32 component, result;
    uint32 color, width;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80026C14, "GTOS.EXE");
    component = intensity >> 1;
    if (pulse)
        component = sub_80013F2C(0, component);
    color = sub_80013CBC(6, component);
    sub_8002B544(color);
    width = sub_8001F1B4(1, text, 0);
    sub_8001F16C(ordering, (uint32)x - (uint32)((sint32)width >> 1) - 12,
        y, text, 0);
    sub_8002B544(gtmain_menu_gray(intensity >> 1));
    frame = gtos_local_stack_push(0x20, 0x80026C14);
    sub_80026B54(number, frame.address + 0x18);
    width = gtmain_menu_fixed_text_width(1, frame.address + 0x18);
    result = sub_8001498C(ordering, (uint32)x - width + 54,
        y, frame.address + 0x18, 1);
    gt_local_stack_pop(frame);
    return result;
}
