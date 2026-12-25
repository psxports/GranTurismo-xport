#include "batch.h"

uint32 sub_800414A4(uint32 mode)
{
    uint32 result = mode < 2 ? mode : 0;
    FUNCTION_MARKER(0x800414A4, "GTMENU.EXE");
    w_u32(0x8007BC94, mode);
    w_u32(0x8007BD20, result);
    return result;
}

uint32 sub_800414CC(uint32 address)
{
    FUNCTION_MARKER(0x800414CC, "GTMENU.EXE");
    w_u32(0x8007BD1C, address >> 3);
    return address;
}
