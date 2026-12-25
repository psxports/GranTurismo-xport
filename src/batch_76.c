#include "batch.h"

uint32 sub_80023C9C(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x80023C9C, "GTOS.EXE");
    for (row = 0; row < 8; ++row) {
        for (column = 0; column < 3; ++column) {
            if (r_u8(0x800816D8 + row * 4 + column) < 2) return 0;
        }
    }
    return 1;
}

uint32 sub_80023CF0(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x80023CF0, "GTOS.EXE");
    for (row = 0; row < 8; ++row) {
        for (column = 0; column < 3; ++column) {
            if (r_u8(0x800816D8 + row * 4 + column) < 4) return 0;
        }
    }
    return 1;
}

sint32 sub_80023B5C(void)
{
    FUNCTION_MARKER(0x80023B5C, "GTOS.EXE");
    w_u8(0x80076330, 255);
    w_u8(0x80076331, 0);
    if (sub_80023C9C() == 1) {
        w_u8(0x80076330, 0);
        w_u8(0x80076331, 1);
    }
    if (sub_80023CF0() == 1) {
        w_u8(0x80076330, 1);
        w_u8(0x80076331, 2);
    }
    return 0;
}

sint32 sub_80023BE0(void)
{
    FUNCTION_MARKER(0x80023BE0, "GTOS.EXE");
    sub_80019A3C();
    return -1;
}
