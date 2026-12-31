#include "batch.h"

sint32 sub_80020148(uint32 input)
{
    uint16 first_buttons;
    uint16 repeat_buttons;
    sint32 previous;
    sint32 selected = -1;
    sint32 result = -1;
    uint32 buttons;
    uint32 table;
    sint32 kind;
    FUNCTION_MARKER(0x80020148, "GTOS.EXE");
    first_buttons = r_u16(input + 4u);
    repeat_buttons = r_u16(input + 8u);
    previous = r_s8(0x8004E841u);
    buttons = first_buttons | repeat_buttons;
    if (buttons & 0x100u) {
        sub_8001409C(0u);
        gtmain_menu_list_select(0x8004E840u, previous - 10);
    } else if (buttons & 0x200u) {
        sub_8001409C(0u);
        gtmain_menu_list_select(0x8004E840u, previous + 10);
    } else {
        selected = sub_80022AE4(0x8004E840u, input);
    }
    if (selected == -2) {
        return -2;
    }
    if (selected == -1) {
        return result;
    }
    table = r_u32(0x800762F8u);
    kind = r_s8(table + (uint32)selected);
    if (kind == 0) {
        table = r_u32(0x800762F4u);
        result = r_s32(table + ((uint32)selected << 3u) + 4u);
    } else if (kind == 2) {
        result = 120;
    } else {
        sub_8001409C(6u);
    }
    printf((const char *)psx_addr(0x8004C3B4u, 11u), result);
    return result;
}
