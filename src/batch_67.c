#include "batch.h"
#include <stdio.h>

uint32 sub_8004A364(uint32 archive, uint32 bytes, uint32 name, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f)
{
    uint32 table, cursor, record, first_field, second_field, third_field;
    uint32 field_30, field_31, field_34, field_2e, field_2f, field_38;
    uint32 first, current, next, result, used;
    sint32 blocks, remaining;
    FUNCTION_MARKER(0x8004A364, "GTMAIN.EXE");
    table = archive + 512;
    blocks = (sint32)((bytes + 127) & ~127u) / 128;
    cursor = r_u8(table);
    while (index < (sint32)cursor) {
        record = table + (cursor - 1) * 52;
        first_field = r_u16(record + 40);
        second_field = r_u16(record + 42);
        third_field = r_u16(record + 44);
        field_30 = r_u8(record + 48);
        field_31 = r_u8(record + 49);
        field_34 = r_u32(record + 52);
        field_2e = r_u8(record + 46);
        field_2f = r_u8(record + 47);
        field_38 = r_u32(record + 56);
        gtmain_menu_entry_set(archive, cursor, first_field, second_field, table + cursor * 52 - 44,
            third_field, field_30, field_31, field_34, field_2e, field_2f, field_38);
        --cursor;
    }
    first = sub_8004A260(archive, 0);
    current = first;
    for (remaining = blocks; remaining > 0; --remaining) {
        next = sub_8004A260(archive, (sint32)(current + 1));
        printf((const char *)psx_addr(0x8008DCCC, 15), (sint32)next);
        w_u16(table + current * 2 + 3336, remaining == 1 ? 0xFFFF : next);
        current = next;
    }
    gtmain_menu_entry_set(archive, index, first, blocks, name, third, mode_30, mode_31,
        value_34, mode_2e, mode_2f, 0);
    cursor = r_u8(table);
    used = r_u16(table + 2);
    w_u8(table, cursor + 1);
    w_u16(table + 2, used + blocks);
    gtmain_race_records_export(archive + 6016);
    result = gtmain_data_checksum(archive + 6016, (uint32)blocks << 7);
    w_u32(table + (uint32)index * 52 + 56, result);
    return result;
}

uint32 sub_8004A5BC(uint32 archive, sint32 index)
{
    uint32 table, count, record, removed, link, current, following, last;
    uint32 first, second, third, field_30, field_31, field_34, field_2e, field_2f, field_38;
    uint32 result, used;
    sint32 next;
    FUNCTION_MARKER(0x8004A5BC, "GTMAIN.EXE");
    count = r_u8(archive + 512);
    if (index >= (sint32)count) return 0;
    table = archive + 512;
    record = table + (uint32)index * 52;
    first = r_u16(record + 40);
    removed = r_u16(record + 42);
    link = table + first * 2 + 3336;
    next = r_s16(link);
    w_u16(link, 1024);
    while (next != -1) {
        link = table + (uint32)next * 2 + 3336;
        next = r_s16(link);
        w_u16(link, 1024);
    }
    last = count - 1;
    current = index;
    following = current + 1;
    while ((sint32)current < (sint32)last) {
        record = table + following * 52;
        first = r_u16(record + 40);
        second = r_u16(record + 42);
        third = r_u16(record + 44);
        field_30 = r_u8(record + 48);
        field_31 = r_u8(record + 49);
        field_34 = r_u32(record + 52);
        field_2e = r_u8(record + 46);
        field_2f = r_u8(record + 47);
        field_38 = r_u32(record + 56);
        gtmain_menu_entry_set(archive, current, first, second, table + current * 52 + 60,
            third, field_30, field_31, field_34, field_2e, field_2f, field_38);
        current = following;
        ++following;
    }
    result = r_u8(table) - 1u;
    used = r_u16(table + 2);
    w_u8(table, result);
    w_u16(table + 2, used - removed);
    return result;
}

uint32 sub_8004A74C(uint32 archive, uint32 name, uint32 bytes, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f)
{
    FUNCTION_MARKER(0x8004A74C, "GTMAIN.EXE");
    sub_8004A5BC(archive, index);
    return sub_8004A364(archive, bytes, name, index, third, mode_31, mode_30, value_34, mode_2e, mode_2f);
}

uint32 sub_800135A0(uint32 archive, uint32 bytes, uint32 name, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f)
{
    uint32 table, cursor, record, first_field, second_field, third_field;
    uint32 field_30, field_31, field_34, field_2e, field_2f, field_38;
    uint32 first, current, next, result, used;
    sint32 blocks, remaining;
    FUNCTION_MARKER(0x800135A0, "GTOS.EXE");
    table = archive + 512;
    blocks = (sint32)((bytes + 127) & ~127u) / 128;
    cursor = r_u8(table);
    while (index < (sint32)cursor) {
        record = table + (cursor - 1) * 52;
        first_field = r_u16(record + 40);
        second_field = r_u16(record + 42);
        third_field = r_u16(record + 44);
        field_30 = r_u8(record + 48);
        field_31 = r_u8(record + 49);
        field_34 = r_u32(record + 52);
        field_2e = r_u8(record + 46);
        field_2f = r_u8(record + 47);
        field_38 = r_u32(record + 56);
        sub_800134E0(archive, cursor, first_field, second_field, table + cursor * 52 - 44,
            third_field, field_30, field_31, field_34, field_2e, field_2f, field_38);
        --cursor;
    }
    first = sub_8001349C(archive, 0);
    current = first;
    for (remaining = blocks; remaining > 0; --remaining) {
        next = sub_8001349C(archive, (sint32)(current + 1));
        printf((const char *)psx_addr(0x8004B858, 15), (sint32)next);
        w_u16(table + current * 2 + 3336, remaining == 1 ? 0xFFFF : next);
        current = next;
    }
    sub_800134E0(archive, index, first, blocks, name, third, mode_30, mode_31,
        value_34, mode_2e, mode_2f, 0);
    cursor = r_u8(table);
    used = r_u16(table + 2);
    w_u8(table, cursor + 1);
    w_u16(table + 2, used + blocks);
    sub_80010EE8(archive + 6016);
    result = gtend_data_checksum(archive + 6016, (uint32)blocks << 7);
    w_u32(table + (uint32)index * 52 + 56, result);
    return result;
}

uint32 sub_800137F8(uint32 archive, sint32 index)
{
    uint32 table, count, record, removed, link, current, following, last;
    uint32 first, second, third, field_30, field_31, field_34, field_2e, field_2f, field_38;
    uint32 result, used;
    sint32 next;
    FUNCTION_MARKER(0x800137F8, "GTOS.EXE");
    count = r_u8(archive + 512);
    if (index >= (sint32)count) return 0;
    table = archive + 512;
    record = table + (uint32)index * 52;
    first = r_u16(record + 40);
    removed = r_u16(record + 42);
    link = table + first * 2 + 3336;
    next = r_s16(link);
    w_u16(link, 1024);
    while (next != -1) {
        link = table + (uint32)next * 2 + 3336;
        next = r_s16(link);
        w_u16(link, 1024);
    }
    last = count - 1;
    current = index;
    following = current + 1;
    while ((sint32)current < (sint32)last) {
        record = table + following * 52;
        first = r_u16(record + 40);
        second = r_u16(record + 42);
        third = r_u16(record + 44);
        field_30 = r_u8(record + 48);
        field_31 = r_u8(record + 49);
        field_34 = r_u32(record + 52);
        field_2e = r_u8(record + 46);
        field_2f = r_u8(record + 47);
        field_38 = r_u32(record + 56);
        sub_800134E0(archive, current, first, second, table + current * 52 + 60,
            third, field_30, field_31, field_34, field_2e, field_2f, field_38);
        current = following;
        ++following;
    }
    result = r_u8(table) - 1u;
    used = r_u16(table + 2);
    w_u8(table, result);
    w_u16(table + 2, used - removed);
    return result;
}

uint32 sub_80013988(uint32 archive, uint32 name, uint32 bytes, sint32 index, uint16 third, uint8 mode_31, uint8 mode_30, uint32 value_34, uint8 mode_2e, uint8 mode_2f)
{
    FUNCTION_MARKER(0x80013988, "GTOS.EXE");
    sub_800137F8(archive, index);
    return sub_800135A0(archive, bytes, name, index, third, mode_31, mode_30, value_34, mode_2e, mode_2f);
}

