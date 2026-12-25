#include "batch.h"
#include "game_local_stack.h"

sint32 sub_80018038(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x80018038, "GTOS.EXE");
    w_u8(0x800762A6, 0);
    frame = gtos_local_stack_push(40, 0x80018038);
    sub_80017E58(frame.address);
    sub_80017F00(0x80078590);
    result = sub_8002A4CC(frame.address);
    gtos_local_stack_pop(frame);
    return -(result == 2);
}
