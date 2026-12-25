#include "batch.h"
#include "game_local_stack.h"

uint32 sub_800290E0(uint32 ordering, uint32 request, sint32 x, sint32 y, sint32 intensity)
{
    uint32 count, index, result, slot_x, line_y, reading = 1;
    uint32 first, second, color, value, width;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x800290E0, "GTOS.EXE");
    frame = gtos_local_stack_push(0x30, 0x800290E0);
    w_u32(frame.address + 0x28, y);
    w_u8(frame.address + 0x18, 0);
    w_u8(frame.address + 0x19, 0);
    count = r_u16(request + 10);
    sub_8002B460(3);
    result = count * 16 - 4;
    slot_x = (uint32)x - result;
    if (count) {
        line_y = r_u32(frame.address + 0x28) + 26;
        for (index = 0; index < count; ++index) {
            w_u16(frame.address + 0x20, slot_x);
            w_u16(frame.address + 0x22, line_y);
            w_u16(frame.address + 0x24, slot_x + 23);
            w_u16(frame.address + 0x26, line_y);
            first = r_u32(frame.address + 0x20);
            second = r_u32(frame.address + 0x24);
            w_u32(frame.address + 0x10, first);
            w_u32(frame.address + 0x14, second);
            if ((sint32)index == r_s8(request))
                color = (uint32)sub_80013F2C(2, intensity) & 255;
            else
                color = gtmain_menu_gray(intensity >> 2);
            sub_8002CB00(ordering, frame.address + 0x10, color);
            if (reading) {
                value = r_u8(r_u32(request + 4) + index);
                w_u8(frame.address + 0x18, value);
                if (value) {
                    width = sub_8002B5D0(3, frame.address + 0x18);
                    y = r_s32(frame.address + 0x28);
                    sub_8002B6E0(ordering,
                        slot_x + (uint32)((sint32)(24 - width) >> 1),
                        y, frame.address + 0x18);
                } else {
                    reading = 0;
                }
            }
            slot_x += 32;
        }
        result = 0;
    }
    gt_local_stack_pop(frame);
    return result;
}

uint32 sub_8002926C(uint32 ordering, uint32 request, sint32 x, sint32 y, sint32 intensity)
{
    sint32 width, selected_row, column_offset, glyph_width, row_y;
    uint32 first, second, top, color, row, column, columns, glyph_x, result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x8002926C, "GTOS.EXE");
    frame = gtos_local_stack_push(0x48, 0x8002926C);
    w_u32(frame.address + 0x28, ordering);
    w_u32(frame.address + 0x30, y);
    width = sub_8002B5D0(2, 0x80077532);
    w_u16(frame.address + 0x38, (uint32)x - (uint32)(width >> 1) + 128);
    sub_8002B530(0);
    sub_8002B544(gtmain_menu_gray(intensity >> 1));
    y = r_s32(frame.address + 0x30);
    first = r_u16(request + 8);
    w_u16(frame.address + 0x40, (uint32)y + 141);
    ordering = r_u32(frame.address + 0x28);
    y = r_s32(frame.address + 0x30);
    if (first)
        sub_80028FA4(ordering, request, (uint32)x + 128, y, intensity);
    else
        sub_800290E0(ordering, request, (uint32)x + 128, y, intensity);
    selected_row = r_s8(request + 13);
    if (selected_row < 6) {
        y = r_s32(frame.address + 0x30);
        column_offset = r_s8(request + 12) * 16;
        top = (uint32)y + (uint32)(selected_row * 17) + 36;
        w_u16(frame.address + 0x22, top);
        w_u16(frame.address + 0x20, (uint32)x + (uint32)column_offset - 4);
        column_offset = r_s8(request + 12) * 16;
        w_u16(frame.address + 0x26, top + 18);
        w_u16(frame.address + 0x24, (uint32)x + (uint32)column_offset + 14);
    } else {
        first = r_u16(frame.address + 0x38);
        second = first + (uint32)width + 1;
        top = r_u16(frame.address + 0x40);
        w_u16(frame.address + 0x20, first - 2);
        w_u16(frame.address + 0x24, second);
        w_u16(frame.address + 0x22, top);
        w_u16(frame.address + 0x26, top + 18);
    }
    first = r_u32(frame.address + 0x20);
    second = r_u32(frame.address + 0x24);
    w_u32(frame.address + 0x18, first);
    w_u32(frame.address + 0x1C, second);
    color = ((uint32)sub_80013F2C(2, intensity) & 255) | 0x03000000;
    ordering = r_u32(frame.address + 0x28);
    sub_8002A050(ordering, frame.address + 0x18, color);
    ordering = r_u32(frame.address + 0x28);
    sub_8002A00C(ordering, 0x220);
    sub_8002B460(2);
    for (row = 0; row < 6; ++row) {
        columns = row == 5 ? 15 : 16;
        y = r_s32(frame.address + 0x30);
        row_y = (sint16)((uint32)y + 36 + row * 17);
        for (column = 0; column < columns; ++column) {
            w_u8(0x8004F698, gtmain_menu_glyph_index(column, row));
            glyph_width = sub_8002B5D0(2, 0x8004F698);
            glyph_x = (uint32)x + 4 + column * 16 - (uint32)(glyph_width >> 1);
            ordering = r_u32(frame.address + 0x28);
            sub_8002B6E0(ordering, glyph_x, row_y, 0x8004F698);
        }
    }
    first = r_s16(frame.address + 0x38);
    ordering = r_u32(frame.address + 0x28);
    second = r_s16(frame.address + 0x40);
    result = sub_8002B6E0(ordering, first, second, 0x80077532);
    gt_local_stack_pop(frame);
    return result;
}
