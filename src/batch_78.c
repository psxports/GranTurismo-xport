#include "batch.h"

sint32 sub_8002460C(sint32 mode)
{
    FUNCTION_MARKER(0x8002460C, "GTOS.EXE");
    if (mode == 14) return 17;
    if (mode == 15) return 18;
    if (mode == 10) return 19;
    return mode;
}

sint32 sub_80024660(sint32 mode)
{
    FUNCTION_MARKER(0x80024660, "GTOS.EXE");
    if (mode == 18) return 15;
    if (mode == 17) return 14;
    if (mode == 19) return 10;
    return mode;
}
