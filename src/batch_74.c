#include "batch.h"
#include <stdio.h>





sint32 sub_80019E70(void)
{
    FUNCTION_MARKER(0x80019E70, "GTOS.EXE");
    sub_80019A3C();
    gtmain_menu_selector_reset(0x8004E0EC);
    return 0;
}

sint32 sub_80019EA8(sint32 previous)
{
    FUNCTION_MARKER(0x80019EA8, "GTOS.EXE");
    if (previous > 0 && previous < 3) sub_80019A3C();
    return -1;
}

sint32 sub_80019EA0(void)
{
    FUNCTION_MARKER(0x80019EA0, "GTOS.EXE");
    return sub_80019EA8(r_s8(0x800762E0));
}

sint32 sub_80022AE4(uint32 selector, uint32 input)
{
    uint8 previous;
    uint16 buttons;
    uint32 entry;
    sint32 selection;
    FUNCTION_MARKER(0x80022AE4, "GTOS.EXE");
    previous = r_u8(selector + 1);
    w_u8(selector + 12, previous);
    buttons = r_u16(input + 4);
    if (buttons & 0x9000) return -2;
    if (buttons & 0x6000) {
        entry = r_u32(selector + 4) + 8 * (uint32)(sint8)previous;
        if (!(r_u8(entry) & 0x40)) return (sint8)previous;
        sub_8001409C(6);
    }
    buttons = r_u16(input + 4);
    buttons |= r_u16(input + 8);
    selection = sub_80013FCC(buttons, (sint8)previous, r_s8(selector), 16, 64, 0,
        r_s8(selector + 11));
    w_u8(selector + 1, selection);
    return -1;
}

sint32 sub_80019EE0(void)
{
    uint32 state;
    sint32 selected;
    FUNCTION_MARKER(0x80019EE0, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_80019AB4();
    if (!r_s8(state)) return 0;
    selected = sub_80022AE4(0x8004E174, state + 2);
    if (selected == -2) {
        sub_8001409C(2);
        return 1;
    }
    if (selected == -1) return 0;
    sub_8001409C(4);
    w_u8(0x800787D2, selected);
    sub_80013C00(0x8004E374);
    return 3;
}

sint32 sub_8001A014(void)
{
    FUNCTION_MARKER(0x8001A014, "GTOS.EXE");
    gtmain_menu_selector_reset(0x8004E174);
    gtmain_menu_list_select(0x8004E174, 1);
    return 0;
}

sint32 sub_8001A050(void)
{
    FUNCTION_MARKER(0x8001A050, "GTOS.EXE");
    printf((const char *)psx_addr(0x8004C138, 14));
    sub_80019A3C();
    return 0;
}
