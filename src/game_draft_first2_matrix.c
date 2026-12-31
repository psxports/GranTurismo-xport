#include "game_first2_registry.h"
#include "psx_gte.h"

static void gtmain_matrix_load(uint32 matrix)
{
    uint32 index;
    for (index = 0u; index < 5u; ++index)
    {
        gte_ctc2(r_u32(matrix + index * 4u), index);
    }
}

static void gtmain_matrix_read_column(uint32 column[3])
{
    column[0] = xport_gte_read_data(9u);
    column[1] = xport_gte_read_data(10u);
    column[2] = xport_gte_read_data(11u);
}

static void gtmain_matrix_store_column(uint32 out, uint32 column_index, const uint32 column[3])
{
    w_u16(out + column_index * 2u, (uint16)column[0]);
    w_u16(out + column_index * 2u + 6u, (uint16)column[1]);
    w_u16(out + column_index * 2u + 12u, (uint16)column[2]);
}

sint32 gtmain_matrix_multiply(uint32 out, uint32 left, uint32 right)
{
    /* original occurrences
     * GTMAIN.EXE:0x80070320
     * GTOS.EXE:0x8003190C
     */
    uint32 first[3], second[3], third[3];
    uint32 r0, r1, r2, r3, r4;
    gtmain_matrix_load(left);
    r0 = r_u32(right);
    r3 = r_u32(right + 12u);
    r1 = r_u32(right + 4u);
    gte_lwc2(0u, (r0 & 65535u) | (r1 & 0xFFFF0000u));
    gte_lwc2(1u, r3);
    xport_gte_execute(0x486012u);
    r2 = r_u32(right + 8u);
    gtmain_matrix_read_column(first);
    gte_lwc2(0u, (r0 >> 16) | (r2 << 16));
    gte_lwc2(1u, r3 >> 16);
    xport_gte_execute(0x486012u);
    r4 = r_u32(right + 16u);
    gtmain_matrix_read_column(second);
    gte_lwc2(0u, (r1 & 65535u) | (r2 & 0xFFFF0000u));
    gte_lwc2(1u, r4);
    xport_gte_execute(0x486012u);
    gtmain_matrix_store_column(out, 0u, first);
    gtmain_matrix_store_column(out, 1u, second);
    gtmain_matrix_read_column(third);
    gtmain_matrix_store_column(out, 2u, third);
    return (sint32)third[0];
}

/* Original: GTMAIN.EXE:sub_80070410. */ uint32 gtmain_vector_add(uint32 out, uint32 first, uint32 second)
{
    uint32 a[3], b[3], index;
    for (index = 0u; index < 3u; ++index)
        a[index] = r_u32(first + index * 4u);
    for (index = 0u; index < 3u; ++index)
        b[index] = r_u32(second + index * 4u);
    for (index = 0u; index < 3u; ++index)
        w_u32(out + index * 4u, a[index] + b[index]);
    return out;
}

uint32 gtmain_matrix_bind_negated_axes(uint32 matrix)
{
    /* original occurrences
     * GTMAIN.EXE:0x8007070C
     * GTOS.EXE:0x8002E6B8
     */
    uint32 word1 = r_u32(matrix + 4u), word0 = r_u32(matrix);
    uint32 word2, result, word4, word3;
    gte_ctc2(word0, 0u);
    gte_ctc2((word1 ^ 0xFFFF0000u) + 65536u, 1u);
    word2 = r_u32(matrix + 8u);
    result = ((0u - word2) & 65535u) | ((0u - (word2 >> 16)) << 16);
    gte_ctc2(result, 2u);
    word4 = r_u32(matrix + 16u);
    word3 = r_u32(matrix + 12u);
    gte_ctc2(word3, 3u);
    gte_ctc2(word4, 4u);
    return result;
}

sint32 gtmain_matrix_scale_gte(uint32 out, uint32 matrix, uint16 scale)
{
    /* original occurrences
     * GTMAIN.EXE:0x800708E8
     * GTOS.EXE:0x80031B9C
     */
    uint32 first[3], second[3], third[3];
    gtmain_matrix_load(matrix);
    gte_lwc2(0u, scale);
    gte_lwc2(1u, 0u);
    xport_gte_execute(0x486012u);
    gte_lwc2(4u, 0u);
    gte_lwc2(5u, scale);
    gte_lwc2(2u, (uint32)scale << 16);
    gte_lwc2(3u, 0u);
    gtmain_matrix_read_column(first);
    xport_gte_execute(0x48E012u);
    gtmain_matrix_store_column(out, 0u, first);
    gtmain_matrix_read_column(second);
    xport_gte_execute(0x496012u);
    gtmain_matrix_store_column(out, 1u, second);
    gtmain_matrix_read_column(third);
    gtmain_matrix_store_column(out, 2u, third);
    return (sint32)third[0];
}

void gtmain_matrix_shift(uint32 out, uint32 matrix, sint32 shift)
{
    /* original occurrences
     * GTMAIN.EXE:0x800709A8
     * GTOS.EXE:0x80031C5C
     */
    uint32 values[9], index, count;
    if (!shift && out == matrix)
        return;
    for (index = 0u; index < 9u; ++index)
        values[index] = (uint32)(sint32)(sint16)r_u16(matrix + index * 2u);
    count = (shift < 0 ? 0u - (uint32)shift : (uint32)shift) & 31u;
    for (index = 0u; index < 9u; ++index)
    {
        uint32 value = values[index];
        if (shift < 0)
            value <<= count;
        else if (count)
            value = (value >> count) | ((value & 0x80000000u) ? (~0u << (32u - count)) : 0u);
        w_u16(out + index * 2u, (uint16)value);
    }
}

uint32 gtmain_matrix_transpose(uint32 out, uint32 matrix)
{
    /* original occurrences
     * GTMAIN.EXE:0x80070A60
     * GTOS.EXE:0x80031860
     */
    uint32 value, other;
    if (out != matrix)
    {
        value = r_u16(matrix);
        w_u16(out, (uint16)value);
        value = r_u16(matrix + 6u);
        w_u16(out + 2u, (uint16)value);
        value = r_u16(matrix + 12u);
        w_u16(out + 4u, (uint16)value);
        value = r_u16(matrix + 2u);
        w_u16(out + 6u, (uint16)value);
        value = r_u16(matrix + 8u);
        w_u16(out + 8u, (uint16)value);
        value = r_u16(matrix + 14u);
        w_u16(out + 10u, (uint16)value);
        value = r_u16(matrix + 4u);
        w_u16(out + 12u, (uint16)value);
        value = r_u16(matrix + 10u);
        w_u16(out + 14u, (uint16)value);
        value = r_u16(matrix + 16u);
        w_u16(out + 16u, (uint16)value);
    }
    else
    {
        /* The original alias branch retains each element in place */
        other = r_u16(matrix + 2u);
        value = r_u16(matrix + 6u);
        w_u16(out + 2u, (uint16)other);
        w_u16(out + 6u, (uint16)value);
        other = r_u16(matrix + 4u);
        value = r_u16(matrix + 12u);
        w_u16(out + 4u, (uint16)other);
        w_u16(out + 12u, (uint16)value);
        other = r_u16(matrix + 10u);
        value = r_u16(matrix + 14u);
        w_u16(out + 10u, (uint16)other);
        w_u16(out + 14u, (uint16)value);
    }
    return value;
}

sint32 gtmain_matrix_rotate_short(uint32 out, uint32 matrix, uint32 vector)
{
    /* original occurrences
     * GTMAIN.EXE:0x80070B0C
     * GTOS.EXE:0x80031F14
     */
    uint32 result;
    gtmain_matrix_load(matrix);
    gte_lwc2(0u, r_u32(vector));
    gte_lwc2(1u, r_u32(vector + 4u));
    xport_gte_execute(0x486012u);
    w_u32(out, xport_gte_read_data(9u));
    result = xport_gte_read_data(10u);
    w_u32(out + 4u, xport_gte_read_data(11u));
    w_u16(out + 2u, (uint16)result);
    return (sint32)result;
}
