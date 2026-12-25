#include "batch.h"

uint32 sub_8003AE34(uint32 node)
{
    uint32 previous, next, link;
    FUNCTION_MARKER(0x8003AE34, "GTOS.EXE");
    gt_native_critical_enter();
    previous = r_u32(node); next = r_u32(node + 4);
    link = previous ? previous + 4 : 0x800736A0;
    w_u32(link, next);
    if (next) w_u32(next, previous);
    return gtmain_bios_critical_exit_result();
}

void sub_8003BF50(void)
{
    FUNCTION_MARKER(0x8003BF50, "GTOS.EXE");
    if (r_u32(0x80073734)) sub_8003BF7C();
}
