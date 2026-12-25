#include "batch.h"

uint32 sub_80015840(uint32 event, uint32 flags)
{
    FUNCTION_MARKER(0x80015840, "GTEND.EXE");
    if (event != 5) {
        return 5;
    }
    if ((flags & 16u) != 0) {
        w_u8(0x80025FD9u, 4);
        (void)sub_800140F8();
        return sub_800157DC();
    }
    w_u8(0x80025FD9u, 2);
    return sub_800158E8();
}

void sub_80015CB8(void)
{
    uint32 status, active;
    FUNCTION_MARKER(0x80015CB8, "GTEND.EXE");
    (void)gt_native_critical_enter();
    status = r_u8(0x80025FDAu);
    if (gtmain_cd_stream_can_read(status) != 0) {
        active = 2;
        if (status == 0) {
            active = 0;
        } else if (status == 6) {
            (void)sub_800158E8();
            active = 0;
        }
        w_u8(0x80025FD7u, active);
    }
    gt_native_critical_exit();
}
