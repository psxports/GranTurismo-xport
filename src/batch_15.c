#include "batch.h"

void sub_800105A0(void)
{
    FUNCTION_MARKER(0x800105A0, "GTOS.EXE");
}

uint32 sub_8001064C(void)
{
    uint32 count;
    FUNCTION_MARKER(0x8001064C, "GTOS.EXE");
    count = r_u32(0x8004D980) + 1;
    w_u32(0x8004D980, count);
    return count;
}

uint32 sub_80010668(void)
{
    FUNCTION_MARKER(0x80010668, "GTOS.EXE");
    return r_s32(0x8004D980) >= 36;
}

uint32 sub_80010CCC(uint32 source)
{
    uint32 checksum;
    FUNCTION_MARKER(0x80010CCC, "GTOS.EXE");
    checksum = gtend_data_checksum(source, 27556);
    if (r_u32(source + 27556) != checksum) return 0;
    gtend_memory_copy(0x8007ABE0, source, 27560);
    return 1;
}

uint32 sub_80010D1C(uint32 destination)
{
    uint32 checksum;
    FUNCTION_MARKER(0x80010D1C, "GTOS.EXE");
    checksum = gtend_data_checksum(0x8007ABE0, 27556);
    w_u32(0x80081784, checksum);
    gtend_memory_copy(destination, 0x8007ABE0, 27560);
    return 27560;
}

uint32 sub_80010D88(void)
{
    uint32 first, second = 0;
    FUNCTION_MARKER(0x80010D88, "GTOS.EXE");
    first = gtmain_race_record_size(0x80081880);
    if (r_u8(0x80081BB1) == 2) second = gtmain_race_record_size(0x80083BD4);
    return first + second;
}

uint32 sub_80010DE4(uint32 destination, uint32 source, uint32 size)
{
    FUNCTION_MARKER(0x80010DE4, "GTOS.EXE");
    sub_8007BD58(destination, 0, 9044);
    return gtend_memory_copy(destination, source, size);
}

void sub_80010E38(uint32 source)
{
    uint32 size;
    FUNCTION_MARKER(0x80010E38, "GTOS.EXE");
    size = gtmain_race_record_size(source);
    sub_80010DE4(0x80083BD4, source, size);
    sub_800105A0();
}

uint32 sub_80010E78(uint32 source)
{
    uint32 first, second;
    FUNCTION_MARKER(0x80010E78, "GTOS.EXE");
    first = gtmain_race_record_size(source);
    sub_80010DE4(0x80081880, source, first);
    if (r_u8(source + 817) != 2) return 2;
    source += first;
    second = gtmain_race_record_size(source);
    return sub_80010DE4(0x80083BD4, source, second);
}

uint32 sub_80010EE8(uint32 destination)
{
    uint32 first, second;
    FUNCTION_MARKER(0x80010EE8, "GTOS.EXE");
    first = gtmain_race_record_size(0x80081880);
    gtend_memory_copy(destination, 0x80081880, first);
    if (r_u8(0x80081BB1) != 2) return 2;
    second = gtmain_race_record_size(0x80083BD4);
    return gtend_memory_copy(destination + first, 0x80083BD4, second);
}
