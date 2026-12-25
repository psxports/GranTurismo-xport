#include "batch.h"

uint32 sub_8003A6AC(void)
{
    FUNCTION_MARKER(0x8003A6AC, "GTOS.EXE");
    sub_8007BD58(0x8007AA30, 0, 96);
    PadInitDirectPSX(0x8007AA90, 0x8007AAD0);
    return PadStartComPSX();
}
