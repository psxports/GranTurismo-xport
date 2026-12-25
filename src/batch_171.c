#include "batch.h"

uint32 sub_800199EC(void)
{
    uint32 allocation, state, previous_page;
    FUNCTION_MARKER(0x800199EC, "GTMENU.EXE");
    allocation = gtmenu_heap_alloc(22200);
    w_u32(0x80081F74, allocation);
    sub_8007BD58(allocation, 0, 22200);
    state = r_u32(0x80081F74);
    w_u16(state + 28, 6);
    w_u16(state + 30, 6);
    previous_page = r_u16(0x800A77C4);
    w_u16(0x800A77C4, 46);
    w_u16(0x800A77C0, previous_page);
    sub_8001BD48(0x80053D2C);
    allocation = gtmenu_heap_alloc(40960);
    w_u32(0x80081F70, allocation);
    return allocation;
}

uint32 sub_80019A7C(void)
{
    FUNCTION_MARKER(0x80019A7C, "GTMENU.EXE");
    gtmain_heap_free(r_u32(0x80081F74));
    return gtmain_heap_free(r_u32(0x80081F70));
}
