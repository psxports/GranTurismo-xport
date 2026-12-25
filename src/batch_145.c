#include "batch.h"

uint32 sub_8001D7D8(sint32 index, uint32 ordering, sint32 x, sint32 y, sint32 intensity)
{
    uint32 color, text, width;
    sint32 editing;
    FUNCTION_MARKER(0x8001D7D8, "GTOS.EXE");
    sub_8002B460(3);
    editing = r_s8(0x800762E8);
    if (!editing) color = sub_80013E60(intensity >> 1);
    else if (index == 0 || index == 1 || index == 3 || index == 4)
        color = gtmain_menu_gray(intensity >> 2);
    else color = gtmain_menu_gray(intensity >> 3);
    sub_8002B544(color);
    text = r_u32(0x8004E714 + ((uint32)index << 2));
    width = sub_8001F1B4(3, text, 0);
    return sub_8001F16C(ordering + 4, (sint32)((uint32)x - (uint32)((sint32)width >> 1)),
        (sint32)((uint32)y + 48), text, 0);
}

uint32 sub_8001D8E4(sint32 index, uint32 ordering, sint32 x, sint32 y,
    uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 selector, output, text, width, result;
    uint32 x_bits = x, y_bits = y;
    sint32 selection, enabled;
    FUNCTION_MARKER(0x8001D8E4, "GTOS.EXE");
    if (index < 0) return 1;
    if (index > 4) return 4;
    frame = gtos_local_stack_push(0xE8, 0x8001D8E4);
    output = frame.address + 0x28;
    if (index == 3 || index == 4) {
        sub_8001D7D8(index, ordering, x, y, intensity);
        selection = r_s8(index == 3 ? 0x8004E6E1 : 0x8004E6F1);
        enabled = r_s8(0x800762E8);
        result = sub_80027A3C(ordering, x, (sint32)(y_bits + 64), intensity, selection,
            index == 3 ? 0x80081722 : 0x8008174B, index == 4, enabled);
        gtos_local_stack_pop(frame);
        return result;
    }
    selector = r_u32(0x8004E700 + ((uint32)index << 2));
    sub_8001D7D8(index, ordering, x, y, intensity);
    if (index == 0 || index == 1) {
        sub_80022BC0(ordering + 4, selector, x_bits - 130, y_bits + 94,
            framebuffer, intensity, 1, output);
        (void)r_s8(selector + 1);
        result = index == 0 ? sub_8001D3D0(ordering, x, intensity, output) :
            sub_8001D648(ordering, x, intensity, output);
        gtos_local_stack_pop(frame);
        return result;
    }
    sub_8002B460(2);
    sub_8002B544(sub_80013CBC(7, intensity >> 1));
    sub_8001F16C(ordering, (sint32)(x_bits - 140), (sint32)(y_bits + 208), 0x80078E80, 0);
    width = sub_8001F1B4(2, 0x80078E85, 0);
    sub_8001F16C(ordering, (sint32)(x_bits - (width - 140)), (sint32)(y_bits + 208), 0x80078E85, 0);
    sub_8002B460(1);
    if (r_s8(0x800762E8) == 1) {
        sub_8002B544(sub_80013CBC(2, intensity >> 1));
        width = sub_8001F1B4(1, 0x80078E3F, 0);
        sub_8001F16C(ordering, (sint32)(x_bits - (uint32)((sint32)width >> 1)),
            (sint32)(y_bits + 44), 0x80078E3F, 0);
    }
    sub_80022BC0(ordering + 4, selector, x_bits, y_bits + 45, framebuffer, intensity, 1, output);
    selection = r_s8(selector + 1);
    enabled = r_s8(0x800762E8);
    sub_80025E48(ordering, x_bits - 102, y_bits, intensity, output, 0x80081722, 0,
        selection, x_bits - 128, enabled);
    selection = r_s8(0x8004E691);
    enabled = r_s8(0x800762E8);
    result = sub_80025E48(ordering, x_bits + 86, y_bits, intensity, output, 0x8008174B, 1,
        selection, x_bits + 128, enabled);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001DD9C(void)
{
    FUNCTION_MARKER(0x8001DD9C, "GTOS.EXE");
    w_u8(0x800762E8, 0);
    w_u32(0x800792B4, 0x800816F8);
    gtmain_menu_parameter_selector_reset(0x8004E764);
    sub_80017B94(7);
    return 0;
}

uint32 sub_8001DDE4(uint32 ordering, sint32 x, sint32 y, sint32 intensity)
{
    uint32 half = intensity >> 1;
    FUNCTION_MARKER(0x8001DDE4, "GTOS.EXE");
    sub_80018080(ordering + 8000, x, y, half, half, half);
    return sub_80017C1C();
}
