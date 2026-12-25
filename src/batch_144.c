#include "batch.h"

uint32 sub_8001D250(uint32 ordering, sint32 x, sint32 y, uint32 strings,
    uint32 index, sint32 intensity)
{
    uint32 text;
    FUNCTION_MARKER(0x8001D250, "GTOS.EXE");
    sub_8002B460(2);
    sub_8002B544(gtmain_menu_gray(intensity >> 1));
    text = r_u32(strings + (index << 2));
    return sub_8001F16C(ordering, (sint32)((uint32)x + 40), y, text, 0);
}

uint32 sub_8001D2E4(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 value)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, bright, dim, index, x_bits = x, y_bits = y;
    sint32 active;
    FUNCTION_MARKER(0x8001D2E4, "GTOS.EXE");
    frame = gtos_local_stack_push(0x48, 0x8001D2E4);
    corners = frame.address + 0x10;
    active = (sint32)((uint32)value + 8) >> 4;
    bright = gtmain_menu_gray(intensity);
    dim = gtmain_menu_gray(intensity >> 2);
    for (index = 0; index < 16; ++index) {
        w_u32(corners, (x_bits & 65535) | ((y_bits + 2) << 16));
        w_u32(corners + 4, ((x_bits + 3) & 65535) | ((y_bits + 13) << 16));
        sub_8002A050(ordering, corners, (sint32)index < active ? bright : dim);
        x_bits += 5;
    }
    gtos_local_stack_pop(frame);
    return 0;
}

uint32 sub_8001D3D0(uint32 ordering, sint32 x, sint32 intensity, uint32 output)
{
    uint32 settings, index, text;
    sint32 y, half = intensity >> 1;
    sint32 label_x = (sint32)((uint32)x - 141);
    sint32 value_x = (sint32)((uint32)x + 40);
    FUNCTION_MARKER(0x8001D3D0, "GTOS.EXE");
    sub_8002B460(2);
    sub_8002B544(sub_80013CBC(14, half));
    y = r_s16(output + 98);
    sub_8001F16C(ordering, label_x, (sint32)((uint32)y - 16), 0x80077559, 0);
    settings = r_u32(0x800792B4);
    index = r_u8(settings + 19);
    sub_8002B544(gtmain_menu_gray(half));
    y = r_s16(output + 98);
    text = r_u32(0x8004E550 + (index << 2));
    sub_8001F16C(ordering, value_x, y, text, 0);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 100);
    index = r_u8(settings + 28);
    sub_8001D250(ordering, x, y, 0x8004E538, index, intensity);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 102);
    index = r_u8(settings + 21);
    sub_8001D250(ordering, x, y, 0x8004E544, index, intensity);
    sub_8002B460(2);
    sub_8002B544(sub_80013CBC(4, half));
    y = r_s16(output + 104);
    sub_8001F16C(ordering, label_x, (sint32)((uint32)y - 16), 0x80078D06, 0);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 104);
    index = r_u8(settings + 15);
    sub_8001D2E4(ordering, value_x, y, intensity, index);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 106);
    index = r_u8(settings + 16);
    sub_8001D2E4(ordering, value_x, y, intensity, index);
    sub_8002B460(2);
    sub_8002B544(sub_80013CBC(5, half));
    y = r_s16(output + 108);
    sub_8001F16C(ordering, label_x, (sint32)((uint32)y - 16), 0x80078D32, 0);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 108);
    index = r_u8(settings + 14);
    return sub_8001D250(ordering, x, y, 0x8004E530, index, intensity);
}

uint32 sub_8001D648(uint32 ordering, sint32 x, sint32 intensity, uint32 output)
{
    uint32 settings, index;
    sint32 y;
    FUNCTION_MARKER(0x8001D648, "GTOS.EXE");
    sub_8002B460(2);
    sub_8002B544(sub_80013CBC(2, intensity >> 1));
    y = r_s16(output + 98);
    sub_8001F16C(ordering, (sint32)((uint32)x - 141), (sint32)((uint32)y - 16), 0x80078D59, 0);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 98);
    index = r_u8(settings + 5);
    sub_8001D250(ordering, x, y, 0x8004E5C4, index, intensity);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 100);
    index = r_u8(settings + 6);
    sub_8001D250(ordering, x, y, 0x8004E5D0, index, intensity);
    settings = r_u32(0x800792B4);
    y = r_s16(output + 102);
    index = r_u8(settings + 4);
    sub_8001D250(ordering, x, y, 0x8004E530, index, intensity);
    settings = r_u32(0x800792B4);
    index = sub_8001CAE8(r_s16(settings));
    y = r_s16(output + 104);
    return sub_8001D250(ordering, x, y, 0x8004E5DC, index, intensity);
}
