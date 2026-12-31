#include "game_runtime_bootstrap.h"
#include "game_native_assets.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx_spu.h"

void gtmain_load_image(void);
void gtmain_load_bios_kernel(void);
uint32 gtmain_launch_stack_bound(void);

uint32 sub_8007BD58(uint32 address, uint32 value, uint32 size)
{
    /* original occurrences
     * GTEND.EXE:0x8001D504
     * GTMAIN.EXE:0x8007BD58
     * GTMENU.EXE:0x800453A8
     * GTOS.EXE:0x80040E20
     * SCUS_941.94:0x8001623C
     */
    uint32 cursor = address;
    uint32 pattern = (value & 255u) * 0x01010101u;
    uint32 prefix;
    uint32 words;
    if (!size)
        return address;
    if (size < 4u)
    {
        while (size--)
            w_u8(cursor++, value);
        return address;
    }
    prefix = address & 3u;
    if (prefix)
    {
        w_masked_u32(address & ~3u, pattern, (15u << prefix) & 15u);
        prefix = 4u - prefix;
        address += prefix;
        size -= prefix;
    }
    cursor = address;
    words = size >> 2;
    while (words--)
    {
        w_u32(cursor, pattern);
        cursor += 4u;
    }
    if (size & 3u)
        w_masked_u32(cursor, pattern, (1u << (size & 3u)) - 1u);
    return address;
}

/* Original: GTMAIN.EXE:sub_8007C1D0. */ static uint32 gtmain_heap_initialize(uint32 address, uint32 size)
{
    FUNCTION_MARKER(0x8007C1D0, "GTMAIN.EXE");
    return gt_runtime_heap_initialize(address, size, 0x800B1AA8);
}

uint32 gt_runtime_heap_initialize(uint32 address, uint32 size, uint32 state)
{
    uint32 available = size < 16u ? 0u : size - 16u;
    uint32 flags, fill_address, fill_size;
    w_u32(state + 4, address);
    w_u32(state, size);
    fill_address = r_u32(state + 4);
    fill_size = r_u32(state);
    sub_8007BD58(fill_address, 0u, fill_size);
    address = r_u32(state + 4);
    flags = r_u32(address + 12u);
    w_u32(address, 0u);
    w_u32(address + 4u, 0u);
    w_u32(address + 8u, available);
    w_u32(address + 12u, flags & ~1u);
    return address;
}

static const GT_RUNTIME_BOOTSTRAP_PROFILE gtmain_runtime_bootstrap_profile = {0x801FB733, 0x8008F1D8, 0x800B1B4C, 0x800C0BF0, 0x800B1B50, gtmain_heap_initialize};

/* Original: GTMAIN.EXE:sub_8007BC84. */ uint32 sub_8007BC84(void)
{
    FUNCTION_MARKER(0x8007BC84, "GTMAIN.EXE");
    return gt_runtime_bootstrap(&gtmain_runtime_bootstrap_profile);
}

uint32 gt_runtime_bootstrap(const GT_RUNTIME_BOOTSTRAP_PROFILE *profile)
{
    (void)gt_runtime_heap_reset(profile);
    return gt_runtime_environment_reset(profile->clear_byte, profile->enabled_word);
}

uint32 sub_80019EC0(uint32 argument0, uint32 argument1)
{
    FUNCTION_MARKER(0x80019EC0, "GTMAIN.EXE");
    gtmain_runtime_finalize();
    return gt_draft_8001A068();
}

void gtmain_native_run(uint32 argc, uint32 argv)
{
    uint32 cursor = 0x801FB724u;
    uint32 result;
    gtmain_load_image();
    gt_native_disc_mount();
    /* The original launcher bound is only needed by CRT heap sizing */
    w_u32(0x8008F1D8u, gtmain_launch_stack_bound());
    w_u32(0x8008F204u, 0x8008B848u - 0x80010000u);
    w_u32(0x8008F20Cu, 0x800B38F4u - 0x8008F1E0u);
    w_u32(0x8008F214u, 0x801FB724u - 0x800B38F4u);
    /* PSLZ leaves these arguments at the decoded GTMAIN entry */
    w_u32(0x8008F218u, argc);
    w_u32(0x8008F21Cu, argv);
    do
    {
        cursor -= 4u;
        w_u32(cursor, 0u);
    } while (cursor >= 0x800B38F4u);
    sub_8007BC84();
    result = sub_80019EC0(argc, argv);
    /* TODO Translate the original exit/destructor path */
    gt_draft_unresolved_call(0x80082928u, result, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
}

void gtmain_native_main(void)
{
    gtmain_native_run(2, 0x8000FFFF);
}

/* Original: GTMAIN.EXE:sub_8007C250. */ uint32 gtmain_heap_reset(void)
{
    FUNCTION_MARKER(0x8007C250, "GTMAIN.EXE");
    return gt_runtime_heap_reset(&gtmain_runtime_bootstrap_profile);
}

uint32 gt_runtime_heap_reset(const GT_RUNTIME_BOOTSTRAP_PROFILE *profile)
{
    uint32 start = (profile->heap_floor & ~15u) | 0x80000000u;
    uint32 end_limit = r_u32(profile->memory_end);
    uint32 reserved = r_u32(profile->reserved_bytes);
    uint32 end = ((end_limit - reserved) & ~15u) | 0x80000000u;
    uint32 size = end - start;
    if ((sint32)size < 0)
        size = 0u;
    return profile->initialize(start, size);
}

uint32 gtmain_heap_alloc(uint32 bytes)
{
    uint32 size, block, best = 0, available, flags;
    FUNCTION_MARKER(0x8007C330, "GTMAIN.EXE");
    size = (bytes + 15) & ~15;
    block = r_u32(0x800B1AAC);
    while (block)
    {
        flags = r_u32(block + 12);
        if (!(flags & 1))
        {
            available = r_u32(block + 8);
            if (available >= size && (!best || available < r_u32(best + 8)))
                best = block;
        }
        block = r_u32(block + 4);
    }
    if (!best)
        return 0;
    gt_heap_block_split(best, size);
    flags = r_u32(best + 12);
    w_u32(best + 12, flags | 1);
    return best + 16;
}
