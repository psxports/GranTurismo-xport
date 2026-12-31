#include "batch.h"
#include "game_gpu_queue.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include <stdio.h>

static uint32 front_missing(uint32 token, uint32 a0, uint32 a1)
{
    /* TODO Bind actual native device callback result */
    gt_draft_failure("Native GPU front callback adapter", token);
}
static sint32 front_detect_native(uint32 mode)
{
    /* Existing rasterizer reports the standard native GPU type */
    return GetGraphType();
}
static void front_pump(void)
{
    (void)sub_80088B54();
}
static uint32 front_read(uint32 address)
{
    uint32 port = address & 0x1FFFFFFFu;
    if (port == 0x1F8010A8u || port == 0x1F801814u) {
        return gtend_gpu_queue_read_word(address);
    }
    /* TODO bind the remaining GPU and DMA word bus contracts */
    if (address >= 0x1F801000u && address < 0x1F802000u)
        gt_draft_failure("Native GPU front word read", address);
    return r_u32(address);
}
static void front_write(uint32 address, uint32 value)
{
    if (address >= 0x1F801000u && address < 0x1F802000u)
        gt_draft_failure("Native GPU front word write", address);
    w_u32(address, value);
}
static uint32 front_control(uint32 token, uint32 command)
{
    if (token == 0x80088790u) return gtmain_gpu_control_write(command);
    if (token == 0x80088F04u) return (uint32)gtmain_gpu_queue_sync((sint32)command);
    if (token == 0x80088DB4u) return (uint32)gtmain_gpu_device_reset(command);
    return front_missing(token, command, 0);
}
static sint32 front_enqueue(uint32 dispatcher, uint32 callback, uint32 data, sint32 count, uint32 argument)
{
    if (dispatcher == 0x800888A4u) return gtmain_gpu_command_enqueue(callback, data, count, argument);
    /* TODO Bind the unknown four-argument queue callback */
    gt_draft_failure("Native GPU queue dispatcher", dispatcher);
}
static sint32 front_log(uint32 format, uint32 a0, uint32 a1)
{
    uint32 token = r_u32(0x800B24B0u);
    if (token != 0x8008B7D8u) return (sint32)front_missing(token, format, a0);
    if (format == 0x8008EF8Cu) return printf("SetDispMask(%d)...\n", (int)a0);
    if (format == 0x8008EFA0u) return printf("DrawSync(%d)...\n", (int)a0);
    if (format == 0x8008F02Cu) return printf("ClearOTagR(%08x,%d)...\n", (unsigned)a0, (int)a1);
    if (format == 0x8008F044u) return printf("DrawOTag(%08x)...\n", (unsigned)a0);
    if (format == 0x8008F058u) return printf("PutDrawEnv(%08x)...\n", (unsigned)a0);
    return (sint32)front_missing(token, format, a0);
}
/* Original: GTMAIN.EXE:sub_80089698. */ uint32 gtmain_gpu_bytes_fill(uint32 destination, uint8 value, uint32 count)
{
    uint32 remaining = count - 1u;
    if (count) do { w_u8(destination, value); --remaining; ++destination; } while (remaining != 0xFFFFFFFFu);
    return remaining;
}
/* Original: GTMAIN.EXE:sub_80088790. */ uint32 gtmain_gpu_control_write(uint32 command)
{
    return gt_gpu_control_command(0x800B24B4u, 0x800B5FC4u, command);
}
/* Original: GTMAIN.EXE:sub_80088808. */ uint32 gtmain_gpu_dma_submit(uint32 packets)
{
    uint32 control = r_u32(0x800B2598u);
    gt_gpu_linked_draw(0x800B24B4u, packets);
    return control;
}
/* Original: GTMAIN.EXE:sub_80087FC4. */ sint32 gtmain_gpu_ordering_dma_clear(uint32 table, uint32 count)
{
    uint32 address = r_u32(0x800B25A8u);
    front_write(address, front_read(address) | 0x08000000u);
    front_write(r_u32(0x800B25A4u), 0);
    front_write(r_u32(0x800B259Cu), table + 4u * count - 4u);
    front_write(r_u32(0x800B25A0u), count);
    front_write(r_u32(0x800B25A4u), 0x11000002u);
    (void)gtmain_gpu_timeout_begin();
    while (front_read(r_u32(0x800B25A4u)) & 0x01000000u)
        if (gtmain_gpu_timeout_poll()) return -1;
    return (sint32)count;
}
static const GT_GPU_RESET_PROFILE gtmain_gpu_reset_profile = {
    0x800B24B4, 0x800B5FC4, 0x800B6140, 0x80088DB4,
    gtmain_interrupt_mask_exchange
};

/* Original: GTMAIN.EXE:sub_80088DB4. */
sint32 gtmain_gpu_device_reset(uint32 mode)
{
    FUNCTION_MARKER(0x80088DB4, "GTMAIN.EXE");
    return gt_gpu_device_reset(mode, &gtmain_gpu_reset_profile);
}

sint32 gt_gpu_device_reset(uint32 mode, const GT_GPU_RESET_PROFILE *profile)
{
    uint32 saved = profile->mask(0), zero, selected = mode & 7u;
    w_u32(profile->state + 252, 0); zero = r_u32(profile->state + 252);
    w_u32(profile->state + 264, saved); w_u32(profile->state + 248, zero);
    if (selected == 0u || selected == 5u) {
        uint32 dma_control = r_u32(profile->state + 228);
        uint32 dma_priority = r_u32(profile->state + 244);
        uint32 gpu_control = r_u32(profile->state + 216);
        /* native transfers finish synchronously before a hard reset */
        if (dma_control != 0x1F8010A8u || dma_priority != 0x1F8010F0u || gpu_control != 0x1F801814u)
            gt_draft_failure("Native GPU hard reset register identity", profile->owner);
        if (ResetGraph(0) < 0)
            gt_draft_failure("Native GPU synchronous hard reset", profile->owner);
        (void)gtmain_gpu_bytes_fill(profile->workspace, 0, 256);
        (void)gtmain_gpu_bytes_fill(profile->queue, 0, 384);
    } else if (selected == 1u || selected == 3u) {
        uint32 dma_control = r_u32(profile->state + 228);
        uint32 dma_priority = r_u32(profile->state + 244);
        uint32 gpu_control = r_u32(profile->state + 216);
        /* bind reviewed device addresses to the synchronous native reset */
        if (dma_control != 0x1F8010A8u || dma_priority != 0x1F8010F0u || gpu_control != 0x1F801814u)
            gt_draft_failure("Native GPU soft reset register identity", profile->owner);
        if (!gpu_bind_soft_reset(profile->state + 248, profile->state + 252) || ResetGraph(1) < 0)
            gt_draft_failure("Native GPU synchronous soft reset", profile->owner);
    }
    (void)profile->mask((uint16)r_u32(profile->state + 264));
    if (!selected) return front_detect_native(mode);
    return 0;
}
static const GT_GPU_SYNC_PROFILE gtmain_gpu_sync_profile = {
    0x800B24B4, gtmain_gpu_timeout_begin, gtmain_gpu_timeout_poll, front_pump
};

/* Original: GTMAIN.EXE:sub_80088F04. */
sint32 gtmain_gpu_queue_sync(sint32 mode)
{
    FUNCTION_MARKER(0x80088F04, "GTMAIN.EXE");
    return gt_gpu_queue_sync(mode, &gtmain_gpu_sync_profile);
}

sint32 gt_gpu_queue_sync(sint32 mode, const GT_GPU_SYNC_PROFILE *profile)
{
    uint32 pending, head, tail;
    if (mode) {
        head = r_u32(profile->state + 248);
        tail = r_u32(profile->state + 252);
        pending = (head - tail) & 3u;
        if (pending) profile->pump();
        if ((front_read(r_u32(profile->state + 228)) & 0x01000000u) ||
            !(front_read(r_u32(profile->state + 216)) & 0x04000000u))
            return pending ? pending : 1;
        return pending;
    }
    (void)profile->begin();
    for (;;) {
        head = r_u32(profile->state + 248);
        tail = r_u32(profile->state + 252);
        if (head == tail) break;
        profile->pump();
        if (profile->poll()) return -1;
    }
    for (;;) {
        if (!(front_read(r_u32(profile->state + 228)) & 0x01000000u))
            if (front_read(r_u32(profile->state + 216)) & 0x04000000u) return 0;
        if (profile->poll()) return -1;
    }
}
/* Original: GTMAIN.EXE:sub_80086A5C. */ uint32 gtmain_gpu_display_mask(uint32 enabled)
{
    uint32 table;
    if (r_u8(0x800B24B6u) >= 2u) (void)front_log(0x8008EF8Cu, enabled, 0);
    if (!enabled) (void)gtmain_gpu_bytes_fill(0x800B2520u, 255, 20);
    table = r_u32(0x800B24ACu);
    return front_control(r_u32(table + 16u), enabled ? 0x03000000u : 0x03000001u);
}
/* Original: GTMAIN.EXE:sub_80086AF4. */ sint32 gtmain_gpu_draw_sync(sint32 mode)
{
    uint32 table;
    if (r_u8(0x800B24B6u) >= 2u) (void)front_log(0x8008EFA0u, (uint32)mode, 0);
    table = r_u32(0x800B24ACu);
    return (sint32)front_control(r_u32(table + 60u), (uint32)mode);
}


sint32 gt_gpu_rectangle_report(uint32 state, uint32 expected_printf,
    uint32 bad_format, uint32 label_format, uint32 values_format,
    uint32 label, uint32 rectangle)
{
    uint32 debug = r_u8((state + 2u)), token;
    sint32 x, y, width, height, limit;
    if (debug != 1u && debug != 2u) return 2;
    if (debug == 1u) {
        width = r_s16(rectangle + 4u); limit = r_s16(state + 4u);
        if (limit < width) goto report;
        x = r_s16(rectangle);
        if (limit < width + x) goto report;
        y = r_s16(rectangle + 2u); limit = r_s16(state + 6u);
        if (limit < y) goto report;
        height = r_s16(rectangle + 6u);
        if (limit < y + height || width <= 0 || x < 0 || y < 0 || height <= 0) goto report;
        return 0;
    }
report:
    token = r_u32(state - 4u);
    if (token != expected_printf) {
        gt_draft_failure("GPU rectangle label callback", token);
    }
    {
        uint32 format = debug == 1u ? bad_format : label_format;
        (void)printf(psx_addr(format, gtmain_string_length(format) + 1u),
            (const char *)psx_addr(label, gtmain_string_length(label) + 1u));
    }
    x = r_s16(rectangle); y = r_s16(rectangle + 2u);
    width = r_s16(rectangle + 4u); height = r_s16(rectangle + 6u);
    token = r_u32(state - 4u);
    if (token != expected_printf) {
        gt_draft_failure("GPU rectangle values callback", token);
    }
    return printf(psx_addr(values_format, gtmain_string_length(values_format) + 1u),
        (int)x, (int)y, (int)width, (int)height);
}

/* Original: GTMAIN.EXE:sub_80086B5C. */
sint32 gtmain_gpu_rectangle_report(uint32 label, uint32 rectangle)
{
    return gt_gpu_rectangle_report(0x800B24B4u, 0x8008B7D8u,
        0x8008EFB4u, 0x8008EFD4u, 0x8008EFC0u, label, rectangle);
}
/* Original: GTMAIN.EXE:sub_80086C78. */ sint32 gtmain_gpu_image_clear(uint32 rectangle, uint8 red, uint8 green, uint8 blue)
{
    uint32 table, callback, dispatcher;
    (void)gtmain_gpu_rectangle_report(0x8008EFD8u, rectangle);
    table = r_u32(0x800B24ACu); callback = r_u32(table + 12u); dispatcher = r_u32(table + 8u);
    return front_enqueue(dispatcher, callback, rectangle, 8, ((uint32)blue << 16) | ((uint32)green << 8) | red);
}
/* Original: GTMAIN.EXE:sub_80086DA0. */ sint32 gtmain_gpu_image_load(uint32 rectangle, uint32 source)
{
    uint32 table, callback, dispatcher;
    (void)gtmain_gpu_rectangle_report(0x8008EFF0u, rectangle);
    table = r_u32(0x800B24ACu); callback = r_u32(table + 32u); dispatcher = r_u32(table + 8u);
    return front_enqueue(dispatcher, callback, rectangle, 8, source);
}
/* Original: GTMAIN.EXE:sub_80086E00. */ sint32 gtmain_gpu_image_store(uint32 rectangle, uint32 destination)
{
    uint32 table, callback, dispatcher;
    (void)gtmain_gpu_rectangle_report(0x8008EFFCu, rectangle);
    table = r_u32(0x800B24ACu); callback = r_u32(table + 28u); dispatcher = r_u32(table + 8u);
    return front_enqueue(dispatcher, callback, rectangle, 8, destination);
}
/* Original: GTMAIN.EXE:sub_80086FE0. */ uint32 gtmain_gpu_ordering_clear(uint32 table, uint32 count)
{
    uint32 device, callback;
    if (r_u8(0x800B24B6u) >= 2u) (void)front_log(0x8008F02Cu, table, count);
    device = r_u32(0x800B24ACu); callback = r_u32(device + 44u);
    if (callback == 0x80087FC4u) (void)gtmain_gpu_ordering_dma_clear(table, count);
    else (void)front_missing(callback, table, count);
    w_u32(0x800B2574u, (0x800B2560u & 0xFFFFFFu) | 0x04000000u);
    w_u32(table, 0x800B2574u & 0xFFFFFFu);
    return table;
}
/* Original: GTMAIN.EXE:sub_800870E8. */ sint32 gtmain_gpu_ordering_draw(uint32 table)
{
    uint32 device, callback, dispatcher;
    if (r_u8(0x800B24B6u) >= 2u) (void)front_log(0x8008F044u, table, 0);
    device = r_u32(0x800B24ACu); callback = r_u32(device + 24u); dispatcher = r_u32(device + 8u);
    return front_enqueue(dispatcher, callback, table, 0, 0);
}
/* Original: GTMAIN.EXE:sub_80087158. */ uint32 gtmain_gpu_draw_environment(uint32 environment)
{
    uint32 packet = environment + 28u, value, table, callback, dispatcher;
    if (r_u8(0x800B24B6u) >= 2u) (void)front_log(0x8008F058u, environment, 0);
    (void)gtmain_gpu_draw_packet(packet, environment);
    value = r_u32(packet); table = r_u32(0x800B24ACu);
    w_u32(packet, value | 0xFFFFFFu);
    callback = r_u32(table + 24u); dispatcher = r_u32(table + 8u);
    (void)front_enqueue(dispatcher, callback, packet, 64, 0);
    (void)gtmain_memory_copy(0x800B24C4u, environment, 92);
    return environment;
}

static const GT_GPU_GRAPH_PROFILE gtmenu_graph_profile = {
    0x8007BDF4u, 0x8007BDACu, 0x8004D05Cu, 0x8004F7C0u,
    0x800563D0u, 0x800563F0u, sub_8004D05C
};

void gtmenu_gpu_graph_reset(sint32 mode)
{
    (void)gt_gpu_graph_reset((uint32)mode, &gtmenu_graph_profile);
}
