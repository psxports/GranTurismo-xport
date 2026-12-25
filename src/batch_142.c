#include "batch.h"
#include <stdio.h>

uint32 sub_8001C2C0(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x8001C2C0, "GTOS.EXE");
    printf((const char *)psx_addr(0x8004C1B0, 11));
    sub_80019924();
    sub_800197E4(0);
    sub_800197E4(1);
    selected = r_s8(0x8004E455);
    sub_80018240(selected, 0);
    selected = r_s8(0x8004E4B5);
    sub_80018240(selected, 1);
    return 0;
}
