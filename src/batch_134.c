#include "batch.h"
#include "game_native_policy.h"

uint32 sub_80040A24(uint32 node)
{
    uint32 current, previous = 0, link = 0x8007B4E0, priority;
    FUNCTION_MARKER(0x80040A24, "GTMENU.EXE");
    gt_native_critical_enter();
    current = r_u32(link);
    priority = r_u32(node + 12);
    while (current) {
        if (priority < r_u32(current + 12)) break;
        previous = current;
        current = r_u32(current + 4);
    }
    w_u32(node, previous);
    w_u32(node + 4, current);
    if (previous) {
        link = previous + 4;
        w_u32(previous + 4, node);
    }
    if (current) w_u32(current, node);
    w_u32(link, node);
    return gtmain_bios_critical_exit_result();
}

uint32 sub_80041558(uint32 node)
{
    uint32 previous, next, link;
    FUNCTION_MARKER(0x80041558, "GTMENU.EXE");
    gt_native_critical_enter();
    previous = r_u32(node);
    next = r_u32(node + 4);
    link = previous ? previous + 4 : 0x8007B4E0;
    w_u32(link, next);
    if (next) w_u32(next, previous);
    return gtmain_bios_critical_exit_result();
}
