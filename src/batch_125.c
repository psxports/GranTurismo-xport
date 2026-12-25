#include "batch.h"
#include <string.h>

uint32 sub_80020688(void)
{
    uint32 action, status, page, sound, record, previous, callback;
    FUNCTION_MARKER(0x80020688, "GTMENU.EXE");
    action = r_u32(0x800A7A5C);
    if (!gtmain_string_compare(action, 0x800545D4)) {
        gtmenu_sound_effect(5);
        if (!gtmenu_used_sell_commit()) {
            sound = 6;
            goto play_sound;
        }
        page = 0x800545DC;
        sound = 10;
        goto confirmation_page;
    }
    if (!gtmain_string_compare(action, 0x800545E8)) {
        if (!r_s8(0x800588F0)) {
            status = gtmenu_model_purchase_commit();
            switch (status) {
            case 0: page = 0x800545F0; goto purchase_confirmation;
            case 1: page = 0x80054604; goto purchase_confirmation;
            case 2: page = 0x80054510; goto rejected_page;
            case 3: page = 0x8005460C; goto rejected_page;
            default: return 0;
            }
        }
        if (r_s8(0x800588F0) != 1) return 0;
        status = gtmenu_parts_purchase_commit();
        if (!status) {
            page = 0x8005461C;
            goto purchase_confirmation;
        }
        if (status == 1) {
            page = 0x80054604;
            goto purchase_confirmation;
        }
        goto parts_error;
    }
    if (!gtmain_string_compare(action, 0x80054674)) {
        status = gtmenu_parts_purchase_commit();
        if (status > 1) goto parts_error;
        gtmenu_sound_effect(5);
        w_u8(0x800588F2, 1);
        page = 0x8005467C;
        sound = 8;
        goto confirmation_page;
    }
    if (!gtmain_string_compare(action, 0x80054688)) {
        gtmenu_sound_effect(5);
        gtmenu_music_fade_in(5000);
        if (r_s8(0x800588F2)) {
            record = gtmenu_record_address(gtmenu_current_record_index());
            gtmenu_parts_baseline_update(record);
        }
        gtmenu_confirmation_restore();
        return 0;
    }
    if (!gtmain_string_compare(action, 0x8005468C)) {
        gtmenu_sound_effect(3);
        gtmenu_music_fade_in(5000);
        w_u8(0x800588F2, 0);
        gtmenu_confirmation_restore();
        return 0;
    }
    if (!gtmain_string_compare(action, 0x80054694)) {
        gtmenu_sound_effect(5);
        gtmenu_music_fade_in(5000);
        w_u8(0x800588F2, 0);
        gtmenu_current_record_set(gtmenu_record_count() - 1);
        page = 0x80054588;
        goto change_page;
    }
    if (!gtmain_string_compare(action, 0x800546A4)) {
        gtmenu_sound_effect(5);
        gtmenu_music_fade_in(5000);
        w_u8(0x800588F2, 1);
        record = gtmenu_record_address(gtmenu_current_record_index());
        gtmenu_selected_part_equip(record);
        page = 0x800546B4;
        goto change_page;
    }
    if (!gtmain_string_compare(action, 0x800546C0) ||
        !gtmain_string_compare(action, 0x800546C8)) {
        gtmenu_confirmation_cancel();
        return 0;
    }
    if (!gtmain_string_compare(action, 0x800546D0)) {
        gtmenu_confirmation_accept();
        return 0;
    }
    if (!gtmain_string_compare(action, 0x800546DC) ||
        !gtmain_string_compare(action, 0x800546E8) ||
        !gtmain_string_compare(action, 0x800546F4) ||
        !gtmain_string_compare(action, 0x80054700) ||
        !gtmain_string_compare(action, 0x8005470C) ||
        !gtmain_string_compare(action, 0x8005471C)) {
        gtmenu_confirmation_cancel();
        return 0;
    }
    if (!gtmain_string_compare(action, 0x8005472C) ||
        !strncmp((const char *)psx_addr(action, 6), (const char *)psx_addr(0x80054740, 6), 6) ||
        !gtmain_string_compare(action, 0x80054748)) {
        gtmenu_confirmation_accept();
        return 0;
    }
    if (!gtmain_string_compare(action, 0x80054754)) {
        gtmenu_sound_effect(5);
        callback = r_u32(0x8008E990);
        previous = r_u16(0x800A77C4);
        w_u32(0x800588E4, 0);
        w_u16(0x800A77C4, 3);
        w_u32(0x800A77B4, callback);
        w_u16(0x800A77C0, previous);
        sub_8001BD48(0x80054760);
        return 0;
    }
    if (r_s8(0x800588F1) == 14) return 0;
    sound = 6;
    goto play_sound;

parts_error:
    switch (status) {
    case 2: page = 0x80054510; break;
    case 4: page = 0x80054650; break;
    case 5: page = 0x8005465C; break;
    case 6: page = 0x80054668; break;
    case 7: page = 0x8005463C; break;
    case 8: page = 0x80054630; break;
    default: return 0;
    }
rejected_page:
    gtmenu_sound_effect(6);
    sub_8001BD48(page);
    return 0;

purchase_confirmation:
    gtmenu_sound_effect(5);
    sound = 8;
confirmation_page:
    sub_8001BD48(page);
    gtmenu_music_stop();
play_sound:
    gtmenu_sound_effect(sound);
    return 0;

change_page:
    previous = r_u16(0x800A77C4);
    w_u16(0x800A77C4, 658);
    w_u16(0x800A77C0, previous);
    sub_8001BD48(page);
    return 0;
}
