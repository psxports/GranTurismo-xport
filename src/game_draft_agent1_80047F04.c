#include "game_first2_registry.h"
#include "game_draft_registry.h"
#include "batch.h"
#include <stdio.h>

static void saved_entry_log(uint32 format, sint32 value)
{
    printf((const char *)psx_addr(format, gtmain_string_length(format) + 1), (int)value);
}

/* GTMAIN.EXE 80047F04 */
/* Original: GTMAIN.EXE:sub_80047F04. */ sint32 gtmain_menu_saved_entry_input(uint32 owner, uint32 input)
{
    return gt_settings_saved_entry_input(owner, input, 0x800B5380,
        0x80092E9C, 0x8008DB20, gtmain_menu_sound,
        gtmain_menu_selector_input, sub_80047CA0);
}

sint32 gt_settings_saved_entry_input(uint32 owner, uint32 input,
    uint32 state, uint32 selector, uint32 formats,
    uint32 (*sound)(sint32), sint32 (*select_input)(uint32, uint32),
    uint32 (*rebuild)(uint32))
{
    sint32 countdown = r_s8(state + 14);
    sint32 selected, current, kind;
    uint16 first_buttons, second_buttons;
    uint32 buttons;
    if (countdown > 0)
    {
        w_u8(state + 14, countdown - 1);
        if (countdown == 1)
        {
            selected = r_s8(selector + 1);
            saved_entry_log(formats + 0xA0, selected);
            selected = r_s8(selector + 1);
            gtmain_menu_saved_entry_delete(owner, selected);
            rebuild(owner);
            w_u8(state + 13, 1);
        }
        return -3;
    }
    w_u8(state + 13, 0);
    w_u8(state + 14, 0);
    if ((r_u16(input + 2) & 0x0C00) == 0x0C00) w_u8(state + 13, 1);
    first_buttons = r_u16(input + 4);
    second_buttons = r_u16(input + 8);
    current = r_s8(selector + 1);
    buttons = first_buttons | second_buttons;
    selected = -1;
    if (buttons & 0x0100)
    {
        sound(0);
        gtmain_menu_list_select(selector, current - 10);
    }
    else if (buttons & 0x0200)
    {
        sound(0);
        gtmain_menu_list_select(selector, current + 10);
    }
    else selected = select_input(selector, input);
    if (r_s8(state + 13))
    {
        if (selected == -2) return -2;
        if (selected == -1) return -3;
        kind = r_s8(r_u32(state + 8) + (uint32)selected);
        if (kind == 2) return 120;
        if (kind == 3) sound(6);
        else
        {
            w_u8(state + 14, 16);
            sound(1);
        }
        return -3;
    }
    if (selected == -2) return -2;
    if (selected == -1) return -1;
    kind = r_s8(r_u32(state + 8) + (uint32)selected);
    if (kind == 2) selected = 120;
    else selected = (sint32)r_u32(r_u32(state + 4) + 8 * (uint32)selected + 4);
    saved_entry_log(formats, selected);
    return selected;
}
