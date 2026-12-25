#include "batch.h"

uint32 sub_8007A468(uint32 flags)
{
    uint32 result;
    FUNCTION_MARKER(0x8007A468, "GTMAIN.EXE");
    result = r_u16(0x800B1A28) | flags;
    w_u16(0x800B1A28, result);
    return result;
}

uint32 sub_8007A484(void)
{
    FUNCTION_MARKER(0x8007A484, "GTMAIN.EXE");
    return sub_8007A468(1);
}

uint32 sub_8007A4A4(void)
{
    FUNCTION_MARKER(0x8007A4A4, "GTMAIN.EXE");
    return sub_8007A468(2);
}

uint32 sub_8007A4C4(void)
{
    FUNCTION_MARKER(0x8007A4C4, "GTMAIN.EXE");
    return sub_8007A468(4);
}

uint32 sub_8007A4E4(void)
{
    FUNCTION_MARKER(0x8007A4E4, "GTMAIN.EXE");
    return sub_8007A468(8);
}

uint32 sub_8007A504(void)
{
    FUNCTION_MARKER(0x8007A504, "GTMAIN.EXE");
    return sub_8007A468(16);
}

uint32 sub_8007A524(void)
{
    FUNCTION_MARKER(0x8007A524, "GTMAIN.EXE");
    return sub_8007A468(32);
}

uint32 sub_8007A544(void)
{
    FUNCTION_MARKER(0x8007A544, "GTMAIN.EXE");
    return sub_8007A468(64);
}

uint32 sub_8007A564(void)
{
    FUNCTION_MARKER(0x8007A564, "GTMAIN.EXE");
    return sub_8007A468(128);
}
