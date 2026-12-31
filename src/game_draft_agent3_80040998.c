#include "batch.h"

void sub_80040998(uint32 mode)
{
    FUNCTION_MARKER(0x80040998, "GTMAIN.EXE");
    w_u32(0x801F2488, mode);
}
