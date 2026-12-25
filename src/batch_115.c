#include "batch.h"

uint32 sub_800167FC(uint32 start, uint32 size)
{
    uint32 usable, block, span, flags;
    FUNCTION_MARKER(0x800167FC, "SCUS_941.94");
    w_u32(0x80036438, start);
    w_u32(0x80036434, size);
    usable = size < 16 ? 0 : size - 16;
    block = r_u32(0x80036438);
    span = r_u32(0x80036434);
    sub_8007BD58(block, 0, span);
    block = r_u32(0x80036438);
    flags = r_u32(block + 12);
    w_u32(block, 0);
    w_u32(block + 4, 0);
    w_u32(block + 8, usable);
    w_u32(block + 12, flags & ~1u);
    return block;
}

uint32 sub_8001687C(void)
{
    uint32 stack, reservation, end, size;
    FUNCTION_MARKER(0x8001687C, "SCUS_941.94");
    stack = r_u32(0x8001E9BC);
    reservation = r_u32(0x8003643C);
    end = ((stack - reservation) & ~15u) | 0x80000000;
    size = end - 0x800A84A0;
    if ((sint32)size < 0) size = 0;
    return sub_800167FC(0x800A84A0, size);
}

uint32 sub_80011BE8(uint32 first, uint32 second, uint32 count)
{
    FUNCTION_MARKER(0x80011BE8, "SCUS_941.94");
    w_u32(0x800A37E0, 0);
    w_u32(0x800A37E4, first);
    w_u32(0x800A37E8, second);
    w_u32(0x800A37EC, 0);
    w_u32(0x800A37F0, count);
    return 0x800A37E0;
}

uint32 sub_800111C4_scus(uint32 first, uint32 second, uint32 count)
{
    FUNCTION_MARKER(0x800111C4, "SCUS_941.94");
    sub_80011BE8(first, second, count);
    return sub_80011C08(2);
}
