#include "batch.h"

uint32 sub_800140F8(void)
{
    FUNCTION_MARKER(0x800140F8, "GTEND.EXE");
    w_u8(0x80025FD9u, 4);
    w_u8(0x80025FE0u, 0);
    w_u8(0x80025FDBu, 1);
    w_u8(0x80025FDCu, 0);
    return sub_80014E60();
}

uint32 sub_80014658(uint8 event, uint32 flags)
{
    FUNCTION_MARKER(0x80014658, "GTEND.EXE");
    if (event != 5) {
        return 5;
    }
    if ((flags & 16u) != 0) {
        (void)sub_800140F8();
        return sub_80014498();
    }
    if ((flags & 1u) == 0) {
        return 15;
    }
    if (r_u8(0x80025FDAu) == 15) {
        w_u8(0x80025FDAu, 16);
        return 16;
    }
    return sub_80014554();
}
