#include "batch.h"

sint32 sub_8004091C(uint32 port)
{
    uint32 sdk_port;
    sint32 state;

    FUNCTION_MARKER(0x8004091C, "GTMENU.EXE");
    sdk_port = (port ^ (port & 4u)) | ((port & 4u) << 2u);
    state = PadGetState((sint32)sdk_port);
    return state == 0 || state == 2 || state == 6;
}

void sub_80040980(void)
{
    uint32 port;

    FUNCTION_MARKER(0x80040980, "GTMENU.EXE");
    do
    {
        (void)VSync(0);
        for (port = 0u; port < 8u; ++port)
        {
            if (!sub_8004091C(port))
            {
                break;
            }
        }
    } while (port != 8u);
    PadStopCom();
}

sint32 sub_800409E4(void)
{
    FUNCTION_MARKER(0x800409E4, "GTMENU.EXE");
    if (!r_u32(0x8007B4E4u))
    {
        return -1;
    }
    w_u32(0x8007B4E4u, 0u);
    (void)VSyncCallback(NULL);
    return 0;
}
