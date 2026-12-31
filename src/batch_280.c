#include "batch.h"

void sub_80040674(void)
{
    FUNCTION_MARKER(0x80040674, "GTMENU.EXE");
    (void)sub_8007BD58(0x800A87D0, 0, 96);
    (void)PadInitDirectPSX(0x800A86C0, 0x800A8700);
    PadStartCom();
}
