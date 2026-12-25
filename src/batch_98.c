#include "batch.h"
#include "game_local_stack.h"

uint32 sub_80028FA4(uint32 ordering, uint32 request, sint32 x, sint32 y, sint32 intensity)
{
    uint32 half_width, left, pulse, text, character_address, saved_character;
    uint32 width, cursor_x, color, first, second, result;
    sint32 cursor;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80028FA4, "GTOS.EXE");
    half_width = r_u16(request + 8) >> 1;
    left = (uint32)x - half_width;
    pulse = sub_80013F2C(2, intensity);
    text = r_u32(request + 4);
    cursor = r_s8(request);
    character_address = text + (uint32)cursor;
    saved_character = r_u8(character_address);
    pulse &= 255;
    w_u8(character_address, 0);
    width = sub_8002B5D0(2, text);
    cursor_x = left + width;
    w_u8(character_address, saved_character);
    sub_8001ED64(ordering, cursor_x, (uint32)y + 27, pulse);
    sub_8001EDAC(ordering, cursor_x, (uint32)y + 8, pulse);
    frame = gtos_local_stack_push(0x20, 0x80028FA4);
    w_u16(frame.address + 0x18, left);
    w_u16(frame.address + 0x1A, (uint32)y + 26);
    width = r_u16(request + 8);
    w_u16(frame.address + 0x1E, (uint32)y + 26);
    w_u16(frame.address + 0x1C, left + width - 1);
    first = r_u32(frame.address + 0x18);
    second = r_u32(frame.address + 0x1C);
    w_u32(frame.address + 0x10, first);
    w_u32(frame.address + 0x14, second);
    color = gtmain_menu_gray(intensity >> 2);
    sub_8002CB00(ordering, frame.address + 0x10, color);
    sub_8002B460(2);
    text = r_u32(request + 4);
    result = sub_8002B6E0(ordering, left, (uint32)y + 8, text);
    gt_local_stack_pop(frame);
    return result;
}
