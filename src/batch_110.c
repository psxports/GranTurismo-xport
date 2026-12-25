#include "batch.h"

uint32 sub_80010618(uint32 ordering, uint32 position, uint32 texture, uint32 page, uint32 color)
{
    uint32 x_second, x_third, y_second, texture_page;
    FUNCTION_MARKER(0x80010618, "SCUS_941.94");
    texture_page = page | 0x220;
    sub_80011130(ordering, position, texture, 0x01000100, color);
    sub_80011180(ordering, texture_page & 0xFFFF);
    x_second = (position + 256) & 0xFFFF;
    sub_80011130(ordering, x_second | (position & 0xFFFF0000), texture, 0x01000100, color);
    sub_80011180(ordering, (texture_page + 1) & 0xFFFF);
    x_third = (position + 512) & 0xFFFF;
    sub_80011130(ordering, x_third | (position & 0xFFFF0000), texture, 0x01000080, color);
    sub_80011180(ordering, (texture_page + 2) & 0xFFFF);
    y_second = (position + 0x01000000) & 0xFFFF0000;
    sub_80011130(ordering, (position & 0xFFFF) | y_second, texture, 0x00E00100, color);
    sub_80011180(ordering, (texture_page + 16) & 0xFFFF);
    sub_80011130(ordering, x_second | y_second, texture, 0x00E00100, color);
    sub_80011180(ordering, (texture_page + 17) & 0xFFFF);
    sub_80011130(ordering, x_third | y_second, texture, 0x00E00080, color);
    return sub_80011180(ordering, (texture_page + 18) & 0xFFFF);
}

uint32 sub_80011130(uint32 ordering, uint32 position, uint32 texture, uint32 size, uint32 color)
{
    uint32 primitive, next, lane, mask;
    FUNCTION_MARKER(0x80011130, "SCUS_941.94");
    primitive = r_u32(0x800A36AC);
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
    w_u32(0x800A36AC, primitive + 20);
    return primitive;
}

uint32 sub_80011180(uint32 ordering, uint32 mode)
{
    uint32 primitive, next, lane, mask, page;
    FUNCTION_MARKER(0x80011180, "SCUS_941.94");
    primitive = r_u32(0x800A36AC);
    w_u32(primitive, 0x01000000);
    page = (mode & 0xFFFF) | 0xE1000000;
    w_u32(primitive + 4, page);
    lane = (ordering + 2) & 3;
    mask = (1u << (lane + 1)) - 1;
    next = (page & (0x00FFFFFFu >> (lane * 8))) |
        (r_masked_u32((ordering + 2) & ~3u, mask) << ((3 - lane) * 8));
    w_masked_u32((ordering + 2) & ~3u, (primitive << 8) >> ((3 - lane) * 8), mask);
    w_masked_u32(primitive, next >> 8, 7);
    w_u32(0x800A36AC, primitive + 8);
    return primitive;
}
