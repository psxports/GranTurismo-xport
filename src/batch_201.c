#include "batch.h"

sint32 sub_80029CF8(void)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 result;
    FUNCTION_MARKER(0x80029CF8, "GTOS.EXE");
    frame = gtos_local_stack_push(24u, 0x80029CF8u);
    while (sub_8002C2BC(0x8004C880u, frame.address) != 0) {
    }
    result = CdPosToInt(psx_addr(frame.address, sizeof(CdlLOC)));
    w_u32(0x8004F6B0u, (uint32)result);
    gtos_local_stack_pop(frame);
    return result;
}
