#include "batch.h"

uint32 gtend_controller_ready(uint32 port)
{
    FUNCTION_MARKER(0x80015F28, "GTEND.EXE");
    return gt_controller_ready(port);
}

uint32 sub_80012F2C(uint32 port)
{
    FUNCTION_MARKER(0x80012F2C, "SCUS_941.94");
    return gt_controller_ready(port);
}

uint32 gtmain_pad_events_take(void)
{
    FUNCTION_MARKER(0x800807F0, "GTMAIN.EXE");
    return gt_pad_events_take(0x800B1F24);
}

uint32 sub_80018168(void)
{
    FUNCTION_MARKER(0x80018168, "GTEND.EXE");
    return gt_pad_events_take(0x8004089C);
}

uint32 sub_80042864(void)
{
    FUNCTION_MARKER(0x80042864, "GTMENU.EXE");
    return gt_pad_events_take(0x8007B5E4);
}

uint32 sub_800142D8(void)
{
    FUNCTION_MARKER(0x800142D8, "SCUS_941.94");
    return gt_pad_events_take(0x800363FC);
}
