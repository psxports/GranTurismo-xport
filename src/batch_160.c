#include "batch.h"
#include <stdio.h>

uint32 sub_800477E0(uint32 owner)
{
    FUNCTION_MARKER(0x800477E0, "GTMAIN.EXE");
    return gt_settings_roster_build(owner, 0x800B5380, 0x80092E9C,
        0x8008DA1C, gtmain_menu_parts_check);
}

uint32 sub_80047CA0(uint32 owner)
{
    FUNCTION_MARKER(0x80047CA0, "GTMAIN.EXE");
    return gt_settings_save_roster_build(owner, 0x800B5380, 0x80092E9C,
        0x8008DB2C);
}
