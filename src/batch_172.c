#include "batch.h"

/* original GTMENU.EXE:80019C84, full MIPS and pseudocode */
uint32 sub_80019C84(void)
{
    FUNCTION_MARKER(0x80019C84, "GTMENU.EXE");
    gtmenu_secondary_input_enable(1);
    w_u32(0x80081F78, r_u32(0x800A77B4));
    sub_8001A8B8(1);
    w_u32(0x800A77B4, 0x800198D4);
    return sub_800199EC();
}
