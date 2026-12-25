#include "batch.h"

sint32 sub_80031790(uint32 output, uint32 matrix)
{
    sint32 result, magnitude, branch, roll = 0, first, second;
    uint32 a, b;
    FUNCTION_MARKER(0x80031790, "GTOS.EXE");
    result = sub_80038F60(r_s16(matrix + 10));
    w_u16(output, result);
    magnitude = r_s16(matrix + 14);
    if (magnitude < 0) magnitude = -magnitude;
    branch = magnitude < 4096 ? r_s16(0x8006D67C + (uint32)magnitude * 2) : 0;
    if (!branch) {
        a = r_u16(matrix + 2);
        b = r_u16(matrix + 14);
        first = (sint16)(0 - a);
        second = (sint16)(0 - b);
    } else {
        first = r_s16(matrix + 6);
        second = r_s16(matrix + 8);
        roll = sub_80038FE4(first, second);
        first = r_s16(matrix + 4);
        second = r_s16(matrix + 16);
    }
    result = sub_80038FE4(first, second);
    w_u16(output + 2, result);
    w_u16(output + 4, roll);
    return result;
}
