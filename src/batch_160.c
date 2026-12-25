#include "batch.h"
#include <stdio.h>

uint32 sub_800477E0(uint32 owner)
{
    uint32 record = owner + 512, list = owner + 0x4000, cursor = list;
    uint32 used = 0, index, flags, table, car, name_bytes;
    sint32 check, state;
    FUNCTION_MARKER(0x800477E0, "GTMAIN.EXE");
    w_u8(0x800B538D, 0);
    w_u8(0x800B538E, 0);
    w_u32(0x800B5388, owner + 0x43E0);
    w_u32(0x800B5380, record);
    w_u32(0x800B5384, list);
    printf((const char *)psx_addr(0x8008DA1C, 23), (unsigned int)14436);
    printf((const char *)psx_addr(0x8008DA34, 25), (unsigned int)record);
    printf((const char *)psx_addr(0x8008DA50, 44), (unsigned int)list, 8, 120);
    flags = r_u32(0x800B5388);
    printf((const char *)psx_addr(0x8008DA7C, 26), (unsigned int)flags);
    for (index = 0; index < 120; ++index, record += 116) {
        if (!r_s16(record + 114)) continue;
        car = r_u16(record + 18);
        name_bytes = gtmain_string_length(record) + 1;
        printf((const char *)psx_addr(0x8008DA98, 51), (int)index, (int)car,
            (const char *)psx_addr(record, name_bytes));
        w_u8(cursor, 8);
        table = r_u32(0x800B5384);
        w_u32(table + used * 8 + 4, index);
        check = gtmain_menu_parts_check(record + 18);
        if (check == -1) {
            printf((const char *)psx_addr(0x8008DAE4, 27));
            state = -1;
        } else if (check) {
            printf((const char *)psx_addr(0x8008DB00, 30));
            state = -2;
        } else {
            printf((const char *)psx_addr(0x8008DACC, 23));
            state = 0;
        }
        flags = r_u32(0x800B5388);
        cursor += 8;
        w_u8(flags + used, state);
        ++used;
    }
    w_u8(list + used * 8, 8);
    flags = r_u32(0x800B5388);
    table = r_u32(0x800B5384);
    w_u32(table + used * 8 + 4, 0xFFFFFFFE);
    w_u8(flags + used, 2);
    ++used;
    w_u8(0x80092E9C, used);
    w_u8(0x80092E9E, used < 5 ? used : 4);
    w_u32(0x80092EA0, list);
    gtmain_menu_selector_reset(0x80092E9C);
    return 4;
}

uint32 sub_80047CA0(uint32 owner)
{
    uint32 record = owner + 512, list = owner + 0x4000, cursor = list;
    uint32 used = 0, index, flags, table, car, name_bytes, selected;
    sint32 first_empty = -1;
    FUNCTION_MARKER(0x80047CA0, "GTMAIN.EXE");
    w_u8(0x800B538D, 0);
    w_u8(0x800B538E, 0);
    w_u32(0x800B5388, owner + 0x43E0);
    w_u32(0x800B5380, record);
    w_u32(0x800B5384, list);
    printf((const char *)psx_addr(0x8008DB2C, 21), (unsigned int)14436);
    printf((const char *)psx_addr(0x8008DB44, 23), (unsigned int)record);
    printf((const char *)psx_addr(0x8008DB5C, 23), (unsigned int)list);
    flags = r_u32(0x800B5388);
    printf((const char *)psx_addr(0x8008DB74, 24), (unsigned int)flags);
    for (index = 0; index < 120; ++index, record += 116) {
        if (r_s16(record + 114)) {
            car = r_u16(record + 18);
            name_bytes = gtmain_string_length(record) + 1;
            printf((const char *)psx_addr(0x8008DB8C, 32), (int)index, (int)car,
                (const char *)psx_addr(record, name_bytes));
            w_u8(cursor, 8);
            cursor += 8;
            flags = r_u32(0x800B5388);
            table = r_u32(0x800B5384);
            w_u32(table + used * 8 + 4, index);
            w_u8(flags + used, 1);
            ++used;
        } else if (first_empty < 0) {
            first_empty = index;
        }
    }
    w_u8(0x800B538C, 0);
    selected = used;
    if (first_empty >= 0) {
        w_u16(0x800B537C, selected);
        printf((const char *)psx_addr(0x8008DBAC, 18), (int)first_empty);
        ++used;
        w_u8(list + selected * 8, 8);
        table = r_u32(0x800B5384);
        flags = r_u32(0x800B5388);
        w_u32(table + selected * 8 + 4, first_empty);
        w_u8(flags + selected, 3);
        w_u8(0x800B538C, 1);
    } else {
        w_u16(0x800B537C, 0xFFFF);
    }
    w_u8(list + used * 8, 8);
    flags = r_u32(0x800B5388);
    table = r_u32(0x800B5384);
    w_u32(table + used * 8 + 4, 0xFFFFFFFE);
    w_u8(flags + used, 2);
    ++used;
    w_u8(0x80092E9C, used);
    w_u8(0x80092E9E, used < 5 ? used : 4);
    w_u32(0x80092EA0, list);
    gtmain_menu_selector_reset(0x80092E9C);
    w_u8(0x80092E9D, selected);
    return gtmain_menu_state_capture(0x80092E9C);
}
