#include "batch.h"

void sub_80012E80(void)
{
    FUNCTION_MARKER(0x80012E80, "SCUS_941.94");
    sub_8007BD58(0x800A4160, 0, 96);
    PadInitDirectPSX(0x800A41D0, 0x800A4210);
    PadStartCom();
}
