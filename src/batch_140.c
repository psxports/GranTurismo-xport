#include "batch.h"

uint32 sub_8001F240(uint32 descriptor)
{
    FUNCTION_MARKER(0x8001F240, "GTOS.EXE");
    w_u8(descriptor + 13, 12);
    return 12;
}
