#include "batch.h"
#include "psx_spu.h"
#include <string.h>

static void gtos_vblank(void)
{
    uint32 node = r_u32(0x800736A0u);
    while (node) {
        uint32 callback = r_u32(node + 8u), next = r_u32(node + 4u);
        /* TODO Dispatch translated GTOS frame callbacks */
        if (callback == 0x80010154u) {
            sub_80010154();
        } else if (callback) gt_draft_unresolved_call(callback, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        node = next;
    }
    w_u32(0x8007AA24u, r_u32(0x8007AA24u) + 1u);
    w_u32(0x8007AA28u, r_u32(0x8007AA28u) + 1u);
}

uint32 sub_8003A6F0(uint32 mode)
{
    FUNCTION_MARKER(0x8003A6F0, "GTOS.EXE");
    if (r_u32(0x800736A4u)) return 0xFFFFFFFFu;
    w_u32(0x800736A4u, 1u);
    w_u32(0x8007AA24u, 0u);
    w_u32(0x8007AA28u, 0u);
    ResetGraph(mode);
    w_u32(0x800736A0u, 0u);
    VSyncCallback(gtos_vblank);
    return 0u;
}

static PsxEventCallback gtos_frame_event_resolve(uint32 callback)
{
    switch (callback) {
    case 0: return NULL;
    case 0x8003A774: return sub_8003A774;
    case 0x8003A794: return sub_8003A794;
    case 0x8003A7B4: return sub_8003A7B4;
    case 0x8003A7D4: return sub_8003A7D4;
    case 0x8003A7F4: return sub_8003A7F4;
    case 0x8003A814: return sub_8003A814;
    case 0x8003A834: return sub_8003A834;
    case 0x8003A854: return sub_8003A854;
    default: gt_draft_failure("GTOS event callback adapter", callback);
    }
}

uint32 sub_8003A874(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8003A874, "GTOS.EXE");
    for (index = 0; index < 8; ++index) {
        uint32 row = 0x800736AC + index * 12;
        uint32 event_class = r_u32(row), specification = r_u32(row + 4);
        uint32 callback = r_u32(row + 8);
        uint32 event = sub_8003BA00(event_class, specification, 0x1000, gtos_frame_event_resolve(callback));
        w_u32(0x8007AA00 + index * 4, event);
    }
    return 16;
}

void sub_8003A8F8(uint32 node)
{
    uint32 current, previous = 0, link = 0x800736A0, priority;
    FUNCTION_MARKER(0x8003A8F8, "GTOS.EXE");
    gt_native_critical_enter();
    current = r_u32(link); priority = r_u32(node + 12);
    while (current) {
        if (priority < r_u32(current + 12)) break;
        previous = current; current = r_u32(current + 4);
    }
    w_u32(node, previous); w_u32(node + 4, current);
    if (previous) { link = previous + 4; w_u32(previous + 4, node); }
    if (current) w_u32(current, node);
    w_u32(link, node);
    gt_native_critical_exit();
}

void gtos_saved_data_init(uint32 buffer)
{
    uint32 checksum;
    if (SpuSetTransferStartAddr(0x2000) != 0x2000)
        gt_draft_failure("GTOS saved state SPU transfer address", 0x8003B9C0);
    if (SpuSetTransferMode(0) != 0 || spu_transfer_failed())
        gt_draft_failure("GTOS saved state SPU transfer mode", 0x8003B9D8);
    /* read completion callbacks remain TODO for nonzero guest tokens */
    if (r_u32(0x8007414Cu))
        gt_draft_failure("GTOS saved state SPU read callback", 0x80045330);
    if (spu_download(0x2000, psx_addr(buffer, 0xB3C0), 0xB3C0) != 1)
        gt_draft_failure("GTOS saved state SPU read", 0x80045330);
    checksum = gtmain_data_checksum(buffer, 0xB398u);
    if (r_u32(buffer) != 0x47546F73u || r_u32(buffer + 0xB398u) != checksum) {
        memset(psx_addr(buffer, 0xB3C0u), 0, 0xB3C0u);
        w_u32(buffer, 0x47546F73u);
    }
}
