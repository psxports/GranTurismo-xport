#include "batch.h"

/* shared settings-list algorithm with explicit image storage and parts check */
uint32 gt_settings_roster_build(uint32 owner, uint32 state, uint32 selector,
    uint32 formats, sint32 (*check)(uint32))
{
    uint32 record = owner + 512, rows = owner + 0x4000;
    uint32 cursor = rows, count = 0, flag_address, row_address, offset;
    sint32 index, available, flag;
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
    printf((const char *)psx_addr(formats + 0x34,
        gtmain_string_length(formats + 0x34) + 1), rows, 8, 120);
    flag_address = r_u32(state + 8);
    printf((const char *)psx_addr(formats + 0x60,
        gtmain_string_length(formats + 0x60) + 1), flag_address);

    for (index = 0; index < 120; ++index) {
        if (r_s16(record + 114)) {
            car = r_u16(record + 18);
            printf((const char *)psx_addr(formats + 0x7C,
                gtmain_string_length(formats + 0x7C) + 1), index, car,
                (const char *)psx_addr(record, gtmain_string_length(record) + 1));
            w_u8(cursor, 8);
            w_u32(r_u32(state + 4) + (count << 3) + 4, index);
            available = check(record + 18);
            if (available == -1) {
                printf((const char *)psx_addr(formats + 0xC8,
                    gtmain_string_length(formats + 0xC8) + 1));
                flag = -1;
            } else if (available) {
                printf((const char *)psx_addr(formats + 0xE4,
                    gtmain_string_length(formats + 0xE4) + 1));
                flag = -2;
            } else {
                printf((const char *)psx_addr(formats + 0xB0,
                    gtmain_string_length(formats + 0xB0) + 1));
                flag = 0;
            }
            flag_address = r_u32(state + 8) + count;
            cursor += 8;
            ++count;
            w_u8(flag_address, flag);
        }
        record += 116;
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
    return 4;
}

uint32 sub_8001FF38(uint32 owner)
{
    FUNCTION_MARKER(0x8001FF38, "GTOS.EXE");
    return gt_settings_roster_build(owner, 0x800762F0, 0x8004E840,
        0x8004C2B0, sub_8002865C);
}
