#include "batch.h"
#include "game_local_stack.h"

sint32 sub_8001498C(uint32 ordering, sint32 x, sint32 y, uint32 text, sint32 font)
{
    uint32 digit_step, separator_step, sign_step, character, position = x;
    uint32 width, sum, draw_x;
    sint32 result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x8001498C, "GTOS.EXE");
    frame = gtos_local_stack_push(0x18, 0x8001498C);
    w_u8(frame.address + 0x11, 0);
    if (font == 2) {
        digit_step = 8;
        separator_step = 4;
        sign_step = 8;
        result = 2;
    } else if (font == 1) {
        digit_step = 7;
        separator_step = 3;
        sign_step = 7;
        result = 1;
    } else {
        digit_step = 13;
        separator_step = 5;
        sign_step = 9;
        result = 1;
    }
    while ((character = r_u8(text++)) != 0) {
        w_u8(frame.address + 0x10, character);
        width = sub_8002B5D0(font, frame.address + 0x10);
        draw_x = position;
        if (character - 48 < 10 || character == 45) {
            position += character == 45 ? sign_step : digit_step;
            sum = digit_step + width;
            draw_x = position - (uint32)((sint32)sum >> 1);
        } else {
            position += separator_step;
        }
        result = sub_8002B6E0(ordering, draw_x, y, frame.address + 0x10);
    }
    gt_local_stack_pop(frame);
    return result;
}
