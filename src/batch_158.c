#include "batch.h"

uint32 sub_800473D4(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, sint32 disabled, uint32 highlight, uint32 alternate)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 center = x, top = y, title, model, title_x, title_y;
    uint32 first, second, third, offset, arguments[1], color, green, red, result;
    sint32 active = intensity, background = intensity, slide, product, pulse;
    FUNCTION_MARKER(0x800473D4, "GTMAIN.EXE");
    frame = gt_local_stack_push(40, 0x800473D4);
    for (offset = 0; offset < 24; offset += 12) {
        first = r_u32(0x8008D9FC + offset);
        second = r_u32(0x8008DA00 + offset);
        third = r_u32(0x8008DA04 + offset);
        w_u32(frame.address + 8 + offset, first);
        w_u32(frame.address + 12 + offset, second);
        w_u32(frame.address + 16 + offset, third);
    }
    first = r_u32(0x8008DA14);
    second = r_u32(0x8008DA18);
    w_u32(frame.address + 32, first);
    w_u32(frame.address + 36, second);
    if (disabled < 0) {
        active = intensity >> 1;
        background = intensity >> 2;
    }
    slide = r_s8(0x800B538E);
    if (slide && (highlight & 1)) {
        slide = 16 - slide;
        product = (sint32)((uint32)active * (uint32)slide);
        center += (uint32)slide * 16;
        active = (sint32)((uint32)active - (uint32)(product / 16));
    }
    if (entry == -2 || entry == -1) {
        title = entry == -2 ? 0x800BD481 : 0x800BD46D;
        model = 0x800921D4;
        title_x = center - (uint32)(gtmain_text_width(2, title) >> 1);
        title_y = top + 4;
    } else {
        title_x = center - 136;
        title = r_u32(0x800B5380) + (uint32)entry * 116;
        title_y = top;
        model = gtmain_parts_car_name(r_u16(title + 18) & 0xFFF);
        arguments[0] = (uint32)entry + 1;
        gtmain_string_format(frame.address + 8, 0x800BD6E0, arguments, 1);
    }
    if (highlight) {
        pulse = gtmain_menu_pulse_component(0, active);
        w_u16(frame.address, center - 144);
        w_u16(frame.address + 2, top - 1);
        w_u16(frame.address + 4, center + 143);
        w_u16(frame.address + 6, top + 28);
        red = ((sint32)((uint32)pulse * 63) >> 7) + 127;
        green = ((sint32)((uint32)pulse * 127) >> 7) + 127;
        color = (red & 255) | ((green & 255) << 8) |
            ((green & 255) << 16) | 0x02000000;
        gtmain_packet_outline(ordering, frame.address, color);
    }
    gtmain_text_color(gtmain_menu_gray(active));
    gtmain_text_font(2);
    gtmain_font_text_draw(ordering, title_x, title_y, title);
    gtmain_text_font(1);
    gtmain_font_text_draw(ordering, title_x + 4, top + 18, frame.address + 8);
    color = ((uint32)active << 7) & 0xFF00;
    if (alternate) {
        color |= ((uint32)active & 255) | (((uint32)(active >> 2) & 255) << 16);
    } else {
        color |= ((uint32)(active >> 2) & 255) | (((uint32)active & 255) << 16);
    }
    gtmain_text_color(color);
    gtmain_text_width(1, model);
    gtmain_font_text_draw(ordering, title_x + 52, top + 18, model);
    w_u16(frame.address, center - 144);
    w_u16(frame.address + 2, top);
    w_u16(frame.address + 4, center + 143);
    w_u16(frame.address + 6, top + 27);
    if (alternate) {
        color = (uint32)((sint32)((uint32)background * 79) >> 7) & 255;
        color |= ((uint32)background * 94) & 0xFF00;
    } else {
        color = ((uint32)background * 158) & 0xFF00;
        color |= ((uint32)((sint32)((uint32)background * 95) >> 7) & 255) << 16;
    }
    gtmain_packet_rectangle(ordering, frame.address, color | 0x02000000);
    result = gtmain_packet_page(ordering, 544);
    gt_local_stack_pop(frame);
    return result;
}
