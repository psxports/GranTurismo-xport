#include "batch.h"

/* original GTOS.EXE:80012298, full MIPS and pseudocode */
uint32 sub_80012298(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 anchor, color, component, previous;
    sint32 half;
    FUNCTION_MARKER(0x80012298, "GTOS.EXE");
    (void)framebuffer;
    (void)background_color;
    previous = ordering - 32;
    anchor = 0x8004DA24 + (uint32)r_s8(0x8004DA20) * 4;
    frame = gtos_local_stack_push(8, 0x80012298);
    w_u16(frame.address, r_u16(anchor) + (uint32)x - 2);
    w_u16(frame.address + 2, r_u16(anchor + 2) + (uint32)y - 2);
    w_u16(frame.address + 4, r_u16(anchor) + (uint32)x + 105);
    component = (uint32)(intensity >> 3) & 255;
    color = ((uint32)intensity << 6 & 0xFF00) | component | component << 16 | 0x02000000;
    w_u16(frame.address + 6, r_u16(anchor + 2) + (uint32)y + 24);
    half = intensity >> 1;
    sub_8002A050(previous, frame.address, color);
    sub_8002A00C(ordering, 0x220);
    sub_80018080(previous, x, y, half, half, half);
    gtos_local_stack_pop(frame);
    return 0;
}
