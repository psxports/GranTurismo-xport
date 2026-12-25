#include "batch.h"
#include <string.h>

sint32 sub_80024440(void)
{
    FUNCTION_MARKER(0x80024440, "GTMENU.EXE");
    return r_s8(0x80058C78);
}

uint32 sub_80024930(uint32 ordering, sint32 x, uint32 y, uint32 width, uint32 slow)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 step, value;
    FUNCTION_MARKER(0x80024930, "GTMENU.EXE");
    if (x >= 641 || y >= 481) return 0;
    if (slow) {
        uint64 bits;
        double factor;
        sint32 direction;
        bits = r_u32(0x80054F04);
        bits |= (uint64)r_u32(0x80054F08) << 32;
        memcpy(&factor, &bits, sizeof(factor));
        direction = r_s32(0x80058C84);
        XASSERT(factor == 2.5 && (direction == 1 || direction == -1));
        step = (uint32)(sint32)((double)direction * factor);
    } else step = r_u32(0x80058C84) * 5;
    frame = gtmenu_local_stack_push(8, 0x80024930);
    w_u16(frame.address, x);
    w_u16(frame.address + 2, y);
    w_u16(frame.address + 4, (uint32)x + width - 1);
    w_u16(frame.address + 6, y + 29);
    gtmenu_rectangle_draw(ordering, frame.address, r_u8(0x80058C88));
    value = r_u32(0x80058C88) + (uint32)(sint32)(sint16)step;
    w_u32(0x80058C88, value);
    if ((sint32)value >= 129) {
        w_u32(0x80058C84, 0xFFFFFFFF);
        w_u32(0x80058C88, 128);
    }
    if (r_s32(0x80058C88) < 0) {
        w_u32(0x80058C84, 1);
        w_u32(0x80058C88, 0);
    }
    gtmenu_local_stack_pop(frame);
    return 1;
}
