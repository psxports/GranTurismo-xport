#include "batch.h"

static void scus_vblank_native(void)
{
    (void)sub_80013204();
}

uint32 sub_80012EC4(uint32 mode)
{
    FUNCTION_MARKER(0x80012EC4, "SCUS_941.94");
    if (r_u32(0x80036374)) return 0xFFFFFFFF;
    w_u32(0x80036374, 1);
    w_u32(0x800A41C4, 0);
    w_u32(0x800A41C8, 0);
    ResetGraph(mode);
    w_u32(0x80036370, 0);
    VSyncCallback(scus_vblank_native);
    return 0;
}

uint32 sub_80012FF4(void)
{
    FUNCTION_MARKER(0x80012FF4, "SCUS_941.94");
    if (!r_u32(0x80036374)) return 0xFFFFFFFF;
    w_u32(0x80036374, 0);
    VSyncCallback(NULL);
    return 0;
}

void sub_80013340(uint32 node)
{
    uint32 current, previous = 0, link = 0x80036370, priority;
    FUNCTION_MARKER(0x80013340, "SCUS_941.94");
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
    gt_native_critical_exit();
}

void sub_800133CC(uint32 node)
{
    uint32 previous, next, link;
    FUNCTION_MARKER(0x800133CC, "SCUS_941.94");
    gt_native_critical_enter();
    previous = r_u32(node);
    next = r_u32(node + 4);
    link = previous ? previous + 4 : 0x80036370;
    w_u32(link, next);
    if (next) w_u32(next, previous);
    gt_native_critical_exit();
}
