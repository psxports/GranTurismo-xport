#include "batch.h"

static void gtmenu_vblank_native(void)
{
    (void)sub_800414E4();
}

uint32 gtmenu_vsync_callback_exchange(uint32 callback)
{
    PsxInterruptCallback native_callback = NULL;
    intptr previous;

    if (callback != 0) {
        if (callback != 0x800414E4u) {
            gt_draft_failure("GTMENU VSync callback token", callback);
        }
        native_callback = gtmenu_vblank_native;
    }
    previous = VSyncCallback(native_callback);
    if (!previous) {
        return 0;
    }
    if (previous == (intptr)gtmenu_vblank_native) {
        return 0x800414E4u;
    }
    gt_draft_failure("GTMENU previous VSync callback owner", 0x8004E580u);
}

sint32 sub_800406B8(sint32 mode)
{
    FUNCTION_MARKER(0x800406B8, "GTMENU.EXE");
    if (r_u32(0x8007B4E4u))
    {
        return -1;
    }
    w_u32(0x8007B4E4u, 1u);
    w_u32(0x800A87C4u, 0u);
    w_u32(0x800A87C8u, 0u);
    gtmenu_gpu_graph_reset(mode);
    w_u32(0x8007B4E0u, 0u);
    (void)VSyncCallback(gtmenu_vblank_native);
    return 0;
}

uint32 sub_800414E4(void)
{
    uint32 node;
    uint32 first;
    uint32 second;

    FUNCTION_MARKER(0x800414E4, "GTMENU.EXE");
    node = r_u32(0x8007B4E0u);
    while (node)
    {
        uint32 callback = r_u32(node + 8u);
        uint32 next = r_u32(node + 4u);
        switch (callback)
        {
        case 0u:
            break;
        case 0x80011E98u:
            gtmenu_sound_tick();
            break;
        case 0x80035FC0u:
            (void)sub_80035FC0();
            break;
        default:
            (void)gt_draft_unresolved_call(callback, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
            break;
        }
        node = next;
    }
    first = r_u32(0x800A87C4u);
    second = r_u32(0x800A87C8u);
    first += 1u;
    second += 1u;
    w_u32(0x800A87C4u, first);
    w_u32(0x800A87C8u, second);
    return first;
}
