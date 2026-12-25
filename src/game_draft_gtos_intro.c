#include "batch.h"
#include "game_local_stack.h"

uint32 sub_8001060C(void)
{
    uint32 mode;
    FUNCTION_MARKER(0x8001060C, "GTOS.EXE");
    mode = sub_8002A00C(r_u32(0x80075748), 0x40);
    return sub_8002A050(mode, 0x8004D984, 0x02101010);
}

uint32 sub_800106A0(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 context, result;
    FUNCTION_MARKER(0x800106A0, "GTOS.EXE");
    frame = gtos_local_stack_push(0x40, 0x800106A0);
    sub_8002A0F0(0x8015EF7C, 0x80163F7C, 0x1400);
    sub_8002A118(0x80168F7C, 0x80178F7C, 0x10000);
    sub_8002A138(6);
    sub_8002A350(1);
    sub_8002A360(0, 0, 0, 0);
    context = frame.address + 0x10;
    sub_8007BD58(context, 0, 40);
    w_u32(context + 16, 0x8001060C);
    w_u32(context + 8, 0x8001064C);
    w_u32(context + 12, 0x80010668);
    w_u32(context + 28, 0x80010680);
    w_u32(0x80075738, 0);
    w_u32(0x8007573C, 32);
    sub_8002A3AC(0x80075730);
    result = sub_8002A4CC(context);
    gtos_local_stack_pop(frame);
    return result;
}
