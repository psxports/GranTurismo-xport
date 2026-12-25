#include "batch.h"

uint32 sub_80019068(uint32 state, uint32 event)
{
    sint32 countdown;
    FUNCTION_MARKER(0x80019068, "GTMENU.EXE");
    if (r_u32(event) != 3) return 3;
    countdown = r_s16(state);
    if (countdown) w_u16(state, countdown - 1);
    sub_80018FF8(state, r_u32(event + 4));
    return gtmenu_scene_draw(r_u32(event + 4));
}

void sub_80019808(uint32 state, uint32 event)
{
    uint32 kind;
    sint32 countdown;
    FUNCTION_MARKER(0x80019808, "GTMENU.EXE");
    kind = r_u32(event);
    if (kind != 24 && kind != 26) return;
    countdown = r_s16(state);
    if (countdown) return;
    sub_80019464(state, event, r_u32(event + 4));
}

void sub_80019854(void)
{
    uint32 name, index, candidate, state;
    FUNCTION_MARKER(0x80019854, "GTMENU.EXE");
    name = r_u32(0x800A7A5C);
    if (!name) return;
    for (index = 0; index < 10; ++index) {
        candidate = r_u32(0x80058414 + index * 4);
        if (!sub_80045754(name, candidate)) break;
    }
    state = r_u32(0x80081F74);
    w_u16(state + 10, index);
}

uint32 sub_80019924_gtmenu(uint32 event)
{
    uint32 kind, state, buttons;
    sint32 countdown;
    FUNCTION_MARKER(0x80019924, "GTMENU.EXE");
    kind = r_u32(event);
    if (kind == 3) {
        state = r_u32(0x80081F74);
        countdown = r_s16(state);
        if (countdown) w_u16(state, countdown - 1);
        return gtmenu_scene_draw(r_u32(event + 4));
    }
    if (kind != 24) return 24;
    buttons = r_u32(event + 12);
    if (buttons & 0x9000) {
        gtmenu_sound_effect(3);
        return sub_80019C18();
    }
    buttons = r_u32(event + 12) & 0x6000;
    if (!buttons) return 0;
    gtmenu_sound_effect(5);
    sub_80019854();
    return sub_80019B34();
}

uint32 sub_80019AC4(void)
{
    uint32 previous, state;
    FUNCTION_MARKER(0x80019AC4, "GTMENU.EXE");
    sub_8001A8B8(0);
    gtmenu_secondary_input_enable(0);
    previous = r_u16(0x800A77C4);
    w_u32(0x800A77B4, 0x80019924);
    w_u16(0x800A77C4, 662);
    w_u16(0x800A77C0, previous);
    sub_8001BD48(0x80053D34);
    state = r_u32(0x80081F74);
    w_u16(state, 4);
    return 4;
}

uint32 sub_80019B34(void)
{
    uint32 state, option, first_record, second_record;
    sint32 first, second, course;
    FUNCTION_MARKER(0x80019B34, "GTMENU.EXE");
    state = r_u32(0x80081F74);
    first = r_s16(state + 16);
    option = r_u8(state + 12);
    w_u8(state + (uint32)first * 96 + 545, option);
    state = r_u32(0x80081F74);
    second = r_s16(state + 18);
    option = r_u8(state + 14);
    w_u8(state + (uint32)second * 96 + 11625, option);
    state = r_u32(0x80081F74);
    first = r_s16(state + 16);
    second = r_s16(state + 18);
    first_record = state + (uint32)first * 96 + 452;
    second_record = state + (uint32)second * 96 + 11532;
    course = r_s16(state + 10);
    gtmenu_race_request(2, 0, first_record, second_record, course);
    gtmenu_progress_selection_set(5);
    w_u32(0x80056C58, r_u32(0x80056C58) | 0x80000002);
    return sub_80019A7C();
}

uint32 sub_80019C18(void)
{
    uint32 callback, previous;
    FUNCTION_MARKER(0x80019C18, "GTMENU.EXE");
    sub_80019A7C();
    sub_8001A8B8(0);
    gtmenu_secondary_input_enable(0);
    callback = r_u32(0x80081F78);
    previous = r_u16(0x800A77C4);
    w_u16(0x800A77C4, 12);
    w_u32(0x800A77B4, callback);
    w_u16(0x800A77C0, previous);
    return sub_8001BD48(0x80053D44);
}

sint32 sub_80045754(uint32 first, uint32 second)
{
    uint32 left, right;
    sint32 signed_left, signed_right;
    FUNCTION_MARKER(0x80045754, "GTMENU.EXE");
    for (;;) {
        left = r_u8(first++);
        right = r_u8(second++);
        if (left - 97 < 26) left -= 32;
        if (right - 97 < 26) right -= 32;
        signed_left = (sint8)left;
        signed_right = (sint8)right;
        if (signed_left != signed_right) return signed_left - signed_right;
        if (!signed_left) return 0;
    }
}
