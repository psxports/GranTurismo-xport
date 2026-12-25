#include "batch.h"

void sub_80018C90(uint32 state, uint32 column, uint32 ordering, uint32 rectangle)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 first, end, x, y, row;
    uint32 records, record, text;
    FUNCTION_MARKER(0x80018C90, "GTMENU.EXE");
    first = r_s16(state + column * 2 + 6);
    end = r_s16(state + column * 11080 + 50);
    if (first + 9 < end) end = first + 9;
    gtmenu_text_color_set(0x808080);
    gtmenu_text_font_set(0);
    x = r_s16(rectangle) + 2;
    if (end <= first) return;
    frame = gtmenu_local_stack_push(136, 0x80018C90);
    records = state + column * 11080 + 36;
    for (row = 0; row < end - first; ++row) {
        y = r_s16(rectangle + 2) + row * 16;
        record = records + (uint32)(row + first) * 96 + 416;
        text = gtmenu_record_display_name(record, frame.address);
        gtmenu_text_draw(ordering, x, y, text);
    }
    gtmenu_local_stack_pop(frame);
}

uint32 sub_80018DE4(uint32 state, uint32 column, uint32 ordering, uint32 rectangle, sint32 phase)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 y, first, selected;
    uint32 first_word, second_word, color = 255, result;
    FUNCTION_MARKER(0x80018DE4, "GTMENU.EXE");
    y = r_s16(rectangle + 2);
    first = r_s16(state + column * 2 + 6);
    selected = r_s16(state + column * 2 + 16);
    first_word = r_u32(rectangle);
    second_word = r_u32(rectangle + 4);
    frame = gtmenu_local_stack_push(8, 0x80018DE4);
    w_u32(frame.address, first_word);
    w_u32(frame.address + 4, second_word);
    y += (selected - first) * 16;
    w_u16(frame.address + 2, y);
    w_u16(frame.address + 6, y + 16);
    if (phase < 256) color = (uint32)phase & 255;
    result = gtmenu_rectangle_draw(ordering, frame.address, color);
    gtmenu_local_stack_pop(frame);
    return result;
}

void sub_80018E5C(uint32 state, uint32 column, uint32 ordering)
{
    uint32 rectangle, wave, text, color;
    sint32 y, kind;
    FUNCTION_MARKER(0x80018E5C, "GTMENU.EXE");
    rectangle = 0x80058388 + column * 8;
    y = r_s16(rectangle + 2);
    wave = gtmenu_triangle_wave((uint32)r_s16(state + 0x56B4) * 8);
    kind = r_s16(state + column * 2 + 28);
    switch (kind) {
    case 0:
        sub_80018C90(state, column, ordering, rectangle);
        sub_80018DE4(state, column, ordering, rectangle, wave);
        return;
    case 1:
        sub_80018920(state, column, ordering, rectangle);
        return;
    case 5:
        sub_80018BC4(state, column, ordering);
        /* continue through the steady choice and list paths */
    case 3:
        sub_80018C18(state, column, ordering, 1);
        break;
    case 2:
        sub_80018C18(state, column, ordering, 0);
        break;
    case 4:
    case 6:
    case 7:
    case 8:
        if ((uint32)r_s16(state + 20) != column) wave = 128;
        color = ((wave & 255) << 8) | 0x800000;
        text = r_u32(0x80058398 + column * 4);
        gtmenu_text_centered_at_y(ordering, rectangle, y + 16, color, text);
        text = r_u32(0x800583A0 + (uint32)kind * 4);
        gtmenu_text_centered_at_y(ordering, rectangle, y + 64, 0x808080, text);
        return;
    default:
        return;
    }
    sub_80018C90(state, column, ordering, rectangle);
    sub_80018DE4(state, column, ordering, rectangle, 256);
}

uint32 sub_80018FF8(uint32 state, uint32 ordering)
{
    uint32 phase;
    FUNCTION_MARKER(0x80018FF8, "GTMENU.EXE");
    gtmenu_text_color_set(0x808080);
    gtmenu_text_font_set(0);
    sub_80018E5C(state, 0, ordering);
    sub_80018E5C(state, 1, ordering);
    phase = r_u16(state + 0x56B4) + 1;
    w_u16(state + 0x56B4, phase);
    return phase;
}
