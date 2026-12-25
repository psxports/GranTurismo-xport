#include "batch.h"

sint32 gtmain_native_replay_menu_initialize(void)
{
    gtmain_menu_selector_reset(0x80093650);
    /* retain original indices and hints while omitting card-file renaming */
    w_u8(0x80093630, (r_u8(0x80093630) & 0x80) | 0x48);
    gtmain_menu_asset_activate(6);
    return 0;
}

static void gt_native_replay_menu_sound(uint32 gtos, sint32 effect)
{
    if (gtos) sub_8001409C(effect);
    else gtmain_menu_sound(effect);
}

static sint32 gt_native_replay_menu_tick(uint32 gtos)
{
    uint32 input = r_u32(gtos ? 0x80078588 : 0x800BDD08);
    uint32 selector = gtos ? 0x8004E7CC : 0x80093650;
    sint32 previous, selected, result;

    if (gtos) sub_80017C1C();
    else gtmain_menu_stream_check();
    if (!r_s8(input)) return 0;
    (gtos ? sub_800148C8 : gtmain_menu_caption_enable)();
    previous = r_s8(selector + 1);
    if (previous == 1) {
        previous = 0;
        w_u8(selector + 1, previous);
    }
    selected = (gtos ? sub_80022AE4 : gtmain_menu_selector_input)(selector, input + 2);
    /* the shared selector blocks confirmation but does not skip hidden rows */
    if (r_s8(selector + 1) == 1) w_u8(selector + 1, previous == 0 ? 2 : 0);
    switch (selected) {
    case -2:
    case 4:
        gt_native_replay_menu_sound(gtos, 2);
        return 1;
    case -1:
    case 1:
        return 0;
    case 0:
        gt_native_replay_menu_sound(gtos, 4);
        result = gtos ? gtos_native_replay_load() : gtmain_native_replay_load();
        if (result != 1) {
            gt_native_replay_menu_sound(gtos, 6);
            return 0;
        }
        gt_native_replay_menu_sound(gtos, 5);
        (gtos ? sub_80013C00 : gtmain_menu_push)(gtos ? 0x8004E964 : 0x80092F54);
        return 3;
    case 2:
        gt_native_replay_menu_sound(gtos, 4);
        result = gtmain_native_replay_delete();
        gt_native_replay_menu_sound(gtos, result == 1 ? 5 : 6);
        return 0;
    case 3:
        gt_native_replay_menu_sound(gtos, 4);
        /* the original in-memory list initializes its own record workspace */
        (gtos ? sub_80013C00 : gtmain_menu_push)(gtos ? 0x8004ED94 : 0x80093BEC);
        return 3;
    default:
        gt_native_replay_menu_sound(gtos, 4);
        (gtos ? sub_80013C00 : gtmain_menu_push)(gtos ? 0x8004DD44 : 0x80092170);
        return 3;
    }
}

sint32 gtmain_native_replay_menu_tick(void)
{
    return gt_native_replay_menu_tick(0);
}

sint32 gtos_native_replay_menu_tick(void)
{
    return gt_native_replay_menu_tick(1);
}

sint32 gtos_native_replay_menu_initialize(void)
{
    sub_8001E0DC();
    /* preserve the original indices while hiding card-file renaming */
    w_u8(0x8004E7AC, (r_u8(0x8004E7AC) & 0x80) | 0x48);
    return 0;
}

sint32 gtmain_native_replay_delete(void)
{
    return gt_native_save_payload(GT_NATIVE_SAVE_REPLAY, 0, 0);
}

static sint32 gt_native_replay_read(uint32 gtos, uint32 ghost,
    uint32 exec_mode, uint32 course, uint32 run_mode)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 data, bytes, first, second;
    sint32 result;

    if (ghost) {
        /* the original request stores bytes; its consumer sign-extends exec mode */
        exec_mode = (exec_mode & 0x7F) - (exec_mode & 0x80);
        course &= 0xFF;
        run_mode &= 0xFF;
    }
    if (gtos) frame = gtos_local_stack_push(18100, 0x80017764);
    else frame = gtmain_reserved_stack_push(18100, 0x80040598);
    result = gt_native_load_payload(GT_NATIVE_SAVE_REPLAY,
        psx_addr(frame.address, 18100), 18100);
    if (result > 0) {
        data = frame.address + 12;
        if (result < 864 || r_u32(frame.address) != 0x314C5052 ||
            r_u32(frame.address + 4) != (uint32)result - 12) result = -1;
        else {
            bytes = result - 12;
            first = gtmain_race_record_size(data);
            if (first > 0x2354 || first > bytes) result = -1;
            else {
                second = 0;
                if (r_u8(data + 0x331) == 2) {
                    if (bytes - first < 852) result = -1;
                    else {
                        second = gtmain_race_record_size(data + first);
                        if (second > 0x2354 || second > bytes - first) result = -1;
                    }
                }
                if (result > 0 && (first + second != bytes ||
                    gtmain_data_checksum(data, bytes) != r_u32(frame.address + 8))) result = -1;
                if (result > 0 && ghost && (r_u8(data + 0x330) != exec_mode ||
                    r_u8(data + 0x331) != run_mode ||
                    r_u8(data + 0x194) != course)) result = -1;
                if (result > 0) {
                    if (gtos) {
                        if (ghost) sub_80010E38(data);
                        else sub_80010E78(data);
                    } else {
                        if (ghost) gtmain_race_record_publish(data);
                        else gtmain_race_records_import(data);
                    }
                    result = 1;
                }
            }
        }
    }
    if (gtos) gtos_local_stack_pop(frame);
    else gt_local_stack_pop(frame);
    return result;
}

static sint32 gt_native_replay_save(uint32 gtos)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 bytes, checksum;
    uint32 first_record = gtos ? 0x80081880 : 0x800CB8E0;
    sint32 result;

    /* each original destination record is exactly 0x2354 bytes */
    if (gtmain_race_record_size(first_record) > 0x2354) return -1;
    if (r_u8(first_record + 0x331) == 2 &&
        gtmain_race_record_size(first_record + 0x2354) > 0x2354) return -1;
    if (gtos) {
        bytes = sub_80010D88();
        frame = gtos_local_stack_push(bytes + 12, 0x80017A70);
        sub_80010EE8(frame.address + 12);
    } else {
        bytes = gtmain_race_records_size();
        frame = gtmain_reserved_stack_push(bytes + 12, 0x800408A4);
        gtmain_race_records_export(frame.address + 12);
    }
    checksum = gtmain_data_checksum(frame.address + 12, bytes);
    w_u32(frame.address, 0x314C5052);
    w_u32(frame.address + 4, bytes);
    w_u32(frame.address + 8, checksum);
    result = gt_native_save_payload(GT_NATIVE_SAVE_REPLAY,
        psx_addr(frame.address, bytes + 12), bytes + 12);
    if (gtos) gtos_local_stack_pop(frame);
    else gt_local_stack_pop(frame);
    return result;
}

sint32 gtmain_native_replay_save(void)
{
    return gt_native_replay_save(0);
}

sint32 gtmain_native_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode)
{
    return gt_native_replay_read(0, 1, exec_mode, course, run_mode);
}

sint32 gtmain_native_replay_load(void)
{
    return gt_native_replay_read(0, 0, 0, 0, 0);
}

sint32 gtos_native_replay_save(void)
{
    return gt_native_replay_save(1);
}

sint32 gtos_native_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode)
{
    return gt_native_replay_read(1, 1, exec_mode, course, run_mode);
}

sint32 gtos_native_replay_load(void)
{
    return gt_native_replay_read(1, 0, 0, 0, 0);
}
