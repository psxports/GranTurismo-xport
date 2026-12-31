#include "batch.h"

static uint32 gtos_record_icon_decode(uint32 icon)
{
    uint32 capacity = 0x80200000u - icon;
    uint8 *destination = psx_addr(0x80188FDC, 416);
    uint8 *result = gtmain_lz_decode(destination, 416, psx_addr(icon, capacity), capacity, 416);
    return 0x80188FDC + (uint32)(result - destination);
}

uint32 sub_80014C44(void)
{
    FUNCTION_MARKER(0x80014C44, "GTOS.EXE");
    return sub_8007BD58(0x80188F7C, 0, 0x1F000);
}


