#include "batch.h"
#include "game_gpu_queue.h"
#include "xport_trace.h"
#include <stdio.h>

static const GT_GPU_GRAPH_PROFILE gtmain_graph_profile = {
    0x800B24B4u, 0x800B246Cu, 0x80088DB4u, 0x8008B7D8u,
    0x8008EEFCu, 0x8008EF1Cu, gtmain_gpu_device_reset
};

static const GT_GPU_GRAPH_PROFILE gtend_graph_profile = {
    0x8004091Cu, 0x800408D4u, 0x8001C4ECu, 0x800237E0u,
    0x80024E30u, 0x80024E50u, sub_8001C4EC
};

uint32 gt_gpu_graph_reset(uint32 mode, const GT_GPU_GRAPH_PROFILE *profile)
{
    uint32 selected = mode & 7u;
    uint32 state = profile->state;
    uint32 graph_type;
    uint16 width;
    uint32 table;
    uint32 callback;
    sint32 result;

    if (selected == 0u || selected == 3u || selected == 5u) {
        if (selected != 5u) {
            uint32 format = profile->init_format;
            (void)printf(psx_addr(format, gtmain_string_length(format) + 1u),
                (unsigned)profile->table, (unsigned)state);
        }
        (void)gtmain_gpu_bytes_fill(state, 0, 128);
        (void)ResetCallback();
        gtmain_bios_gpu_link(r_u32(state - 8u) & 0x00FFFFFFu);
        result = profile->reset(mode);
        w_u8(state, (uint8)result);
        graph_type = r_u8(state);
        w_u8(state + 1u, 1);
        width = r_u16(state + 128u + graph_type * 4u);
        graph_type = r_u8(state);
        w_u16(state + 4u, width);
        w_u16(state + 6u, r_u16(state + 140u + graph_type * 4u));
        (void)gtmain_gpu_bytes_fill(state + 16u, 255, 92);
        (void)gtmain_gpu_bytes_fill(state + 108u, 255, 20);
        return r_u8(state);
    }
    if (r_u8(state + 2u) >= 2u) {
        callback = r_u32(state - 4u);
        if (callback != profile->printf_token) {
            gt_draft_failure("GPU graph reset diagnostic callback", callback);
        }
        {
            uint32 format = profile->reset_format;
            (void)printf(psx_addr(format, gtmain_string_length(format) + 1u),
                (int)(sint32)mode);
        }
    }
    table = r_u32(state - 8u);
    callback = r_u32(table + 52u);
    if (callback != profile->reset_token ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU graph reset driver binding", table);
    }
    return (uint32)profile->reset(1);
}

/* Original: GTMAIN.EXE:sub_80086778. */
uint32 gtmain_graph_reset(uint32 mode)
{
    return gt_gpu_graph_reset(mode, &gtmain_graph_profile);
}

uint32 gtend_80019eb0(uint32 mode)
{
    return gt_gpu_graph_reset(mode, &gtend_graph_profile);
}

static uint32 *native_frame_node;
static uint32 vblank_dispatching;

void gtmain_native_frame_callback_insert(uint32 *node)
{
    uint32 previous = 0u, current;
    /* TODO Bind nested nodes and mutations during mixed VBlank dispatch */
    if (!node || native_frame_node || vblank_dispatching)
        gt_draft_failure("GTMAIN native VBlank node lifetime", 0x8007A608u);
    EnterCriticalSectionPSX();
    current = r_u32(0x800B1A20u);
    while (current) {
        if (node[3] < r_u32(current + 12u)) break;
        previous = current;
        current = r_u32(current + 4u);
    }
    node[0] = previous;
    node[1] = current;
    native_frame_node = node;
    ExitCriticalSection();
}

void gtmain_native_frame_callback_remove(uint32 *node)
{
    if (!node || native_frame_node != node || vblank_dispatching)
        gt_draft_failure("GTMAIN native VBlank node removal", 0x8007B6E4u);
    EnterCriticalSectionPSX();
    native_frame_node = NULL;
    ExitCriticalSection();
}

void gtmain_native_frame_guest_removed(uint32 node, uint32 previous, uint32 next)
{
    if (!native_frame_node) return;
    /* TODO Bind mutations during mixed VBlank dispatch */
    if (vblank_dispatching)
        gt_draft_failure("GTMAIN mixed VBlank list mutation", 0x8007B6E4u);
    if (native_frame_node[0] == node) native_frame_node[0] = previous;
    if (native_frame_node[1] == node) native_frame_node[1] = next;
}

static void native_frame_node_dispatch(uint32 previous, uint32 next)
{
    if (native_frame_node && native_frame_node[0] == previous &&
        native_frame_node[1] == next) {
        uint32 callback = native_frame_node[2];
        if (callback == 0x8006F124u) gtmain_frame_vblank();
        else if (callback)
            gt_draft_failure("GTMAIN native VBlank callback identity", callback);
    }
}

static void vblank_callback_dispatch(uint32 token)
{
    if (token == 0x80019EE8u) { sub_80019EE8(); return; }
    if (token == 0x8006F124u) { gtmain_frame_vblank(); return; }
    /* TODO Bind remaining original no-argument VBlank callback identities */
    gt_draft_failure("GTMAIN VBlank callback target", token);
}

/* Original: GTMAIN.EXE:sub_8007B650. */ static uint32 gtmain_vblank(void)
{
    uint32 node = r_u32(0x800B1A20u), previous = 0u;
    uint32 first_ticks, second_ticks;
    vblank_dispatching = 1u;
    while (node) {
        native_frame_node_dispatch(previous, node);
        uint32 callback = r_u32(node + 8u);
        uint32 next = r_u32(node + 4u);
        if (callback) vblank_callback_dispatch(callback);
        previous = node;
        node = next;
    }
    native_frame_node_dispatch(previous, 0u);
    first_ticks = r_u32(0x800C0A88u);
    second_ticks = r_u32(0x800C0A8Cu);
    w_u32(0x800C0A88u, first_ticks + 1u);
    w_u32(0x800C0A8Cu, second_ticks + 1u);
    vblank_dispatching = 0u;
    return first_ticks + 1u;
}

/* Native VSync callbacks have a void ABI */
static void gtmain_vblank_native(void)
{
    (void)gtmain_vblank();
}

/* Original: GTMAIN.EXE:sub_8007A400. */ uint32 gtmain_frame_init(uint32 mode)
{
    if (r_u32(0x800B1A24u)) return 0xFFFFFFFFu;
    w_u32(0x800B1A24u, 1u);
    w_u32(0x800C0A88u, 0u);
    w_u32(0x800C0A8Cu, 0u);
    gtmain_graph_reset(mode);
    w_u32(0x800B1A20u, 0u);
    VSyncCallback(gtmain_vblank_native);
    return 0u;
}

/* Original: GTMAIN.EXE:sub_8007A584. */ uint32 gtmain_frame_events_init(void)
{
    uint32 i;
    for (i = 0u; i < 8u; ++i) {
        uint32 row = 0x800B1A2Cu + i * 12u;
        uint32 event_class = r_u32(row);
        uint32 specification = r_u32(row + 4u);
        uint32 callback = r_u32(row + 8u);
        sint32 event = gtmain_frame_event_open(event_class, specification, 0x1000u, callback);
        w_u32(0x800C0A60u + i * 4u, (uint32)event);
    }
    return 16u;
}

/* Original: GTMAIN.EXE:sub_8007A608. */ void gtmain_frame_callback_insert(uint32 node)
{
    if (native_frame_node && vblank_dispatching)
        gt_draft_failure("GTMAIN mixed VBlank list mutation", 0x8007A608u);
    EnterCriticalSectionPSX();
    uint32 previous = 0u;
    uint32 current = r_u32(0x800B1A20u);
    uint32 link = 0x800B1A20u;
    uint32 priority = r_u32(node + 12u);
    while (current) {
        if (priority < r_u32(current + 12u)) break;
        previous = current;
        current = r_u32(current + 4u);
    }
    if (native_frame_node && native_frame_node[0] == previous &&
        native_frame_node[1] == current) {
        if (priority < native_frame_node[3]) native_frame_node[0] = node;
        else native_frame_node[1] = node;
    }
    w_u32(node, previous);
    w_u32(node + 4u, current);
    if (previous) {
        link = previous + 4u;
        w_u32(previous + 4u, node);
    }
    if (current) w_u32(current, node);
    w_u32(link, node);
    ExitCriticalSection();
}


uint32 gtmain_display_init(uint32 flags)
{
    uint32 selected = flags & 7u;
    uint32 source = 0x800AD898u + selected * 20u;
    uint32 i;
    w_u32(0x800BFE70u, selected);
    w_u16(0x800BFE78u, 0u);
    w_u16(0x800BFE7Au, 0u);
    w_u32(0x800BFE74u, r_u16(source));
    for (i = 0u; i < 4u; ++i)
        w_u16(0x800BFE7Cu + i * 2u, r_u16(source + 2u + i * 2u));
    w_u16(0x800BFE84u, r_u16(source + 2u));
    w_u16(0x800BFE86u, r_u16(source + 4u));
    if (flags & 0x20u) w_u32(0x800B3874u, 1u);
    for (i = 0u; i < 2u; ++i) {
        uint32 rectangle = 0x800BFE78u + i * 8u;
        uint32 display = 0x800BFE88u + i * 20u;
        uint32 draw = 0x800BFEB0u + i * 92u;
        sint32 x = (sint16)r_u16(rectangle);
        sint32 y = (sint16)r_u16(rectangle + 2u);
        sint32 width = (sint16)r_u16(rectangle + 4u);
        sint32 height = (sint16)r_u16(rectangle + 6u);
        SetDefDispEnv((DISPENV *)psx_addr(display, sizeof(DISPENV)), x, y, width, height);
        SetDefDrawEnv((DRAWENV *)psx_addr(draw, sizeof(DRAWENV)), x, y, width, height);
        if (flags & 0x10u) w_u8(display + 17u, 1u);
        if (flags & 8u) w_u8(display + 16u, 1u);
        if (flags & 0x20u) w_u16(display + 10u, (selected == 7u || selected == 37u) ? 16u : 24u);
    }
    if (!(flags & 0x40u)) {
        w_u32(0x800BFF68u, 0u);
        w_u32(0x800BFF6Cu, 1u);
    }
    w_u32(0x800BFF74u, 1u);
    return 1u;
}
