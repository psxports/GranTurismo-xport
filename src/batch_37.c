#include "batch.h"
#include "psx_gte.h"

sint32 sub_80038DD8(uint32 context)
{
    sint16 vector[2];
    sint32 left = r_s16(context), right = r_s16(context + 4);
    sint32 center = r_s16(context + 8), margin = r_s16(context + 14);
    sint32 depth = r_s16(context + 12), first, second;
    FUNCTION_MARKER(0x80038DD8, "GTOS.EXE");
    right = right - center + margin;
    vector[0] = left - center - margin;
    vector[1] = depth;
    sub_8003A49C(vector, vector);
    first = vector[0];
    second = vector[1];
    w_u16(context + 78, 0);
    w_u16(context + 76, second);
    w_u16(context + 80, -first);
    vector[0] = right;
    vector[1] = depth;
    sub_8003A49C(vector, vector);
    first = vector[0];
    second = vector[1];
    w_u16(context + 84, 0);
    w_u16(context + 88, 0);
    w_u16(context + 90, 0);
    w_u16(context + 92, 4096);
    w_u16(context + 82, -second);
    w_u16(context + 86, first);
    return 4096;
}

sint32 sub_80038E9C(uint32 context)
{
    sint16 vector[2];
    sint32 top = r_s16(context + 2), bottom = r_s16(context + 6);
    sint32 center = r_s16(context + 10), margin = r_s16(context + 16);
    sint32 depth = r_s16(context + 12), first, second;
    FUNCTION_MARKER(0x80038E9C, "GTOS.EXE");
    bottom = bottom - center + margin;
    vector[0] = top - center - margin;
    vector[1] = depth;
    sub_8003A49C(vector, vector);
    first = vector[0];
    second = vector[1];
    w_u16(context + 96, 0);
    w_u16(context + 98, second);
    w_u16(context + 100, -first);
    vector[0] = bottom;
    vector[1] = depth;
    sub_8003A49C(vector, vector);
    first = vector[0];
    second = vector[1];
    w_u16(context + 102, 0);
    w_u16(context + 108, 0);
    w_u16(context + 110, 0);
    w_u16(context + 112, -4096);
    w_u16(context + 104, -second);
    w_u16(context + 106, first);
    return -4096;
}

uint32 sub_80031524(uint32 context)
{
    uint32 right = r_u16(context + 4), left = r_u16(context);
    uint32 bottom = r_u16(context + 6), top = r_u16(context + 2);
    sint32 numerator, divisor, quotient, depth;
    uint32 result;
    sint64 square;
    FUNCTION_MARKER(0x80031524, "GTOS.EXE");
    w_u16(context + 18, right - left);
    w_u16(context + 20, bottom - top);
    sub_80038DD8(context);
    sub_80038E9C(context);
    depth = r_s16(context + 12);
    divisor = r_s16(context + 18);
    numerator = (sint32)((uint32)depth << 13);
    if (!divisor) gt_draft_exception(7);
    if (divisor == -1 && (uint32)numerator == 0x80000000) gt_draft_exception(6);
    quotient = numerator / divisor;
    square = (sint64)quotient * quotient;
    depth = r_u16(context + 12);
    w_u16(context + 118, 32767);
    w_u16(context + 116, ((sint16)depth >> 1) + 1);
    w_u32(context + 24, quotient);
    w_u32(context + 28, (uint32)((uint64)square >> 12));
    xport_gte_write_data(30, quotient);
    result = 31 - xport_gte_read_data(31);
    w_u32(context + 32, result);
    return result;
}
