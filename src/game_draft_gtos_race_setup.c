#include "batch.h"
#include <stdio.h>

void sub_80012EEC(void)
{
    uint32 mode, level, track_name, category, selected, first_index, name, name_bytes;
    uint32 first_color, second_color, first_gear, second_gear;
    sint32 track, first_car, second_car, first_transmission, second_transmission;
    FUNCTION_MARKER(0x80012EEC, "GTOS.EXE");
    mode = r_u8(0x800787D1);
    level = r_u8(0x800787D2);
    w_u8(0x80081795, mode);
    w_u8(0x80081799, level);
    track = r_s8(0x800787DD);
    track_name = r_u32(((sint8)mode == 6 ? 0x8004DBA0 : 0x8004DB7C) + (uint32)track * 4);
    w_u8(0x80081798, sub_8002BBA0(track_name));
    category = (uint32)r_s8(0x800787D3);
    selected = (uint32)r_s8(0x800787D5);
    first_car = sub_80012590(category, selected);
    category = (uint32)r_s8(0x800787D4);
    selected = (uint32)r_s8(0x800787D6);
    w_u16(0x8008179A, first_car);
    second_car = sub_80012590(category, selected);
    first_index = r_u16(0x8008179A);
    w_u16(0x800817A0, second_car);
    name = sub_8002BC10(first_index);
    name_bytes = r_u8(name - 1);
    printf("1p machine <%s>\n", (const char *)psx_addr(name, name_bytes));
    first_color = r_u8(0x800787DB);
    second_color = r_u8(0x800787DC);
    first_gear = r_u8(0x800787D7);
    second_gear = r_u8(0x800787D8);
    w_u8(0x8008179E, first_color);
    first_transmission = r_s8(0x800787D9);
    w_u8(0x800817A4, second_color);
    second_transmission = r_s8(0x800787DA);
    w_u8(0x8008179C, first_gear);
    w_u8(0x800817A2, second_gear);
    w_u8(0x8008179F, first_transmission != 0);
    w_u8(0x800817A5, second_transmission != 0);
}
