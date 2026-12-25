#include "batch.h"

uint32 sub_8003B9C0(uint32 address)
{
    FUNCTION_MARKER(0x8003B9C0, "GTOS.EXE");
    w_u32(0x8007412C, address >> 3);
    return address;
}

uint32 sub_8003D600(uint32 spu_address, uint32 source, uint32 bytes, uint32 empty_result)
{
    uint32 count, span;
    FUNCTION_MARKER(0x8003D600, "GTOS.EXE");
    if (!bytes) return empty_result;
    sub_8003B9C0(spu_address);
    sub_8003B9D8(0);
    /* this SDK variant caps writes before rounding the DMA source span */
    count = bytes > 0x7EFF0 ? 0x7EFF0 : bytes;
    span = (count + 63) & ~63u;
    SpuWrite(psx_addr(source, span), count);
    return (uint32)SpuIsTransferCompleted(1);
}
