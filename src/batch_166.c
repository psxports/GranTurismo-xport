#include "batch.h"

uint32 sub_80018A20(void)
{
    uint32 index, count;
    FUNCTION_MARKER(0x80018A20, "GTOS.EXE");
    index = r_u32(0x800762D8) + 1;
    w_u32(0x800762D8, index);
    if (index == 2) w_u32(0x800762D8, 0);
    count = r_u32(0x80079260);
    w_u8(0x80079251, 1);
    w_u32(0x80079260, count + 1);
    return 0x80079260;
}
