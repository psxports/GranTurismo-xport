#include "batch.h"

uint32 sub_80012190(void)
{
    uint32 packet, keys, value;
    FUNCTION_MARKER(0x80012190, "GTOS.EXE");
    packet = r_u32(0x80078588);
    sub_80017C1C();
    if (!r_s8(packet)) return 0;
    keys = r_u16(packet + 6);
    keys |= r_u16(packet + 10);
    if (keys & 0x6000) {
        sub_8001409C(4);
        sub_80013C00(0x8004DD44);
        return 3;
    }
    if (keys & 0x10) {
        sub_8001409C(0);
        value = r_u8(0x8004DA20) - 1;
        w_u8(0x8004DA20, value);
        if ((sint8)value <= 0) w_u8(0x8004DA20, 5);
    }
    if (keys & 0x40) {
        sub_8001409C(0);
        value = r_u8(0x8004DA20) + 1;
        w_u8(0x8004DA20, value);
        if ((sint8)value >= 6) w_u8(0x8004DA20, 1);
    }
    return 0;
}

uint32 sub_800123B4(void)
{
    FUNCTION_MARKER(0x800123B4, "GTOS.EXE");
    sub_80017B94(6);
    return 0;
}

sint32 sub_80012590(uint32 row, uint32 column)
{
    uint32 image;
    FUNCTION_MARKER(0x80012590, "GTOS.EXE");
    image = r_u32(0x8004DA78 + row * 16 + column * 4);
    return sub_8002BAC0(image);
}

sint32 sub_800125CC(uint32 row, uint32 column)
{
    FUNCTION_MARKER(0x800125CC, "GTOS.EXE");
    return r_s8(0x80078560 + row * 4 + column);
}

uint32 sub_80012718(void)
{
    uint32 value, result;
    sint32 index;
    FUNCTION_MARKER(0x80012718, "GTOS.EXE");
    value = r_u8(0x8004DA74) + 1;
    w_u8(0x8004DA74, value);
    if ((sint8)value >= 13) w_u8(0x8004DA74, 0);
    index = r_s8(0x8004DA74);
    result = r_u32(0x8004DB28 + (uint32)index * 4);
    w_u32(0x8004DB1C, result);
    return result;
}

uint32 sub_8001276C(void)
{
    uint32 result;
    FUNCTION_MARKER(0x8001276C, "GTOS.EXE");
    result = sub_80010FA0(0x8009777C, 0x8009E77C, 4096);
    w_u32(0x80075FE4, 0x8009777C);
    return result;
}

sint32 sub_8001349C(uint32 archive, sint32 index)
{
    uint32 cursor;
    FUNCTION_MARKER(0x8001349C, "GTOS.EXE");
    if (index >= 1024) return -1;
    cursor = archive + 512 + (uint32)index * 2;
    for (;;) {
        if (r_s16(cursor + 3336) == 1024) return index;
        ++index;
        cursor += 2;
        if (index >= 1024) return -1;
    }
}

uint32 sub_800134E0(uint32 archive, uint32 index, uint16 first, uint16 second, uint32 name, uint16 third, uint8 mode_30, uint8 mode_31, uint32 value_34, uint8 mode_2e, uint8 mode_2f, uint32 value_38)
{
    uint32 record;
    FUNCTION_MARKER(0x800134E0, "GTOS.EXE");
    record = archive + 512 + index * 52;
    w_u16(record + 40, first);
    w_u16(record + 42, second);
    w_u16(record + 44, third);
    w_u8(record + 48, mode_30);
    w_u8(record + 49, mode_31);
    w_u32(record + 52, value_34);
    w_u8(record + 46, mode_2e);
    w_u8(record + 47, mode_2f);
    w_u32(record + 56, value_38);
    return gtmain_string_copy(record + 8, name);
}

uint32 sub_80013564(uint32 archive, uint32 index, uint32 name)
{
    FUNCTION_MARKER(0x80013564, "GTOS.EXE");
    return gtmain_string_copy(archive + index * 52 + 520, name);
}
