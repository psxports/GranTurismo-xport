#include "batch.h"

uint32 sub_8002C1F0(void)
{
    FUNCTION_MARKER(0x8002C1F0, "GTOS.EXE");
    return sub_8002C1F8(r_u32(0x8004F6B8));
}

uint32 sub_8002C1F8(uint32 enabled)
{
    FUNCTION_MARKER(0x8002C1F8, "GTOS.EXE");
    if (enabled) {
        return sub_80030EA4();
    }
    return 0;
}
