#include "batch.h"
#include <stdio.h>

sint32 sub_80024D30(sint32 button, sint32 action, uint32 mapping)
{
    uint32 offset, upper, lower, previous;
    sint32 result = 1;
    FUNCTION_MARKER(0x80024D30, "GTOS.EXE");
    switch (button) {
    case 3: offset = 3; break;
    case 4: offset = 4; break;
    case 5: offset = 5; break;
    case 6: offset = 8; break;
    case 7: offset = 6; break;
    case 8: offset = 7; break;
    case 9: offset = 0; break;
    case 10: offset = 1; break;
    default: result = 0; break;
    }
    if (result) {
        if ((button == 3 || button == 4) && r_u8(mapping + 3) >= 16) {
            upper = r_u8(mapping + 14) >> 4;
            lower = r_u8(mapping + 14) & 15;
            w_u8(mapping + 13, 0);
            w_u8(mapping + 3, upper);
            w_u8(mapping + 4, lower);
        }
        previous = r_u8(mapping + offset);
        sub_80024C20(action, previous, mapping);
        w_u8(mapping + offset, action);
    }
    printf((const char *)psx_addr(0x8004C5A4, 13), button, action);
    return result;
}

sint32 sub_80024EB8(sint32 kind, sint32 direction, uint32 mapping)
{
    uint32 mode;
    FUNCTION_MARKER(0x80024EB8, "GTOS.EXE");
    if (kind != 2) return 0;
    mode = r_u8(mapping + 2);
    w_u8(mapping + 2, mode == 16 ? 7 : 16);
    return 1;
}

uint32 sub_80024F00(sint32 original, sint32 replacement, uint32 mapping)
{
    uint32 previous, result;
    sint32 mapped;
    FUNCTION_MARKER(0x80024F00, "GTOS.EXE");
    previous = r_u8(mapping + 3);
    mapped = sub_8002460C(original);
    if (previous == mapped) {
        result = sub_8002460C(replacement);
        w_u8(mapping + 3, result);
        return result;
    }
    previous = r_u8(mapping + 4);
    mapped = sub_8002460C(original);
    if (previous == mapped) {
        result = sub_8002460C(replacement);
        w_u8(mapping + 4, result);
        return result;
    }
    result = r_u8(mapping + 5);
    if (result == original) { w_u8(mapping + 5, replacement); return result; }
    result = r_u8(mapping + 8);
    if (result == original) { w_u8(mapping + 8, replacement); return result; }
    result = r_u8(mapping + 6);
    if (result == original) { w_u8(mapping + 6, replacement); return result; }
    result = r_u8(mapping + 7);
    if (result == original) { w_u8(mapping + 7, replacement); return result; }
    result = r_u8(mapping);
    if (result == original) { w_u8(mapping, replacement); return result; }
    result = r_u8(mapping + 1);
    if (result == original) w_u8(mapping + 1, replacement);
    return result;
}
