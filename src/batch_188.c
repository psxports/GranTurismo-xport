#include "batch.h"

uint32 sub_8001E0DC(void)
{
    FUNCTION_MARKER(0x8001E0DC, "GTOS.EXE");
    gtmain_menu_selector_reset(0x8004E7CC);
    sub_80017B94(6);
    return 0;
}
