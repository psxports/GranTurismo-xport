#include "batch.h"
#include <stdio.h>

sint32 sub_80025010(sint32 button, sint32 action, uint32 mapping)
{
    uint32 offset;
    sint32 previous, result = 1;
    FUNCTION_MARKER(0x80025010, "GTOS.EXE");
    switch (button) {
    case 3: offset = 3; break;
    case 4: offset = 4; break;
    case 5: offset = 5; break;
    case 6: offset = 8; break;
    case 7: offset = 6; break;
    case 8: offset = 7; break;
    case 9: offset = 0; break;
    case 10: offset = 1; break;
    default: result = 0; break;
    }
    if (result) {
        previous = r_u8(mapping + offset);
        if (button == 3 || button == 4) previous = sub_80024660(previous);
        sub_80024F00(action, previous, mapping);
        if (button == 3 || button == 4) w_u8(mapping + offset, sub_8002460C(action));
        else w_u8(mapping + offset, action);
    }
    printf((const char *)psx_addr(0x8004C5A4, 13), button, action);
    return result;
}

sint32 sub_80025180(uint32 input)
{
    uint32 modifiers, buttons;
    sint32 action = 0;
    FUNCTION_MARKER(0x80025180, "GTOS.EXE");
    modifiers = r_u16(input + 2);
    buttons = r_u16(input + 4);
    if (modifiers & 8) {
        action = (buttons >> 2) & 4;
        if (buttons & 0x40) action = 6;
        if (buttons & 0x80) action = 7;
        if (buttons & 0x20) action = 5;
    } else {
        if (buttons & 0x80) action = -1;
        if (buttons & 0x20) action = -2;
        if (buttons & 0x1000) action = 12;
        if (buttons & 0x8000) action = 15;
        if (buttons & 0x4000) action = 14;
        if (buttons & 0x2000) action = 13;
        if (buttons & 0x400) action = 10;
        if (buttons & 0x100) action = 8;
        if (buttons & 0x800) action = 11;
        if (buttons & 0x200) action = 9;
    }
    return action;
}

void sub_8002524C(sint32 row, uint32 input, uint32 player, uint32 settings)
{
    uint32 variant;
    sint32 action, result;
    FUNCTION_MARKER(0x8002524C, "GTOS.EXE");
    variant = r_u8(0x8007633C + player);
    if (!row) return;
    action = sub_80025180(input);
    if (row == 1) {
        if ((uint32)action - 13 < 2) {
            sub_800246B4(settings, variant);
            sub_8001409C(5);
        }
        return;
    }
    if (!variant) {
        if (action <= 0) return;
        result = sub_80024854(row, action, settings + 1);
    } else if (variant == 1) {
        if (!action) return;
        if (action < 0) {
            if (sub_8002499C(row, action, settings + 26)) sub_8001409C(5);
            return;
        }
        result = sub_80024D30(row, action, settings + 26);
    } else if (variant == 2) {
        if (!action) return;
        if (action < 0) {
            if (sub_80024EB8(row, action, settings + 10)) sub_8001409C(5);
            return;
        }
        result = sub_80025010(row, action, settings + 10);
    } else return;
    sub_8001409C(result ? 5 : 6);
}
