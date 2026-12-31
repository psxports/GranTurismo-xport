#include "batch.h"

uint32 sub_8004526C(uint32 allocation)
{
    uint32 block = allocation - 16u;
    uint32 result;
    uint32 previous;

    FUNCTION_MARKER(0x8004526C, "GTMENU.EXE");
    result = r_u32(allocation - 4u) & 0xFFFFFFFEu;
    previous = r_u32(allocation - 16u);
    w_u32(allocation - 4u, result);
    while (previous)
    {
        result = r_u32(previous + 12u) & 1u;
        if (result)
        {
            break;
        }
        block = previous;
        previous = r_u32(previous);
    }
    for (;;)
    {
        uint32 next = r_u32(block + 4u);

        if (!next)
        {
            return result;
        }
        result = r_u32(next + 12u) & 1u;
        if (result)
        {
            return result;
        }
        result = gt_heap_block_merge_next(block, result);
    }
}

uint32 sub_800452F8(uint32 bytes)
{
    uint32 size = (bytes + 15u) & 0xFFFFFFF0u;
    uint32 block;
    uint32 best = 0u;
    uint32 flags;

    FUNCTION_MARKER(0x800452F8, "GTMENU.EXE");
    block = r_u32(0x8007B62Cu);
    while (block)
    {
        flags = r_u32(block + 12u);
        if (!(flags & 1u))
        {
            uint32 available = r_u32(block + 8u);

            if (available >= size && (!best || available < r_u32(best + 8u)))
            {
                best = block;
            }
        }
        block = r_u32(block + 4u);
    }
    if (!best)
    {
        return 0u;
    }
    (void)gt_heap_block_split(best, size);
    flags = r_u32(best + 12u);
    w_u32(best + 12u, flags | 1u);
    return best + 16u;
}
