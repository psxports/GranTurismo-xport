#include "batch.h"
#include "game_local_stack.h"

uint32 sub_8002BE24(uint32 state, uint32 character, uint32 ordering, uint32 position, uint32 size)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 destination, u, v, flags, color, primitive, next, uv, x, width, y, bottom, right, adjust;
    const uint8 *rom;
    FUNCTION_MARKER(0x8002BE24, "GTOS.EXE");
    character &= 0xFFFF;
    frame = gtos_local_stack_push(8, 0x8002BE24);
    destination = gtmain_font_cache_acquire(state, (uint16)character, frame.address, frame.address + 4);
    if (destination) {
        sint32 pitch;
        rom = Krom2RawAdd2(character);
        pitch = r_s16(state + 44);
        sub_800305DC(destination, rom, pitch);
    }
    x = (sint16)position;
    width = (sint16)size;
    y = position >> 16;
    bottom = size >> 16;
    v = r_u32(frame.address + 4);
    flags = r_u32(state + 24);
    u = r_u32(frame.address);
    color = r_u32(state + 36);
    uv = ((v & 255) << 8) | (u & 255);
    flags += (u & 0xF00) << 8;
    primitive = r_u32(0x8007A024);
    flags += (v & 0x100) << 12;
    w_u32(0x8007A024, primitive + 40);
    color |= 0x2C000000;
    next = r_masked_u32(ordering, 7);
    w_masked_u32(ordering, primitive, 7);
    w_masked_u32(primitive, next, 7);
    w_u16(primitive + 14, flags);
    w_u8(primitive + 3, 9);
    w_u32(primitive + 4, color);
    w_u16(primitive + 22, flags >> 16);
    adjust = r_u16(state + 46);
    right = x + width;
    w_u16(primitive + 10, y);
    w_u16(primitive + 18, y);
    bottom += y;
    w_u16(primitive + 20, uv + 12);
    w_u16(primitive + 12, uv);
    w_u16(primitive + 16, right);
    w_u16(primitive + 24, x);
    w_u16(primitive + 26, bottom);
    w_u16(primitive + 32, right);
    w_u16(primitive + 34, bottom);
    w_u16(primitive + 28, uv + 0xC00);
    w_u16(primitive + 36, uv + 0xC0C);
    w_u16(primitive + 8, x + adjust);
    gtos_local_stack_pop(frame);
    return primitive;
}
