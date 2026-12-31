#include "batch.h"

uint32 sub_80041164(uint32 destination, uint32 source)
{
    uint32 length;
    FUNCTION_MARKER(0x80041164, "GTOS.EXE");
    length = gtmain_string_length(destination);
    gtmain_string_copy(destination + length, source);
    return destination;
}

uint32 sub_80028C14(uint32 request, uint32 source)
{
    uint32 length;
    FUNCTION_MARKER(0x80028C14, "GTOS.EXE");
    gtmain_string_copy(r_u32(request + 4u), source);
    length = gtmain_string_length(source);
    w_u8(request + 1u, length);
    w_u8(request, length);
    return length;
}
