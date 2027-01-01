#include <stdio.h>
#include <string.h>

#include "game_services.h"
#include "game_state.h"
#include "psx_gte.h"

/* GTMAIN.EXE 80082A88 */
/* GTMENU.EXE 80044AFC */
uint64 int64_negate(uint64 value)
{
    return 0 - value;
}

/* GTMAIN.EXE 80082AA8 */
uint64 uint64_divide(uint64 numerator, uint64 denominator, uint64 *remainder)
{
    uint64 quotient;
    if (!denominator)
    {
        arithmetic_failure(7);
        return 0;
    }
    /* The original normalized unsigned division produces the quotient and optional remainder */
    quotient = numerator / denominator;
    if (remainder)
        *remainder = numerator % denominator;
    return quotient;
}

/* GTMAIN.EXE 8001E4A8 */
sint64 int64_divide(sint64 numerator, sint64 denominator, uint32 caller_link)
{
    uint64 first = numerator, second = denominator, quotient;
    uint32 negative = 0;
    if (!second)
    {
        printf("Division by Zero, called by %08X\n", caller_link);
        return 0;
    }
    if (numerator < 0)
    {
        first = int64_negate(first);
        negative ^= 1;
    }
    if (denominator < 0)
    {
        second = int64_negate(second);
        negative ^= 1;
    }
    quotient = uint64_divide(first, second, NULL);
    if (negative)
        quotient = int64_negate(quotient);
    /* Preserve the original wrapping result for INT64_MIN divided by minus one */
    return quotient;
}

/* original fixed-point samples shared by the race and menu images */
static const sint16 angle_samples[4096] = {
#include "angle_samples.inc"
};

sint32 angle_sin(uint32 angle)
{
    return angle_samples[angle & 4095];
}

sint32 angle_cos(uint32 angle)
{
    return angle_samples[angle + 1024 & 4095];
}

static uint32 math_asr(uint32 value, uint32 shift)
{
    shift &= 31;
    if (!shift)
        return value;
    return value >> shift | ((value & 0x80000000) ? (~0u << (32 - shift)) : 0u);
}

/* GTMAIN.EXE 8006A5FC */
uint32 model_translation(const uint32 *vector_nullable)
{
    uint32 first = 0, second = 0, third = 0;
    if (vector_nullable)
    {
        first = vector_nullable[0];
        second = vector_nullable[1];
        gte_ctc2(first, 5);
        third = vector_nullable[2];
        gte_ctc2(second, 6);
        gte_ctc2(third, 7);
    }
    else
    {
        gte_ctc2(0, 5);
        gte_ctc2(0, 6);
        gte_ctc2(0, 7);
    }
    /* Readbacks retain the words just written without intervening GTE operations */
    geometry_workspace.origin[0] = first;
    geometry_workspace.origin[1] = second;
    geometry_workspace.origin[2] = third;
    return second;
}

/* GTMAIN.EXE 8006AFBC */
/* GTMENU.EXE 80031294 */
uint32 fixed_sqrt(uint32 value, uint32 fractional_bits)
{
    uint32 count, root = 0, trial = 0, remainder = 0, index;
    if (!value)
        return 0;
    if (value & 0x80000000)
        count = 16;
    else
    {
        /* Preserve LZCS and LZCR through the existing shared runtime */
        xport_gte_write_data(30, value);
        count = ((31 - xport_gte_read_data(31) & ~1u) + 2) >> 1;
    }
    value <<= 32 - count - count & 31;
    for (index = 0; index < count; ++index)
    {
        root *= 2;
        remainder = (remainder * 4 | value >> 30) - (trial * 2 + 1);
        trial *= 2;
        value *= 4;
        if (!(remainder & 0x80000000))
        {
            ++root;
            trial += 2;
        }
        else
            remainder += trial + 1;
    }
    for (index = 0; index < fractional_bits; ++index)
    {
        trial *= 2;
        remainder = remainder * 4 - (trial + 1);
        root *= 2;
        if (!(remainder & 0x80000000))
        {
            ++root;
            trial += 2;
        }
        else
            remainder += trial + 1;
    }
    return root;
}

/* GTMAIN.EXE 8006B0A8 */
void vector_lerp(uint32 out[3], const uint32 first[3], const uint32 second[3], sint32 fraction)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint64 product = (sint64)fraction * ((sint32)(second[axis] - first[axis]));
        out[axis] = first[axis] + (uint32)(product >> 12);
    }
}

/* GTMAIN.EXE 8006B134 */
/* GTOS.EXE 8002CEA4 */
/* GTMENU.EXE 80032F54 */
sint32 model_rotation(ROTATION *matrix, sint16 x, sint16 y, sint16 z)
{
    sint32 sy = angle_sin(y), sx = angle_sin(x);
    sint32 cx = angle_cos(x), cy = angle_cos(y);
    sint32 sz = angle_sin(z), cz = angle_cos(z);
    uint32 a = math_asr((uint32)(sx * -sy), 12);
    uint32 b = math_asr((uint32)(cx * -sy), 12);
    uint32 c = math_asr((uint32)(sx * cy), 12);
    uint32 d = math_asr((uint32)(cx * cy), 12);
    uint32 first, second, third;
    gte_ctc2(cx, 0);
    gte_ctc2((uint16)a, 1);
    gte_ctc2((uint32)cy << 16, 2);
    gte_ctc2(0u - sx, 3);
    gte_ctc2(b, 4);
    gte_lwc2(0, (uint16)cz);
    gte_lwc2(1, sz);
    xport_gte_execute(0x486012);
    gte_lwc2(2, (uint16)-sz);
    gte_lwc2(3, cz);
    matrix->v[2] = (sint16)c;
    first = xport_gte_read_data(9);
    second = xport_gte_read_data(10);
    third = xport_gte_read_data(11);
    matrix->v[0] = (sint16)first;
    matrix->v[3] = (sint16)second;
    xport_gte_execute(0x48E012);
    matrix->v[6] = (sint16)third;
    matrix->v[5] = (sint16)sy;
    matrix->v[8] = (sint16)d;
    first = xport_gte_read_data(9);
    second = xport_gte_read_data(10);
    third = xport_gte_read_data(11);
    matrix->v[1] = (sint16)first;
    matrix->v[4] = (sint16)second;
    matrix->v[7] = (sint16)third;
    return first;
}

/* GTMAIN.EXE 8006B244 */
sint32 angles_lerp(sint16 out[3], const sint16 first[3], const sint16 second[3], sint32 fraction)
{
    uint32 result[3], index;
    const uint32 order[3] = {1, 0, 2};
    for (index = 0; index < 3; ++index)
    {
        uint32 component = order[index];
        uint32 a = first[component];
        uint32 difference = math_asr((second[component] - a) << 20, 20);
        result[component] = a + math_asr(difference * fraction, 12);
    }
    out[1] = (sint16)result[1];
    out[0] = (sint16)result[0];
    out[2] = (sint16)result[2];
    return result[2];
}

/* GTMAIN.EXE 8006B2CC */
/* GTOS.EXE 8002CFB4 */
/* GTMENU.EXE 80033064 */
uint32 model_rotate_vector(uint32 out[3], const ROTATION *matrix, const uint32 vector[3])
{
    uint32 value[3], sum[3], index, result;
    for (index = 0; index < 5; ++index)
    {
        gte_ctc2(matrix->word[index], index);
    }
    for (index = 0; index < 3; ++index)
    {
        value[index] = vector[index];
    }
    gte_lwc2(0, value[0] & 4095 | (value[1] & 4095) << 16);
    gte_lwc2(1, value[2] & 4095);
    value[0] = math_asr(value[0], 12);
    value[1] = math_asr(value[1], 12);
    xport_gte_execute(0x486012);
    value[2] = math_asr(value[2], 12);
    for (index = 0; index < 3; ++index)
    {
        sum[index] = xport_gte_read_data(9 + index);
    }
    gte_lwc2(0, value[0] & 4095 | (value[1] & 4095) << 16);
    gte_lwc2(1, value[2] & 4095);
    value[0] = math_asr(value[0], 12);
    value[1] = math_asr(value[1], 12);
    xport_gte_execute(0x406012);
    value[2] = math_asr(value[2], 12);
    for (index = 0; index < 3; ++index)
    {
        sum[index] += xport_gte_read_data(25 + index);
    }
    gte_lwc2(0, value[0] & 65535 | value[1] << 16);
    gte_lwc2(1, value[2]);
    xport_gte_execute(0x406012);
    for (index = 0; index < 3; ++index)
    {
        value[index] = xport_gte_read_data(25 + index) << 12;
    }
    result = value[1];
    for (index = 0; index < 3; ++index)
    {
        out[index] = sum[index] + value[index];
    }
    return result;
}

/* GTMAIN.EXE 8006B474 */
/* GTOS.EXE 8002F0F8 */
void vector_subtract(uint32 out[3], const uint32 first[3], const uint32 second[3])
{
    uint32 result[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        result[i] = first[i] - second[i];
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        out[i] = result[i];
    }
}

/* GTMAIN.EXE 8006B4AC */
sint32 vector_narrow(sint16 out[3], const uint32 vector[3])
{
    uint32 value[3], magnitude = 0, index;
    sint32 shift;
    for (index = 0; index < 3; ++index)
    {
        value[index] = vector[index];
        magnitude |= (value[index] & 0x80000000) ? 0 - value[index] : value[index];
    }
    /* Preserve LZCS and LZCR through the existing shared runtime */
    xport_gte_write_data(30, magnitude);
    shift = 19 - xport_gte_read_data(31);
    for (index = 0; index < 3; ++index)
    {
        out[index] = (sint16)(shift >= 0 ? math_asr(value[index], shift) : value[index] << ((0u - shift) & 31));
    }
    return shift;
}

void rotation_load(const ROTATION *matrix, uint32 reg)
{
    uint32 index;
    for (index = 0; index < 5; ++index)
    {
        gte_ctc2(matrix->word[index], reg + index);
    }
}

static void matrix_read_column(uint32 column[3])
{
    column[0] = xport_gte_read_data(9);
    column[1] = xport_gte_read_data(10);
    column[2] = xport_gte_read_data(11);
}

static void matrix_store_column(ROTATION *out, uint32 column_index, const uint32 column[3])
{
    for (uint32 row = 0; row < 3; ++row)
    {
        out->v[row * 3 + column_index] = (sint16)column[row];
    }
}

/* GTMAIN.EXE 80070320 */
/* GTOS.EXE 8003190C */
/* GTMENU.EXE 800372B0 */
sint32 matrix_multiply(ROTATION *out, const ROTATION *left, const ROTATION *right)
{
    uint32 first[3], second[3], third[3];
    uint32 r0, r1, r2, r3, r4;
    rotation_load(left, 0);
    r0 = right->word[0];
    r3 = right->word[3];
    r1 = right->word[1];
    gte_lwc2(0, r0 & 65535 | r1 & 0xFFFF0000);
    gte_lwc2(1, r3);
    xport_gte_execute(0x486012);
    r2 = right->word[2];
    matrix_read_column(first);
    gte_lwc2(0, r0 >> 16 | r2 << 16);
    gte_lwc2(1, r3 >> 16);
    xport_gte_execute(0x486012);
    r4 = right->word[4];
    matrix_read_column(second);
    gte_lwc2(0, r1 & 65535 | r2 & 0xFFFF0000);
    gte_lwc2(1, r4);
    xport_gte_execute(0x486012);
    matrix_store_column(out, 0, first);
    matrix_store_column(out, 1, second);
    matrix_read_column(third);
    matrix_store_column(out, 2, third);
    return third[0];
}

/* GTMAIN.EXE 80070410 */
void vector_add(uint32 out[3], const uint32 first[3], const uint32 second[3])
{
    uint32 sum[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        sum[i] = first[i] + second[i];
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        out[i] = sum[i];
    }
}

/* GTMAIN.EXE 8007070C */
/* GTOS.EXE 8002E6B8 */
/* GTMENU.EXE 80034718 */
uint32 matrix_bind_negated_axes(const ROTATION *matrix)
{
    uint32 word1 = matrix->word[1], word0 = matrix->word[0];
    uint32 result, word4;
    gte_ctc2(word0, 0);
    gte_ctc2((word1 ^ 0xFFFF0000) + 65536, 1);
    result = (0 - matrix->word[2]) & 65535 | (0 - (matrix->word[2] >> 16)) << 16;
    gte_ctc2(result, 2);
    word4 = matrix->word[4];
    gte_ctc2(matrix->word[3], 3);
    gte_ctc2(word4, 4);
    return result;
}

/* GTMAIN.EXE 800708E8 */
/* GTOS.EXE 80031B9C */
/* GTMENU.EXE 80037540 */
sint32 matrix_scale_gte(ROTATION *out, const ROTATION *matrix, uint16 scale)
{
    uint32 first[3], second[3], third[3];
    rotation_load(matrix, 0);
    gte_lwc2(0, scale);
    gte_lwc2(1, 0);
    xport_gte_execute(0x486012);
    gte_lwc2(4, 0);
    gte_lwc2(5, scale);
    gte_lwc2(2, (uint32)scale << 16);
    gte_lwc2(3, 0);
    matrix_read_column(first);
    xport_gte_execute(0x48E012);
    matrix_store_column(out, 0, first);
    matrix_read_column(second);
    xport_gte_execute(0x496012);
    matrix_store_column(out, 1, second);
    matrix_read_column(third);
    matrix_store_column(out, 2, third);
    return third[0];
}

/* GTMAIN.EXE 800709A8 */
/* GTOS.EXE 80031C5C */
/* GTMENU.EXE 80037600 */
void matrix_shift(ROTATION *out, const ROTATION *matrix, sint32 shift)
{
    uint32 values[9], index, count;
    if (!shift && out == matrix)
        return;
    for (index = 0; index < 9; ++index)
    {
        values[index] = matrix->v[index];
    }
    count = (shift < 0 ? 0u - shift : (uint32)shift) & 31;
    for (index = 0; index < 9; ++index)
    {
        uint32 value = values[index];
        if (shift < 0)
            value <<= count;
        else if (count)
            value = value >> count | ((value & 0x80000000) ? (~0u << (32 - count)) : 0u);
        out->v[index] = (sint16)value;
    }
}

/* GTMAIN.EXE 80070A60 */
/* GTOS.EXE 80031860 */
/* GTMENU.EXE 80037204 */
uint32 matrix_transpose(ROTATION *out, const ROTATION *matrix)
{
    if (out == matrix)
        return (uint16)matrix->v[7];
    for (uint32 i = 0; i < 9; ++i)
    {
        out->v[i] = matrix->v[i % 3 * 3 + i / 3];
    }
    return (uint16)out->v[8];
}

static void rotate_packed(uint32 xy, uint32 z, uint32 result[3])
{
    gte_lwc2(0, xy);
    gte_lwc2(1, z);
    xport_gte_execute(0x486012);
    matrix_read_column(result);
}

void rotate_direction(sint16 vector[3], const uint32 matrix[5])
{
    uint32 result[3];
    for (uint32 i = 0; i < 5; ++i)
    {
        gte_ctc2(matrix[i], i);
    }
    rotate_packed((uint16)vector[0] | (uint32)(uint16)vector[1] << 16, (uint16)vector[2], result);
    for (uint32 i = 0; i < 3; ++i)
    {
        vector[i] = (sint16)result[i];
    }
}

/* GTMAIN.EXE 80070B0C */
/* GTOS.EXE 80031F14 */
/* GTMENU.EXE 800378B8 */
sint32 matrix_rotate_short(MODEL_VECTOR *out, const ROTATION *matrix, const MODEL_VECTOR *vector)
{
    uint32 result[3];
    rotation_load(matrix, 0);
    rotate_packed(vector->xy, vector->z, result);
    out->xy = (uint16)result[0] | result[1] << 16;
    out->z = result[2];
    return result[1];
}

__declspec(noreturn) void game_failure(const char *boundary, uint32 address);

/* GTMAIN.EXE 80041980 */
sint32 menu_range_index(sint32 start, sint32 end, sint32 value, sint32 count)
{
    sint32 span = end - (uint32)start;
    uint32 upper = count - 1u;
    sint32 numerator, index;
    if (!span)
        return 0;
    numerator = (value - (uint32)start) * upper;
    if (span == -1 && (uint32)numerator == 0x80000000)
        game_failure("Original MIPS BREAK6 signed division overflow", 0x800419CC);
    index = numerator / span;
    if (index < 0)
        index = 0;
    if (index >= count)
        index = upper;
    return index;
}

const sint16 circle_height[4097] = {
#include "circle_height.inc"
};

/* GTMAIN.EXE 8006C4AC */
/* GTMENU.EXE 80037134 */
/* GTOS.EXE 80031790 */
sint32 matrix_angles(sint16 output[3], const ROTATION *matrix)
{
    sint32 result, magnitude, roll = 0, first, second;
    result = angle_asin(matrix->v[5]);
    output[0] = (sint16)result;
    magnitude = matrix->v[7];
    if (magnitude < 0)
        magnitude = -magnitude;
    if (!(magnitude < 4096 ? circle_height[magnitude] : 0))
    {
        first = (sint16)(0 - (uint32)((uint16)matrix->v[1]));
        second = (sint16)(0 - (uint32)((uint16)matrix->v[7]));
    }
    else
    {
        roll = angle_atan(matrix->v[3], matrix->v[4]);
        first = matrix->v[2];
        second = matrix->v[8];
    }
    result = angle_atan(first, second);
    output[1] = (sint16)result;
    output[2] = (sint16)roll;
    return result;
}
