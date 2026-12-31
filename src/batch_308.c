#include "batch.h"

/* shared logical settings-save list with explicit image storage */
uint32 gt_settings_save_roster_build(uint32 owner, uint32 state,
    uint32 selector, uint32 formats)
{
    uint32 record = owner + 512, rows = owner + 0x4000;
    uint32 cursor = rows, count = 0, selected, offset, row_address, flag_address;
    sint32 first_empty = -1, index;
    uint16 car;

    w_u8(state + 13, 0);
    w_u8(state + 14, 0);
    w_u32(state + 8, owner + 0x43E0);
    w_u32(state, record);
    w_u32(state + 4, rows);
    printf((const char *)psx_addr(formats, gtmain_string_length(formats) + 1),
        (uint32)0x3864);
    printf((const char *)psx_addr(formats + 0x18,
        gtmain_string_length(formats + 0x18) + 1), record);
    printf((const char *)psx_addr(formats + 0x30,
        gtmain_string_length(formats + 0x30) + 1), rows);
    flag_address = r_u32(state + 8);
    printf((const char *)psx_addr(formats + 0x48,
        gtmain_string_length(formats + 0x48) + 1), flag_address);

    for (index = 0; index < 120; ++index) {
        if (r_s16(record + 114)) {
            car = r_u16(record + 18);
            printf((const char *)psx_addr(formats + 0x60,
                gtmain_string_length(formats + 0x60) + 1), index, car,
                (const char *)psx_addr(record, gtmain_string_length(record) + 1));
            w_u8(cursor, 8);
            cursor += 8;
            offset = count << 3;
            flag_address = r_u32(state + 8);
            row_address = r_u32(state + 4);
            flag_address += count;
            ++count;
            w_u32(row_address + offset + 4, index);
            w_u8(flag_address, 1);
        } else if (first_empty < 0) {
            first_empty = index;
        }
        record += 116;
    }
    w_u8(state + 12, 0);
    selected = count;
    if (first_empty >= 0) {
        w_u16(state - 4, selected);
        printf((const char *)psx_addr(formats + 0x80,
            gtmain_string_length(formats + 0x80) + 1), first_empty);
        count = selected + 1;
        offset = selected << 3;
        w_u8(rows + offset, 8);
        row_address = r_u32(state + 4);
        flag_address = r_u32(state + 8);
        w_u32(row_address + offset + 4, first_empty);
        w_u8(flag_address + selected, 3);
        w_u8(state + 12, 1);
    } else {
        w_u16(state - 4, 0xFFFF);
    }
    offset = count << 3;
    w_u8(rows + offset, 8);
    flag_address = r_u32(state + 8);
    row_address = r_u32(state + 4);
    flag_address += count;
    ++count;
    w_u32(row_address + offset + 4, 0xFFFFFFFE);
    w_u8(flag_address, 2);
    w_u8(selector, count);
    w_u8(selector + 2, count < 5 ? count : 4);
    w_u32(selector + 4, rows);
    gtmain_menu_selector_reset(selector);
    w_u8(selector + 1, selected);
    return gtmain_menu_state_capture(selector);
}

uint32 sub_800203F8(uint32 owner)
{
    FUNCTION_MARKER(0x800203F8, "GTOS.EXE");
    return gt_settings_save_roster_build(owner, 0x800762F0, 0x8004E840,
        0x8004C3C0);
}
