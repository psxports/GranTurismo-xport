#include "batch.h"

uint32 sub_8002198C(uint32 ordering, sint32 x, sint32 y, sint32 entry, uint32 column)
{
    uint32 kind;
    uint32 text;
    sint32 width;
    FUNCTION_MARKER(0x8002198C, "GTOS.EXE");
    if (column == 0u && r_s8(0x80076325u) != 0) {
        column = 1u;
    }
    kind = r_u8(r_u32(0x8007631Cu) + ((uint32)entry << 3u) + 1u);
    text = r_u32(0x8004E870u + kind * 20u + column * 4u);
    width = sub_800148A0(text);
    return sub_80014764(ordering, (uint32)x - (uint32)(width >> 1), (uint32)y, text);
}

uint32 sub_80021DB4(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer,
    sint32 intensity, sint32 mode, uint32 footer)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 output;
    uint32 state;
    uint32 index = 0;
    uint32 pending = 0;
    uint32 hint = 0x8007822Cu;
    uint32 result;
    uint32 color;
    uint32 x_bits = (uint32)x;
    uint32 y_bits = (uint32)y;
    FUNCTION_MARKER(0x80021DB4, "GTOS.EXE");
    frame = gtos_local_stack_push(152u, 0x80021DB4u);
    output = frame.address;
    state = r_u32(0x80078588u);
    sub_80022BC0(ordering, 0x8004E860u, x_bits + 160u, y_bits + 62u,
        framebuffer, intensity, 1u, output);
    sub_8002B530(2u);
    for (;;) {
        sint32 entry = r_s8(output + index + 2u);
        uint32 selected = 0;
        sint32 row_x;
        sint32 row_y;
        uint32 row_intensity;
        if (entry < 0) {
            break;
        }
        if (entry == r_s8(0x8004E861u)) {
            selected = 1u;
            sub_8002B530(2u);
            sub_8002B460(2);
            color = gtmain_menu_gray(intensity >> 1);
            sub_8002B544(color);
            entry = r_s8(output + index + 2u);
            sub_8002198C(ordering, (sint32)(x_bits + 160u), (sint32)(y_bits + 210u),
                entry, (uint32)mode);
        }
        entry = r_s8(output + index + 2u);
        row_x = r_s16(output + index * 2u + 0x32u);
        row_y = r_s16(output + index * 2u + 0x62u);
        row_intensity = r_u8(output + index + 0x1Au);
        ++index;
        sub_800212EC(ordering + 4u, row_x, row_y, row_intensity, entry, selected, mode, footer);
    }
    result = r_s8(0x80076325u) != 1;
    if (mode == 0 && result != 0u) {
        sub_8002B530(0u);
        color = gtmain_menu_gray(sub_80013F2C(0, intensity >> 1));
        sub_8002B544(color);
        sub_8002B460(1);
        if ((r_u8(r_u32(state + 152u) + 1u) & 0xF0u) == 0x20u) {
            hint = 0x8007824Bu;
        }
        pending = 1u;
        result = sub_8001F16C(ordering, x_bits + 24u, y_bits + 44u, hint, 0u);
    }
    if (footer) {
        sint32 selection = r_s8(0x8004E861u);
        result = sub_80020DB8(ordering, (sint32)(x_bits + 160u), (sint32)(y_bits + 190u),
            intensity, selection, pending);
    }
    gtos_local_stack_pop(frame);
    return result;
}
