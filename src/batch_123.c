#include "batch.h"

uint32 sub_80019D18(void)
{
    uint32 previous;
    FUNCTION_MARKER(0x80019D18, "GTMENU.EXE");
    previous = r_u32(0x80081F7C);
    w_u8(0x80058449, 0);
    w_u32(0x800A77B4, previous);
    return previous;
}

uint32 sub_8001A488(uint32 event)
{
    uint32 owner, kind, buttons, value, count, page;
    sint32 selected;
    FUNCTION_MARKER(0x8001A488, "GTMENU.EXE");
    owner = r_u32(0x80058440);
    kind = r_u32(event);
    page = r_s16(owner + 10) / 30;
    if (kind != 24 && kind != 26) {
        if (kind == 3) return gtmenu_scene_draw(r_u32(event + 4));
        return kind < 25 ? 3 : 26;
    }
    buttons = r_u32(event + 12);
    if (buttons & 0xF0) {
        if (buttons & 0x10) {
            owner = r_u32(0x80058440);
            selected = r_s16(owner + 20);
            if (selected <= 0) return gtmenu_sound_effect(6);
            w_u16(owner + 20, selected - 1);
            return gtmenu_sound_effect(0);
        }
        buttons = r_u32(event + 12);
        if (buttons & 0x40) {
            owner = r_u32(0x80058440);
            count = r_u32(r_u32(owner + 16) + 8);
            selected = r_s16(owner + 20);
            if (selected >= (sint32)(count - 1)) return gtmenu_sound_effect(6);
            w_u16(owner + 20, selected + 1);
            return gtmenu_sound_effect(0);
        }
        buttons = r_u32(event + 12);
        if ((buttons & 0x80) && r_s8(0x8005844A) == 2) {
            gtmenu_sound_effect(0);
            return sub_80019D18();
        }
        return 2;
    }
    buttons = r_u32(event + 12);
    if (buttons & 0xA00) {
        owner = r_u32(0x80058440);
        value = r_u16(owner + 20) + page;
        w_u16(owner + 20, value);
        count = r_u32(r_u32(owner + 16) + 8);
        if ((sint32)(sint16)value < (sint32)count) return gtmenu_sound_effect(0);
        gtmenu_sound_effect(6);
        owner = r_u32(0x80058440);
        value = r_u16(r_u32(owner + 16) + 8) - 1;
        w_u16(owner + 20, value);
        return value;
    }
    buttons = r_u32(event + 12);
    if (buttons & 0x500) {
        owner = r_u32(0x80058440);
        value = r_u16(owner + 20) - page;
        w_u16(owner + 20, value);
        if ((sint16)value >= 0) return gtmenu_sound_effect(0);
        gtmenu_sound_effect(6);
        owner = r_u32(0x80058440);
        w_u16(owner + 20, 0);
        return owner;
    }
    buttons = r_u32(event + 12);
    if (buttons & 0x9000) {
        if (r_s8(0x8005844A) == 2) {
            gtmenu_sound_effect(3);
            sub_80019D18();
            value = gtmenu_page_back_target();
            gtmenu_page_transition_prepare(value);
            value = gtmenu_page_back_target();
            return sub_8001BD48(value);
        }
        gtmenu_sound_effect(3);
        return sub_80019D18();
    }
    value = r_u32(event + 12) & 0x6000;
    if (!value) return value;
    sub_80019D18();
    owner = r_u32(0x80058440);
    selected = r_s16(owner + 20);
    w_u16(0x8005844C, r_u16(owner + 20));
    return gtmenu_car_detail_open(selected);
}

void sub_8001A8B8(uint8 active)
{
    FUNCTION_MARKER(0x8001A8B8, "GTMENU.EXE");
    w_u8(0x80058449, active);
}
