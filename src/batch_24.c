#include "batch.h"

uint32 sub_8002A00C(uint32 ordering, uint32 mode)
{
    uint32 primitive, next, lane, mask, page;
    FUNCTION_MARKER(0x8002A00C, "GTOS.EXE");
    primitive = r_u32(0x8007A024);
    w_u32(primitive, 0x01000000);
    page = (mode & 0xFFFF) | 0xE1000000;
    w_u32(primitive + 4, page);
    lane = (ordering + 2) & 3;
    mask = (1u << (lane + 1)) - 1;
    next = (page & (0x00FFFFFFu >> (lane * 8))) |
        (r_masked_u32((ordering + 2) & ~3u, mask) << ((3 - lane) * 8));
    w_masked_u32((ordering + 2) & ~3u, (primitive << 8) >> ((3 - lane) * 8), mask);
    w_masked_u32(primitive, next >> 8, 7);
    w_u32(0x8007A024, primitive + 8);
    return primitive;
}

uint32 sub_8002C26C(uint32 ordering, uint32 position, uint32 texture, uint32 size, uint32 color)
{
    uint32 primitive, next, lane, mask;
    FUNCTION_MARKER(0x8002C26C, "GTOS.EXE");
    primitive = r_u32(0x8007A024);
    w_u32(primitive, 0x04000000);
    w_u32(primitive + 8, position);
    w_u32(primitive + 12, texture);
    w_u32(primitive + 16, size);
    w_u32(primitive + 4, color ^ 0x65000000);
    lane = (ordering + 2) & 3;
    mask = (1u << (lane + 1)) - 1;
    next = (position & (0x00FFFFFFu >> (lane * 8))) |
        (r_masked_u32((ordering + 2) & ~3u, mask) << ((3 - lane) * 8));
    w_masked_u32((ordering + 2) & ~3u, (primitive << 8) >> ((3 - lane) * 8), mask);
    w_masked_u32(primitive, next >> 8, 7);
    w_u32(0x8007A024, primitive + 20);
    return primitive;
}

uint32 sub_80018080(uint32 ordering, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue)
{
    uint32 color, high_y;
    FUNCTION_MARKER(0x80018080, "GTOS.EXE");
    high_y = y << 16;
    color = (red & 255) | ((green & 255) << 8) | ((blue & 255) << 16) | 0x01000000;
    sub_8002C26C(ordering, (x & 0xFFFF) | high_y, 0x3FF00000, 0x00F00100, color);
    sub_8002A00C(ordering, 0x2AC);
    sub_8002C26C(ordering, ((x + 256) & 0xFFFF) | high_y, 0x3FF00000, 0x00F00040, color);
    return sub_8002A00C(ordering, 0x2AE);
}
