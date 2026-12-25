#include "batch.h"

uint32 sub_80011090(uint32 ordering, uint32 corners, uint32 color)
{
    uint32 first, second, packet, lane, mask, next;
    sint32 x_first, y_first, x_second, y_second;
    FUNCTION_MARKER(0x80011090, "SCUS_941.94");
    first = r_u32(corners);
    second = r_u32(corners + 4);
    x_first = (sint16)first;
    y_first = (sint32)first >> 16;
    x_second = (sint16)second;
    y_second = (sint32)second >> 16;
    if (y_second < y_first) ++y_first;
    else ++y_second;
    packet = r_u32(0x800A36AC);
    w_u32(packet, 0x05000000);
    if (x_second < x_first) ++x_first;
    else ++x_second;
    w_u32(packet + 4, color ^ 0x29000000);
    w_u16(packet + 8, x_first);
    w_u16(packet + 10, y_first);
    w_u16(packet + 12, x_second);
    w_u16(packet + 14, y_first);
    w_u16(packet + 16, x_first);
    w_u16(packet + 18, y_second);
    w_u16(packet + 20, x_second);
    w_u16(packet + 22, y_second);
    lane = (ordering + 2) & 3;
    mask = (1u << (lane + 1)) - 1;
    next = ((uint32)x_second & (0x00FFFFFFu >> (lane * 8))) |
        (r_masked_u32((ordering + 2) & ~3u, mask) << ((3 - lane) * 8));
    w_masked_u32((ordering + 2) & ~3u, (packet << 8) >> ((3 - lane) * 8), mask);
    w_masked_u32(packet, next >> 8, 7);
    w_u32(0x800A36AC, packet + 24);
    return packet;
}

uint32 sub_800111EC(uint32 first, uint32 second, uint32 capacity)
{
    FUNCTION_MARKER(0x800111EC, "SCUS_941.94");
    w_u32(0x800A36B8, first);
    w_u32(0x800A36BC, second);
    w_u32(0x800A36A8, capacity);
    return 0x800A36B8;
}

uint32 sub_8001120C(uint32 mode)
{
    uint32 selected, description, width, index;
    sint32 x, y, w, h;
    FUNCTION_MARKER(0x8001120C, "SCUS_941.94");
    selected = mode & 7;
    description = 0x80036248 + selected * 20;
    w_u32(0x800A36D0, selected);
    width = r_u16(description);
    w_u16(0x800A36D8, 0);
    w_u16(0x800A36DA, 0);
    w_u32(0x800A36D4, width);
    w_u16(0x800A36DC, r_u16(description + 2));
    w_u16(0x800A36DE, r_u16(description + 4));
    w_u16(0x800A36E0, r_u16(description + 6));
    w_u16(0x800A36E2, r_u16(description + 8));
    w_u16(0x800A36E4, r_u16(description + 2));
    w_u16(0x800A36E6, r_u16(description + 4));
    if (mode & 0x20) SetVideoMode(1);
    for (index = 0; index < 2; ++index) {
        uint32 dimensions = 0x800A36D8 + index * 8;
        uint32 display = 0x800A36E8 + index * 20;
        uint32 drawing = 0x800A3710 + index * 92;
        x = r_s16(dimensions);
        y = r_s16(dimensions + 2);
        w = r_s16(dimensions + 4);
        h = r_s16(dimensions + 6);
        SetDefDispEnv((DISPENV *)psx_addr(display, sizeof(DISPENV)), x, y, w, h);
        x = r_s16(dimensions);
        y = r_s16(dimensions + 2);
        w = r_s16(dimensions + 4);
        h = r_s16(dimensions + 6);
        SetDefDrawEnv((DRAWENV *)psx_addr(drawing, sizeof(DRAWENV)), x, y, w, h);
        if (mode & 0x10) w_u8(display + 17, 1);
        if (mode & 8) w_u8(display + 16, 1);
        if (mode & 0x20) w_u16(display + 10, selected == 7 ? 16 : 24);
    }
    if (!(mode & 0x40)) {
        w_u32(0x800A37C8, 0);
        w_u32(0x800A37CC, 1);
    }
    w_u32(0x800A37D4, 1);
    return 1;
}

uint32 sub_80011C08(sint32 mode)
{
    FUNCTION_MARKER(0x80011C08, "SCUS_941.94");
    if (mode == 0) return sub_80012A94(r_u32(0x800A37C8));
    if (mode == 1) return sub_80012A94(r_u32(0x800A37CC));
    if (mode == 2) {
        sub_80012A94(0);
        sub_80012A94(1);
        return 0;
    }
    return mode < 2 ? 1 : 2;
}

uint32 sub_80011CA4(void)
{
    uint32 first, node, second, result = 0x800A37E4;
    FUNCTION_MARKER(0x80011CA4, "SCUS_941.94");
    first = r_u32(0x800A37E4);
    node = r_u32(0x800A37E0);
    second = r_u32(0x800A37E8);
    while (node) {
        uint32 first_count = r_u32(node + 12);
        uint32 second_count = r_u32(node + 12);
        w_u32(node + 24, first);
        w_u32(node + 16, first);
        w_u32(node + 20, second);
        node = r_u32(node + 4);
        result = first_count * 4;
        first += result;
        second += second_count * 4;
    }
    return result;
}
