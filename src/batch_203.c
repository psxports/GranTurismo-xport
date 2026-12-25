#include "batch.h"

uint32 sub_800148D0(uint8 event, uint32 packet)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 flags, callback, status, consumed, result;
    FUNCTION_MARKER(0x800148D0, "GTEND.EXE");
    w_u8(0x80025FD6u, event);
    flags = r_u32(packet);
    w_u32(0x80058A38u, flags);
    if (event != 1) {
        return sub_80014658(event, flags);
    }
    frame = gtend_local_stack_push(8u, 0x800148D0u);
    (void)CdGetSector(psx_addr(frame.address, 4), 1);
    callback = r_u32(0x8002BB24u);
    status = r_u8(0x80025FDAu);
    if (callback != 0) {
        /* the installed callback ignores all three register arguments */
        if (callback != 0x800120B0u) {
            gt_draft_failure("GTEND stream read callback", callback);
        }
        consumed = gtend_reject_movie_cd_callback(callback);
        if (consumed != 0) {
            w_u8(0x80025FD7u, 2);
            result = 16;
            if (status == 16) {
                result = sub_80014554();
            }
            gtend_local_stack_pop(frame);
            return result;
        }
    }
    result = 16;
    if ((r_u8(frame.address + 1u) & 128u) == 0 && status == 16) {
        result = sub_800145AC(frame.address);
    }
    gtend_local_stack_pop(frame);
    return result;
}
