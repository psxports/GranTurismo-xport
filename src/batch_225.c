#include "batch.h"
#include "psx.h"

static void gt_cd_stop_location_request(void)
{
    (void)gtmain_cd_command_native(16, 0);
}

uint32 sub_800124A0(uint32 stop)
{
    FUNCTION_MARKER(0x800124A0, "GTEND.EXE");
    if (sub_800129D8())
    {
        return 3;
    }
    return gt_cd_stop_state(stop, 0x80025FDA, gt_cd_stop_location_request);
}

uint32 sub_8002FAD8(uint32 stop)
{
    FUNCTION_MARKER(0x8002FAD8, "GTOS.EXE");
    if (sub_8002AD20())
    {
        return 3;
    }
    return gt_cd_stop_state(stop, 0x8004F6A6, gt_cd_stop_location_request);
}
