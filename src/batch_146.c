#include "batch.h"

uint32 sub_8001DCA8(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer,
    sint32 intensity, uint32 background_color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 output, level;
    sint32 selection, position;
    FUNCTION_MARKER(0x8001DCA8, "GTOS.EXE");
    frame = gtos_local_stack_push(0x50, 0x8001DCA8);
    output = frame.address + 0x20;
    sub_8002B530(0);
    sub_80024170(output, ordering + 8, 0x8004E764, (sint32)((uint32)x + 160),
        (sint32)((uint32)y + 61), intensity, 1);
    selection = r_s8(output);
    position = r_s16(output + 2);
    level = r_u8(output + 10);
    sub_8001D8E4(selection, ordering, position, y, framebuffer, level);
    selection = r_s8(output + 1);
    if (selection >= 0) {
        position = r_s16(output + 6);
        level = r_u8(output + 11);
        sub_8001D8E4(selection, ordering, position, y, framebuffer, level);
    }
    sub_80018080(ordering + 16000, x, y, background_color, background_color, background_color);
    gtos_local_stack_pop(frame);
    return 0;
}
