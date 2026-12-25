#include "batch.h"

uint32 sub_80045488(uint32 pointer, uint32 bytes)
{
    uint32 aligned;
    uint32 old_size;
    uint32 block;
    uint32 next;
    uint32 replacement;

    FUNCTION_MARKER(0x80045488, "GTMENU.EXE");
    if (!pointer) {
        return gtmenu_heap_alloc(bytes);
    }
    aligned = (bytes + 15) & 0xFFFFFFF0;
    old_size = r_u32(pointer - 8);
    block = pointer - 16;
    if (old_size == aligned) {
        return pointer;
    }
    if (aligned > old_size) {
        next = r_u32(pointer - 12);
        if (!next || (r_u32(next + 12) & 1) ||
            old_size + r_u32(next + 8) + 16 < aligned) {
            replacement = gtmenu_heap_alloc(aligned);
            if (!replacement) {
                return 0;
            }
            gtend_memory_copy(replacement, block + 16, old_size);
            return replacement;
        }
        gt_heap_block_merge_next(block, 0);
    }
    gt_heap_block_split(block, aligned);
    return pointer;
}
