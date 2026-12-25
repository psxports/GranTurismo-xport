#include "batch.h"

uint32 sub_8001055C(void)
{
    FUNCTION_MARKER(0x8001055C, "GTOS.EXE");
    w_u8(0x80081794, 3);
    return sub_80010450(2);
}

uint32 sub_80040D10(uint32 address, uint32 size)
{
    uint32 usable, block, span, flags;
    FUNCTION_MARKER(0x80040D10, "GTOS.EXE");
    usable = size < 16 ? 0 : size - 16;
    w_u32(0x80073ABC, address);
    w_u32(0x80073AB8, size);
    block = r_u32(0x80073ABC);
    span = r_u32(0x80073AB8);
    sub_8007BD58(block, 0, span);
    block = r_u32(0x80073ABC);
    flags = r_u32(block + 12);
    w_u32(block, 0);
    w_u32(block + 4, 0);
    w_u32(block + 8, usable);
    w_u32(block + 12, flags & ~1u);
    return block;
}

uint32 sub_80040D90(void)
{
    uint32 stack, reservation, end, size;
    FUNCTION_MARKER(0x80040D90, "GTOS.EXE");
    stack = r_u32(0x8004D924);
    reservation = r_u32(0x80073B5C);
    end = ((stack - reservation) & ~15u) | 0x80000000;
    size = end - 0x801B56D0;
    if ((sint32)size < 0) size = 0;
    return sub_80040D10(0x801B56D0, size);
}
