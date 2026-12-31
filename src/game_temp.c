#include "batch.h"
#include "game_temp.h"
#include <string.h>

typedef struct
{
    uint32 previous, end, size, guard;
} GT_TEMP_HEADER;

/* largest live set: font input and pixels with two allocation headers */
#define GT_TEMP_CAPACITY (65536u + 2u * sizeof(GT_TEMP_HEADER))
static union
{
    uint64 alignment;
    uint8 bytes[GT_TEMP_CAPACITY];
} gt_temp_pool;
static uint32 gt_temp_used, gt_temp_peak, gt_temp_depth;

void *gt_temp_acquire(uint32 bytes)
{
    GT_TEMP_HEADER header;
    uint32 extent;
    if (!bytes || bytes > GT_TEMP_CAPACITY - sizeof(header))
        gt_draft_failure("temporary pool extent", bytes);
    extent = (bytes + sizeof(header) + 15u) & ~15u;
    if (extent > GT_TEMP_CAPACITY - gt_temp_used)
        gt_draft_failure("temporary pool exhausted", bytes);
    header.previous = gt_temp_used;
    header.end = gt_temp_used + extent;
    header.size = bytes;
    header.guard = 0x47545450u;
    memcpy(gt_temp_pool.bytes + gt_temp_used, &header, sizeof(header));
    gt_temp_used = header.end;
    ++gt_temp_depth;
    if (gt_temp_peak < gt_temp_used)
        gt_temp_peak = gt_temp_used;
    return gt_temp_pool.bytes + header.previous + sizeof(header);
}

void gt_temp_release(void *buffer)
{
    GT_TEMP_HEADER header;
    uintptr base = (uintptr)gt_temp_pool.bytes, address = (uintptr)buffer;
    uint32 offset;
    if (address < base + sizeof(header) || address >= base + GT_TEMP_CAPACITY)
        gt_draft_failure("temporary pool pointer", 0);
    offset = (uint32)(address - base - sizeof(header));
    memcpy(&header, gt_temp_pool.bytes + offset, sizeof(header));
    if (!gt_temp_depth || header.guard != 0x47545450u || header.previous != offset || header.end != gt_temp_used)
        gt_draft_failure("temporary pool release order", offset);
    memset(gt_temp_pool.bytes + offset, 0xDD, gt_temp_used - offset);
    gt_temp_used = offset;
    --gt_temp_depth;
}

void gt_temp_require_empty(void)
{
    if (gt_temp_used || gt_temp_depth)
        gt_draft_failure("temporary pool overlay lifetime", gt_temp_used);
}
