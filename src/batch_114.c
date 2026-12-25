#include "batch.h"

uint32 sub_8001631C(uint32 bytes)
{
    uint32 size, block, best = 0, available, flags;
    FUNCTION_MARKER(0x8001631C, "SCUS_941.94");
    size = (bytes + 15) & ~15u;
    block = r_u32(0x80036438);
    while (block) {
        flags = r_u32(block + 12);
        if (!(flags & 1)) {
            available = r_u32(block + 8);
            if (available >= size && (!best || available < r_u32(best + 8)))
                best = block;
        }
        block = r_u32(block + 4);
    }
    if (!best) return 0;
    gt_heap_block_split(best, size);
    flags = r_u32(best + 12);
    w_u32(best + 12, flags | 1);
    return best + 16;
}

uint32 sub_800168DC(void)
{
    FUNCTION_MARKER(0x800168DC, "SCUS_941.94");
    w_u8(0x800A42F0, 0);
    w_u32(0x80036440, 1);
    return 1;
}

uint32 sub_80016984(uint32 destination)
{
    FUNCTION_MARKER(0x80016984, "SCUS_941.94");
    return sub_80016A24(destination, 124);
}

uint32 sub_80016A24(uint32 destination, sint32 capacity)
{
    sint32 length;
    FUNCTION_MARKER(0x80016A24, "SCUS_941.94");
    if (!capacity) {
        w_u32(0x80036430, 22);
        return 0;
    }
    length = (sint32)gtmain_string_length(0x80036444);
    if (length >= capacity) {
        w_u32(0x80036430, 34);
        return 0;
    }
    w_u32(0x80036430, 0);
    if (!destination) {
        destination = sub_8001631C((uint32)capacity);
        if (!destination) {
            w_u32(0x80036430, 12);
            return 0;
        }
    }
    return gtmain_string_copy(destination, 0x80036444);
}
