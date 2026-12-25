#include "batch.h"

sint32 sub_8002CEA4(uint32 matrix, sint16 yaw, sint16 pitch, sint16 roll)
{
    uint32 yaw_entry, pitch_entry, roll_entry, first, second, third, result;
    sint32 sin_yaw, cos_yaw, sin_pitch, cos_pitch, sin_roll, cos_roll;
    sint32 yaw_pitch, forward_pitch, forward_yaw;
    FUNCTION_MARKER(0x8002CEA4, "GTOS.EXE");
    yaw_entry = 0x8004FB58u + ((uint32)yaw & 4095u) * 2u;
    pitch_entry = 0x8004FB58u + ((uint32)pitch & 4095u) * 2u;
    sin_pitch = r_s16(pitch_entry);
    sin_yaw = r_s16(yaw_entry);
    cos_yaw = r_s16(yaw_entry + 2048u);
    cos_pitch = r_s16(pitch_entry + 2048u);
    yaw_pitch = (sin_yaw * -sin_pitch) >> 12u;
    forward_pitch = (cos_yaw * -sin_pitch) >> 12u;
    roll_entry = 0x8004FB58u + ((uint32)roll & 4095u) * 2u;
    sin_roll = r_s16(roll_entry);
    cos_roll = r_s16(roll_entry + 2048u);
    forward_yaw = (sin_yaw * cos_pitch) >> 12u;
    xport_gte_write_control(0u, cos_yaw);
    xport_gte_write_control(1u, (uint16)yaw_pitch);
    xport_gte_write_control(2u, (uint32)cos_pitch << 16u);
    xport_gte_write_control(3u, -sin_yaw);
    xport_gte_write_control(4u, forward_pitch);
    xport_gte_write_data(0u, (uint16)cos_roll);
    xport_gte_write_data(1u, sin_roll);
    xport_gte_execute(0x486012u);
    xport_gte_write_data(2u, (uint16)-sin_roll);
    xport_gte_write_data(3u, cos_roll);
    w_u16(matrix + 4u, forward_yaw);
    first = xport_gte_read_data(9u);
    second = xport_gte_read_data(10u);
    third = xport_gte_read_data(11u);
    w_u16(matrix, first);
    w_u16(matrix + 6u, second);
    xport_gte_execute(0x48E012u);
    w_u16(matrix + 12u, third);
    w_u16(matrix + 10u, sin_pitch);
    w_u16(matrix + 16u, (cos_yaw * cos_pitch) >> 12u);
    result = xport_gte_read_data(9u);
    second = xport_gte_read_data(10u);
    third = xport_gte_read_data(11u);
    w_u16(matrix + 2u, result);
    w_u16(matrix + 8u, second);
    w_u16(matrix + 14u, third);
    return (sint32)result;
}

uint32 sub_8002D0C8(uint32 object, uint32 parent)
{
    uint32 matrix = object + 160u, result;
    FUNCTION_MARKER(0x8002D0C8, "GTOS.EXE");
    sub_80031790(object + 132u, object + 140u);
    result = gtmain_matrix_transpose((uint8 *)psx_addr(matrix, 18u),
        (const uint8 *)psx_addr(object + 140u, 18u));
    if (parent)
        result = (uint32)gtmain_matrix_multiply((uint8 *)psx_addr(matrix, 18u),
            (const uint8 *)psx_addr(parent, 20u), (const uint8 *)psx_addr(matrix, 20u));
    return result;
}

uint32 sub_8002D130(uint32 destination, uint32 source)
{
    uint32 first, second, third, fourth;
    FUNCTION_MARKER(0x8002D130, "GTOS.EXE");
    gtmain_render_view_bind(destination, source);
    first = r_u32(source + 120u);
    second = r_u32(source + 124u);
    third = r_u32(source + 128u);
    w_u32(destination + 44u, first);
    w_u32(destination + 48u, second);
    w_u32(destination + 52u, third);
    first = r_u32(source + 160u);
    second = r_u32(source + 164u);
    third = r_u32(source + 168u);
    fourth = r_u32(source + 172u);
    w_u32(destination + 64u, first);
    w_u32(destination + 68u, second);
    w_u32(destination + 72u, third);
    w_u32(destination + 76u, fourth);
    first = r_u32(source + 176u);
    w_u32(destination + 80u, first);
    return first;
}

uint32 sub_8002E720(uint32 ordering, uint32 offset, uint32 top_left, uint32 bottom_right)
{
    uint32 primitive, next;
    FUNCTION_MARKER(0x8002E720, "GTOS.EXE");
    primitive = r_u32(0x8007A024u);
    w_u32(primitive, 0x03000000u);
    w_u32(primitive + 4u, top_left | 0xE3000000u);
    w_u32(primitive + 8u, bottom_right | 0xE4000000u);
    w_u32(primitive + 12u, offset | 0xE5000000u);
    next = r_masked_u32(ordering, 7u);
    w_masked_u32(ordering, primitive, 7u);
    w_masked_u32(primitive, next, 7u);
    w_u32(0x8007A024u, primitive + 16u);
    return primitive;
}

uint32 sub_8002E7D0(uint32 index)
{
    uint32 strings;
    FUNCTION_MARKER(0x8002E7D0, "GTOS.EXE");
    strings = r_u32(0x801B16E0u);
    return sub_80038DB8(strings, index);
}

uint32 sub_8002E7FC(uint32 ordering, uint32 endpoints, uint32 color)
{
    uint32 first, second, primitive, next;
    FUNCTION_MARKER(0x8002E7FC, "GTOS.EXE");
    first = r_u32(endpoints);
    second = r_u32(endpoints + 4u);
    primitive = r_u32(0x8007A024u);
    w_u32(primitive, 0x03000000u);
    w_u32(primitive + 4u, color ^ 0x41000000u);
    w_u32(primitive + 8u, first);
    w_u32(primitive + 12u, second);
    next = r_masked_u32(ordering, 7u);
    w_masked_u32(ordering, primitive, 7u);
    w_masked_u32(primitive, next, 7u);
    w_u32(0x8007A024u, primitive + 16u);
    return primitive;
}

uint32 sub_8002E84C(uint32 destination, uint32 source)
{
    FUNCTION_MARKER(0x8002E84C, "GTOS.EXE");
    return gtend_memory_copy(destination, source, 386u);
}

uint32 sub_8002F00C(sint32 expected, uint32 category, uint32 selection, uint32 archive)
{
    uint32 record, offset;
    FUNCTION_MARKER(0x8002F00C, "GTOS.EXE");
    record = gtmain_parts_record(category, selection, archive);
    offset = r_u8(0x800525FDu + category);
    return expected == r_s16(record + offset);
}

sint32 sub_8002F06C(uint32 category, uint32 selection, uint32 archive)
{
    uint32 record, offset;
    FUNCTION_MARKER(0x8002F06C, "GTOS.EXE");
    record = gtmain_parts_record(category, selection, archive);
    offset = r_u8(0x80052615u + category);
    return r_s8(record + offset);
}

uint32 sub_8002F0A8(uint32 category, uint32 selection, uint32 archive)
{
    uint32 record, offset;
    FUNCTION_MARKER(0x8002F0A8, "GTOS.EXE");
    record = gtmain_parts_record(category, selection, archive);
    offset = r_u8(0x8005262Du + category);
    return record + offset;
}

uint32 sub_8002F0E0(uint32 base, uint32 category)
{
    uint32 offset;
    FUNCTION_MARKER(0x8002F0E0, "GTOS.EXE");
    offset = r_u16(0x8005267Au + (category << 1u));
    return base + offset;
}
