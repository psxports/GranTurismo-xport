#include "batch.h"

sint32 sub_8003043C(void)
{
    FUNCTION_MARKER(0x8003043C, "GTOS.EXE");
    return r_s16(0x801B16CCu);
}

uint32 sub_8003044C(uint32 index)
{
    uint32 table;
    FUNCTION_MARKER(0x8003044C, "GTOS.EXE");
    table = r_u32(0x801B16D8u);
    return gtend_packed_bytes_entry(table, index) + 1u;
}

sint32 sub_8002BBA0(uint32 name)
{
    sint32 count, index;
    FUNCTION_MARKER(0x8002BBA0, "GTOS.EXE");
    count = sub_8003043C();
    for (index = 0; index < count; ++index) {
        uint32 candidate = sub_8003044C((uint32)index);
        if (!gtmain_string_compare(name, candidate)) return index;
    }
    return -1;
}

sint32 sub_800307FC(uint32 name)
{
    sint32 count, index;
    FUNCTION_MARKER(0x800307FC, "GTOS.EXE");
    count = sub_8002F17C();
    for (index = 0; index < count; ++index) {
        uint32 candidate = sub_80038DAC((uint32)index);
        if (!gtmain_string_compare(name, candidate)) return index;
    }
    return -1;
}

sint32 sub_8002C0DC(uint32 index)
{
    uint32 name;
    FUNCTION_MARKER(0x8002C0DC, "GTOS.EXE");
    name = r_u32(0x8004FAD8u + (index << 2u));
    return sub_800307FC(name);
}

static void gtos_outline_line(uint32 packet, uint32 command, sint32 x0, sint32 y0, sint32 x1, sint32 y1)
{
    w_masked_u32(packet, packet + 16u, 7u);
    w_u8(packet + 3u, 3u);
    w_u32(packet + 4u, command);
    w_u16(packet + 8u, x0);
    w_u16(packet + 10u, y0);
    w_u16(packet + 12u, x1);
    w_u16(packet + 14u, y1);
}

uint32 sub_8002CB00(uint32 ordering, uint32 bounds, uint32 color)
{
    uint32 first_point, second_point, first, last, cursor, next, command;
    sint32 x0, y0, x1, y1, temporary;
    FUNCTION_MARKER(0x8002CB00, "GTOS.EXE");
    first_point = r_u32(bounds);
    second_point = r_u32(bounds + 4u);
    x0 = (sint16)first_point;
    y0 = (sint32)first_point >> 16u;
    x1 = (sint16)second_point;
    y1 = (sint32)second_point >> 16u;
    if (x1 < x0) { temporary = x0; x0 = x1; x1 = temporary; }
    if (y1 < y0) { temporary = y0; y0 = y1; y1 = temporary; }
    first = r_u32(0x8007A024u);
    command = color ^ 0x41000000u;
    last = first;
    if (x0 == x1 || y0 == y1) {
        w_u32(first, 0x03000000u);
        w_u32(first + 4u, command);
        w_u16(first + 8u, x0);
        w_u16(first + 10u, y0);
        w_u16(first + 12u, x1);
        w_u16(first + 14u, y1);
        cursor = first + 16u;
    } else {
        gtos_outline_line(first, command, x0, y0, x1, y0);
        last = first + 16u;
        gtos_outline_line(last, command, x0, y1, x1, y1);
        cursor = last + 16u;
        if (y1 - y0 >= 2) {
            ++y0;
            --y1;
            gtos_outline_line(cursor, command, x0, y0, x0, y1);
            last = cursor + 16u;
            gtos_outline_line(last, command, x1, y0, x1, y1);
            cursor = last + 16u;
        }
    }
    next = r_masked_u32(ordering, 7u);
    w_masked_u32(ordering, first, 7u);
    w_masked_u32(last, next, 7u);
    w_u32(0x8007A024u, cursor);
    return last;
}

uint32 sub_8002CC74(uint32 section)
{
    uint32 vertices, normals, cursor, group;
    FUNCTION_MARKER(0x8002CC74, "GTOS.EXE");
    vertices = r_u16(section + 40u);
    normals = r_u16(section + 42u);
    cursor = section + 80u;
    w_u32(section, cursor);
    cursor += vertices << 3u;
    w_u32(section + 4u, cursor);
    cursor += normals << 3u;
    for (group = 0u; group < 8u; ++group) {
        uint32 count, stride;
        w_u32(section + 8u + 4u * group, cursor);
        count = r_u16(section + 44u + 2u * group);
        stride = r_u16(0x8004C9B8u + 2u * group);
        cursor += count * stride;
    }
    return cursor;
}

uint32 sub_8002CCEC(uint32 section, uint32 page)
{
    uint32 group, bits = (page & 31u) << 16u;
    FUNCTION_MARKER(0x8002CCEC, "GTOS.EXE");
    for (group = 4u; group < 8u; ++group) {
        uint32 cursor, count, stride, index;
        cursor = r_u32(section + 8u + 4u * group);
        count = r_u16(section + 44u + 2u * group);
        stride = r_u16(0x8004C9B8u + 2u * group);
        for (index = 0u; index < count; ++index) {
            uint32 material = r_u32(cursor + 20u);
            w_u32(cursor + 20u, (material & 0xFFE0FFFFu) | bits);
            cursor += stride;
        }
    }
    return 0u;
}

uint32 sub_8002CD78(uint32 bundle, uint32 page)
{
    uint32 count, cursor, index, result;
    FUNCTION_MARKER(0x8002CD78, "GTOS.EXE");
    count = r_u16(bundle + 60u);
    cursor = bundle + (count << 3u) + 64u;
    for (index = 0u; index < count; ++index) {
        w_u32(bundle + 68u + 8u * index, cursor);
        cursor = sub_8002CC74(cursor);
    }
    gtmain_model_distances_square(bundle + 60u);
    w_u32(bundle + 56u, cursor);
    result = gtmain_model_materials_relocate(cursor);
    for (index = 0u; index < count; ++index) {
        sub_8002CCEC(r_u32(bundle + 68u + 8u * index), page);
        result = (index + 1u) << 3u;
    }
    return result;
}

uint32 sub_8002CE68(uint32 state)
{
    FUNCTION_MARKER(0x8002CE68, "GTOS.EXE");
    sub_8007BD58(state, 0u, 40u);
    w_u16(state + 20u, 4096u);
    w_u16(state + 28u, 4096u);
    w_u16(state + 36u, 4096u);
    return 4096u;
}
