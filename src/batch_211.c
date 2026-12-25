#include "batch.h"

uint32 sub_8001E758(sint32 status)
{
    /* original occurrences
     * GTEND.EXE:0x8001E758
     * GTMAIN.EXE:0x800830E8
     * GTMENU.EXE:0x80045D18
     * GTOS.EXE:0x800421F0
     * SCUS_941.94:0x800167EC
     */
    return gt_bios_a0_06(status);
}
