#include "batch.h"

uint32 sub_800472C8(uint32 ordering, sint32 x, sint32 y, sint32 state)
{
    uint32 text;
    sint32 width;
    FUNCTION_MARKER(0x800472C8, "GTMAIN.EXE");
    switch (state) {
    case -2: text = 0x800BD546; break;
    case -1: text = 0x800BD521; break;
    case 0: text = 0x800BD562; break;
    case 1:
        text = r_s8(0x800B538D) ? 0x800BD5AB : 0x800BD576;
        break;
    case 2: text = 0x800BD585; break;
    default:
        text = r_s8(0x800B538D) ? 0x800921D4 : 0x800BD58D;
        break;
    }
    width = gtmain_menu_caption_width(text);
    return gtmain_menu_caption_plain_draw(ordering,
        (uint32)x - (uint32)(width >> 1), (uint32)y - 2, text);
}

void sub_80047B24(uint32 ordering, sint32 x, sint32 y, uint32 carried_argument, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 row = 0, selected, names, resources, brightness, entry;
    sint32 key, state, row_x, row_y;
    FUNCTION_MARKER(0x80047B24, "GTMAIN.EXE");
    frame = gt_local_stack_push(152, 0x80047B24);
    gtmain_menu_descriptor_draw(ordering, 0x80092E9C,
        (uint32)x + 160, (uint32)y + 59, intensity, 1,
        psx_addr(frame.address, 152), 152);
    gtmain_text_flags(2);
    for (;;) {
        key = r_s8(frame.address + 2 + row);
        if (key < 0) break;
        selected = 0;
        if (key == r_s8(0x80092E9D)) {
            selected = 1;
            gtmain_text_flags(2);
            gtmain_text_font(2);
            gtmain_text_color(gtmain_menu_gray(intensity >> 1));
            key = r_s8(frame.address + 2 + row);
            names = r_u32(0x800B5388);
            state = r_s8(names + (uint32)key);
            sub_800472C8(ordering, (uint32)x + 160, (uint32)y + 192, state);
        }
        row_x = r_s16(frame.address + 50 + row * 2);
        key = r_s8(frame.address + 2 + row);
        resources = r_u32(0x800B5384);
        row_y = r_s16(frame.address + 98 + row * 2);
        brightness = r_u8(frame.address + 26 + row);
        entry = r_u32(resources + (uint32)key * 8 + 4);
        key = r_s8(frame.address + 2 + row);
        names = r_u32(0x800B5388);
        state = r_s8(names + (uint32)key);
        ++row;
        sub_800473D4(ordering, row_x, row_y, brightness, entry, state, selected, 0);
    }
    gt_local_stack_pop(frame);
}
