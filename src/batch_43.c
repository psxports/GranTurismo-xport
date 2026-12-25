#include "batch.h"

void sub_8003A9A4(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8003A9A4, "GTOS.EXE");
    gt_native_critical_enter();
    for (index = 0; index < 8; ++index)
        CloseEvent((sint32)r_u32(0x8007AA00 + index * 4));
    gt_native_critical_exit();
}

uint32 sub_8003AA00(uint32 port)
{
    sint32 state;
    FUNCTION_MARKER(0x8003AA00, "GTOS.EXE");
    port = (port ^ (port & 4)) | ((port & 4) << 2);
    state = PadGetState((sint32)port);
    return state == 0 || state == 2 || state == 6;
}

void sub_8003AA64(void)
{
    uint32 port;
    FUNCTION_MARKER(0x8003AA64, "GTOS.EXE");
    do {
        VSync(0);
        for (port = 0; port < 8; ++port)
            if (!sub_8003AA00(port)) break;
    } while (port != 8);
    PadStopCom();
}

sint32 sub_8003AAC8(void)
{
    FUNCTION_MARKER(0x8003AAC8, "GTOS.EXE");
    if (!r_u32(0x800736A4)) return -1;
    w_u32(0x800736A4, 0);
    VSyncCallback(NULL);
    return 0;
}
