#include "batch.h"

/* request stream stop and return the original status */
uint32 sub_8002C1D0(void)
{
    FUNCTION_MARKER(0x8002C1D0, "GTOS.EXE");
    return sub_8002FAD8(1);
}
