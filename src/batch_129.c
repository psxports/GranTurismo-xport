#include "batch.h"

uint32 sub_80032E54(void)
{
    FUNCTION_MARKER(0x80032E54, "GTMENU.EXE");
    return sub_8004588C(0x80055BF0);
}

uint32 sub_80032EAC(uint32 destination, uint32 capacity)
{
    uint32 result;
    FUNCTION_MARKER(0x80032EAC, "GTMENU.EXE");
    result = sub_80030FF8(r_u32(0x800A85B0), 0x800A85B4, destination, capacity);
    w_u32(0x800A85AC, result);
    return result;
}
