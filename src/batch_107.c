#include "batch.h"

uint32 sub_80041DA4(uint32 bytes)
{
    uint32 size, block, best = 0, available, flags;
    FUNCTION_MARKER(0x80041DA4, "GTOS.EXE");
    size = (bytes + 15) & ~15u;
    block = r_u32(0x80073ABC);
    while (block) {
        if (!(r_u32(block + 12) & 1)) {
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
