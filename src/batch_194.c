#include "batch.h"

sint32 sub_800498F4(uint32 controls)
{
    uint16 pressed;
    uint16 repeated;
    sint32 maximum;
    uint16 buttons;
    sint32 selection;
    sint32 result = -1;
    uint32 header;
    uint32 code;

    FUNCTION_MARKER(0x800498F4, "GTMAIN.EXE");
    pressed = r_u16(controls + 4);
    repeated = r_u16(controls + 8);
    maximum = r_s8(0x800B53B3);
    buttons = pressed | repeated;
    selection = r_s8(0x800B53B2);
    selection = gtmain_menu_selection(buttons, selection - 2, maximum - 1, 0x80, 0x20, 0, 0) + 2;
    w_u8(0x800B53B2, selection);
    if (buttons & 0x6000) {
        header = r_u32(0x800BEA34);
        w_u8(header + 1, selection);
        header = r_u32(0x800BEA34);
        code = r_u8(header + 1);
        w_u16(header + 4, (code << 6) - 47);
        result = r_s8(0x800B53B2);
    }
    if (buttons & 0x9000) {
        result = -2;
    }
    return result;
}

uint32 sub_800499C0(uint32 ordering, sint32 x, sint32 y, uint32 unused, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 mode;
    sint32 width;
    sint32 maximum;
    uint32 result = 0;
    uint32 color;
    uint32 centered;

    FUNCTION_MARKER(0x800499C0, "GTMAIN.EXE");
    (void)unused;
    frame = gt_local_stack_push(4, 0x800499C0);
    w_u32(frame.address, r_u32(0x8008DCB0));
    gtmain_menu_two_line_caption_draw(ordering, x, y, 0x800BD61F, 0x800BD63A, intensity);
    mode = r_s8(0x800B53B2);
    if (mode >= 10) {
        w_u8(frame.address, 49);
        w_u8(frame.address + 1, mode + 38);
    } else {
        w_u8(frame.address, mode + 48);
    }
    gtmain_text_flags(0);
    color = gtmain_menu_gray(intensity >> 1);
    gtmain_text_color(color);
    gtmain_text_font(2);
    width = gtmain_text_width(2, frame.address);
    centered = (uint32)x - ((uint32)(width >> 1) - 160);
    gtmain_font_text_draw(ordering, centered, (uint32)y + 150, frame.address);
    if (r_s8(0x80091B41)) {
        color = gtmain_menu_palette_color(0, intensity);
        if (r_s8(0x800B53B2) >= 3) {
            gtmain_packet_triangle_left(ordering, (uint32)x + 138, (uint32)y + 158, color);
        }
        mode = r_s8(0x800B53B2);
        maximum = r_s8(0x800B53B3);
        if (mode < maximum) {
            result = gtmain_packet_triangle_right(ordering, (uint32)x + 182, (uint32)y + 158, color);
        }
    }
    gt_local_stack_pop(frame);
    return result;
}

sint32 sub_8004A1F8(uint32 controls)
{
    sint32 result;

    FUNCTION_MARKER(0x8004A1F8, "GTMAIN.EXE");
    result = gtmain_menu_name_edit(0x80092F44, controls);
    if (result == -2) {
        return -2;
    }
    if (result) {
        return -1;
    }
    w_u8(0x800B53B4, 1);
    return 0;
}
