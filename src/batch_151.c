#include "batch.h"

void sub_80013C88(uint32 ordering, uint32 owner)
{
    uint32 child;
    FUNCTION_MARKER(0x80013C88, "GTMENU.EXE");
    child = r_u32(owner + 8);
    if (child) sub_8001A7C8(ordering, child);
}

void sub_80014014(uint32 ordering, uint32 owner)
{
    FUNCTION_MARKER(0x80014014, "GTMENU.EXE");
    sub_80013C88(ordering, owner);
}
