#include "batch.h"

/* original GTEND.EXE:80010A18, full MIPS and pseudocode with shared movie ownership */
uint32 sub_80010A18(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x80010A18, "GTEND.EXE");
    gtend_credits_layout();
    gtend_credits_reset();
    w_u8(0x80040550, 30);
    w_u8(0x80040551, 10);
    sub_80012590_gtend(0x80058880, 0x80058900, 32);
    sub_800125B8(0x800454A0, 0x800494A0, 0x4000);
    sub_800125D8(14);
    while (sub_800129D8()) {}
    sub_80012AE4(0x80);
    gtend_render_initialize();
    gtend_render_enable(9);
    frame = gtend_local_stack_push(40, 0x80010A18);
    sub_8007BD58(frame.address, 0, 40);
    w_u32(frame.address + 16, 0x800107BC);
    w_u32(frame.address + 8, 0x8001090C);
    w_u32(frame.address + 12, 0x80010958);
    sub_80012B38_gtend(4);
    w_u32(0x80042BF0, 0);
    w_u32(0x80042BF4, 32);
    sub_80012B48(0x80042BE8);
    VSync(0);
    gtend_80012c10(0);
    gtend_ending_clear();
    sub_80012C38(0, 0, 0, 0);
    gtend_controller_initialize();
    sub_80012C84(15);
    w_u32(0x80025660, 0);
    sub_80010D0C(frame.address);
    gtend_render_disable();
    gtend_render_wait();
    result = gtend_wait_sixty_frames();
    gtend_local_stack_pop(frame);
    return result;
}
