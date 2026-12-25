#include "batch.h"

sint32 sub_80018AFC(void)
{
    sint32 delay;
    FUNCTION_MARKER(0x80018AFC, "GTOS.EXE");
    delay = r_s8(0x80079264);
    if (delay <= 0) return r_s32(0x800762D8);
    w_u8(0x80079264, delay - 1);
    return -1;
}
