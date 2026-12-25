#include "batch.h"
#include <stdio.h>

sint32 sub_80018594(void)
{
    uint32 directory;
    sint32 count;
    FUNCTION_MARKER(0x80018594, "GTOS.EXE");
    directory = sub_8002B720(0x8004C0BC, 0x800762CC, 0x8009677C, 0x1000);
    count = r_s16(directory + 14);
    w_u32(0x800762A8, directory);
    return printf("arcs = %d\n", count);
}
