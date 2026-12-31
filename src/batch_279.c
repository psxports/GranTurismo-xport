#include "batch.h"

uint32 sub_8003EDC0(uint32 context)
{
    sint16 vector[2], depth;
    sint32 left, right, center, margin, first, second;
    FUNCTION_MARKER(0x8003EDC0, "GTMENU.EXE");
    left = r_s16(context);
    right = r_s16(context + 4);
    center = r_s16(context + 8);
    margin = r_s16(context + 14);
    depth = r_s16(context + 12);
    right = right - center + margin;
    vector[0] = (sint16)(left - center - margin);
    vector[1] = depth;
    (void)sub_80040550(vector, vector);
    first = vector[0]; second = vector[1];
    w_u16(context + 78, 0);
    w_u16(context + 76, second);
    w_u16(context + 80, -first);
    vector[0] = (sint16)right;
    vector[1] = depth;
    (void)sub_80040550(vector, vector);
    first = vector[0]; second = vector[1];
    w_u16(context + 84, 0);
    w_u16(context + 88, 0);
    w_u16(context + 90, 0);
    w_u16(context + 92, 4096);
    w_u16(context + 82, -second);
    w_u16(context + 86, first);
    return 4096;
}

uint32 sub_8003EE84(uint32 context)
{
    sint16 vector[2], depth;
    sint32 top, bottom, center, margin, first, second;
    FUNCTION_MARKER(0x8003EE84, "GTMENU.EXE");
    top = r_s16(context + 2);
    bottom = r_s16(context + 6);
    center = r_s16(context + 10);
    margin = r_s16(context + 16);
    depth = r_s16(context + 12);
    bottom = bottom - center + margin;
    vector[0] = (sint16)(top - center - margin);
    vector[1] = depth;
    (void)sub_80040550(vector, vector);
    first = vector[0]; second = vector[1];
    w_u16(context + 96, 0);
    w_u16(context + 98, second);
    w_u16(context + 100, -first);
    vector[0] = (sint16)bottom;
    vector[1] = depth;
    (void)sub_80040550(vector, vector);
    first = vector[0]; second = vector[1];
    w_u16(context + 102, 0);
    w_u16(context + 108, 0);
    w_u16(context + 110, 0);
    w_u16(context + 112, 0xF000);
    w_u16(context + 104, -second);
    w_u16(context + 106, first);
    return 0xFFFFF000;
}

uint32 sub_80040550(sint16 output[2], const sint16 input[2])
{
    sint32 x, y;
    uint32 length = 0;
    FUNCTION_MARKER(0x80040550, "GTMENU.EXE");
    x = input[0]; y = input[1];
    if (x || y) {
        sint32 ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
        sint32 maximum = ax >= ay ? ax : ay, numerator, divisor;
        while (maximum < 4096) {
            maximum *= 2; x *= 2; y *= 2;
        }
        length = gtmain_fixed_sqrt((uint32)x * (uint32)x + (uint32)y * (uint32)y, 0);
        divisor = (sint32)length;
        numerator = x * 4096;
        if (!divisor) {
            gt_draft_exception(7);
        }
        if (divisor == -1 && numerator == (-2147483647 - 1)) {
            gt_draft_exception(6);
        }
        x = numerator / divisor;
        numerator = y * 4096;
        if (!divisor) {
            gt_draft_exception(7);
        }
        if (divisor == -1 && numerator == (-2147483647 - 1)) {
            gt_draft_exception(6);
        }
        y = numerator / divisor;
    }
    output[0] = (sint16)x;
    output[1] = (sint16)y;
    return length;
}
