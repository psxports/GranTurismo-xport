#include "batch.h"

void sub_80019464(uint32 state, uint32 event, uint32 column)
{
    uint32 field, buttons, event_kind;
    sint32 kind, choice, selected, first, count, direction;
    FUNCTION_MARKER(0x80019464, "GTMENU.EXE");
    field = state + column * 2;
    kind = r_s16(field + 28);
    choice = r_s16(field + 2);
    event_kind = r_u32(event);
    switch (kind) {
    case 0:
        buttons = r_u32(event + 12);
        selected = r_s16(field + 16);
        direction = 0;
        if (buttons & 0x10) direction = -1;
        else if (r_u32(event + 12) & 0x40) direction = 1;
        if (direction) {
            selected += direction;
            first = r_s16(field + 6);
            count = r_s16(state + column * 11080 + 50);
            if (selected < 0 || selected >= count) {
                gtmenu_sound_effect(6);
                return;
            }
            gtmenu_sound_effect(0);
            w_u16(field + 16, selected);
            if (selected < first) first = selected;
            else if (selected >= first + 8) first = selected - 8;
            w_u16(field + 6, first);
            return;
        }
        buttons = r_u32(event + 12);
        if (buttons & 0x9000) {
            gtmenu_sound_effect(3);
            w_u16(field + 28, 4);
        } else if (buttons & 0x6000) {
            gtmenu_sound_effect(5);
            w_u16(field + 28, 2);
        }
        return;
    case 1:
    case 5:
        if (kind == 5 && column) return;
        buttons = r_u32(event + 12);
        direction = (buttons & 0x80) ? -1 : 0;
        if (buttons & 0x20) direction = 1;
        choice += direction;
        if (direction) {
            if ((uint32)choice >= 2) {
                gtmenu_sound_effect(6);
                return;
            }
            gtmenu_sound_effect(0);
            w_u16(field + 2, choice);
            return;
        }
        if (event_kind != 24) return;
        buttons = r_u32(event + 12);
        if (buttons & 0x9000) {
            gtmenu_sound_effect(3);
            w_u16(field + 28, 4);
            return;
        }
        if (kind == 1) buttons = r_u32(event + 12);
        if (!(buttons & 0x6000)) return;
        gtmenu_sound_effect(5);
        if (kind == 1) {
            w_u16(field + 28, choice ? 4 : 6);
        } else if (r_s16(field + 2)) {
            gtmenu_sound_effect(3);
            w_u16(field + 28, 4);
        } else {
            sub_80019AC4();
        }
        return;
    case 2:
        buttons = r_u32(event + 12);
        choice = r_s16(field + 12);
        direction = (buttons & 0x80) ? -1 : 0;
        if (buttons & 0x20) direction = 1;
        choice += direction;
        if (direction) {
            if ((uint32)choice >= 2) {
                gtmenu_sound_effect(6);
                return;
            }
            gtmenu_sound_effect(0);
            w_u16(field + 12, choice);
            return;
        }
        if (event_kind != 24) return;
        if (r_u32(event + 12) & 0x9000) {
            w_u16(field + 28, 0);
        } else if (r_u32(event + 12) & 0x6000) {
            gtmenu_sound_effect(5);
            w_u16(field + 28, 3);
            w_u16(field + 2, 0);
        }
        return;
    default:
        return;
    }
}

uint32 sub_800198D4(uint32 event)
{
    uint32 state;
    FUNCTION_MARKER(0x800198D4, "GTMENU.EXE");
    state = r_u32(0x80081F74);
    sub_80019808(state, event);
    state = r_u32(0x80081F74);
    sub_80019330(state);
    state = r_u32(0x80081F74);
    return sub_80019068(state, event);
}
