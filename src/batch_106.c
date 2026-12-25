#include "batch.h"

uint32 sub_80042200(void)
{
    FUNCTION_MARKER(0x80042200, "GTOS.EXE");
    w_u8(0x801B16C0, 0);
    w_u32(0x80073B60, 1);
    return 1;
}

sint32 sub_80042224(sint8 character)
{
    uint32 destination;
    FUNCTION_MARKER(0x80042224, "GTOS.EXE");
    destination = r_u32(0x80076CDC);
    w_u32(0x80076CDC, destination + 1);
    w_u8(destination, character);
    return 0;
}

uint32 sub_800423B0(uint32 destination)
{
    FUNCTION_MARKER(0x800423B0, "GTOS.EXE");
    return sub_80042464(destination, 124);
}

uint32 sub_80042464(uint32 destination, sint32 capacity)
{
    sint32 length;
    FUNCTION_MARKER(0x80042464, "GTOS.EXE");
    if (!capacity) {
        w_u32(0x80073AC0, 22);
        return 0;
    }
    length = (sint32)gtmain_string_length(0x80073B64);
    if (length >= capacity) {
        w_u32(0x80073AC0, 34);
        return 0;
    }
    w_u32(0x80073AC0, 0);
    if (!destination) {
        destination = sub_80041DA4((uint32)capacity);
        if (!destination) {
            w_u32(0x80073AC0, 12);
            return 0;
        }
    }
    return gtmain_string_copy(destination, 0x80073B64);
}
