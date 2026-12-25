#include "batch.h"

uint32 sub_8003EC68(uint32 index)
{
    uint32 count, table;
    FUNCTION_MARKER(0x8003EC68, "GTMENU.EXE");
    count = r_u32(0x800A85A0);
    table = r_u32(0x800A8594 + index * 4);
    return table + count * 4 - 4;
}

void sub_80036954(uint32 index)
{
    uint32 ordering;
    FUNCTION_MARKER(0x80036954, "GTMENU.EXE");
    ordering = sub_8003EC68(index);
    DrawOTag((uint32 *)psx_addr(ordering, 4));
}

void sub_80032350(uint32 alternate)
{
    uint32 index;
    FUNCTION_MARKER(0x80032350, "GTMENU.EXE");
    index = r_u32(alternate ? 0x800A854C : 0x800A8548);
    sub_80036954(index);
}
