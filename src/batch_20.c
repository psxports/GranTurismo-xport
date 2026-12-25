#include "batch.h"

uint32 sub_80013AA8(uint32 archive, uint32 name, uint32 index)
{
    FUNCTION_MARKER(0x80013AA8, "GTOS.EXE");
    return sub_80013564(archive, index, name);
}

sint32 sub_80013C50(void)
{
    uint32 state;
    sint32 count;
    FUNCTION_MARKER(0x80013C50, "GTOS.EXE");
    state = r_u32(0x80078588);
    count = r_s8(state + 256);
    if (count <= 0) return -1;
    w_u8(state + 256, count - 1);
    return 0;
}

uint32 sub_80013CAC(uint32 mode)
{
    uint32 state;
    FUNCTION_MARKER(0x80013CAC, "GTOS.EXE");
    state = r_u32(0x80078588);
    w_u8(state + 258, mode);
    return state;
}

uint32 sub_800148C8(void)
{
    FUNCTION_MARKER(0x800148C8, "GTOS.EXE");
    w_u8(0x8004DC71, 1);
    return 1;
}

void sub_800148D8(void)
{
    FUNCTION_MARKER(0x800148D8, "GTOS.EXE");
    w_u8(0x8004DC71, 0);
}

void sub_80014DB4(void)
{
    FUNCTION_MARKER(0x80014DB4, "GTOS.EXE");
    w_u8(0x801A7FE1, 0);
}

uint32 sub_80014DC0(void)
{
    FUNCTION_MARKER(0x80014DC0, "GTOS.EXE");
    w_u8(0x801A7FE1, 1);
    return 1;
}

uint32 sub_80017CCC(void)
{
    FUNCTION_MARKER(0x80017CCC, "GTOS.EXE");
    w_u8(0x800762A4, 24);
    w_u8(0x800762A5, 0);
    return 0;
}

uint32 sub_80017CE8(void)
{
    FUNCTION_MARKER(0x80017CE8, "GTOS.EXE");
    w_u8(0x800762A5, 1);
    w_u8(0x800762A4, 24);
    return 0;
}

uint32 sub_80017D08(void)
{
    uint32 count;
    FUNCTION_MARKER(0x80017D08, "GTOS.EXE");
    count = r_u8(0x800762A4) - 1u;
    w_u8(0x800762A4, count);
    return (sint32)(count << 24) < 1 ? 7 : 0;
}

uint32 sub_80017D3C(void)
{
    FUNCTION_MARKER(0x80017D3C, "GTOS.EXE");
    w_u8(0x800762A4, 24);
    return 0;
}
