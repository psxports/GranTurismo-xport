#include "batch.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include <stdio.h>

static uint32 gpu_image_shape(uint32 state, uint32 rectangle)
{
    sint32 width = r_s16(rectangle + 4u);
    sint32 height;
    sint32 limit;

    if (width < 0) {
        width = 0;
    } else {
        limit = r_s16(state + 4u);
        if (limit < 0 || limit > 1024) {
            gt_draft_failure("GPU image width limit", rectangle);
        }
        if (width > limit) {
            width = limit;
        }
    }
    height = r_s16(rectangle + 6u);
    w_u16(rectangle + 4u, (uint16)width);
    if (height < 0) {
        height = 0;
    } else {
        limit = r_s16(state + 6u);
        if (limit < 0 || limit > 512) {
            gt_draft_failure("GPU image height limit", rectangle);
        }
        if (height > limit) {
            height = limit;
        }
    }
    w_u16(rectangle + 6u, (uint16)height);
    return (uint32)(width * height);
}

sint32 gt_gpu_image_write(uint32 state, uint32 rectangle, uint32 data,
    uint32 (*begin)(void))
{
    sint32 result;
    uint32 count;
    uint32 words;
    PSX_RECT native_rectangle;
    uint32 *pixels;

    (void)begin();
    count = gpu_image_shape(state, rectangle);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU image rectangle route", rectangle);
    }
    if (!count) {
        return -1;
    }
    if ((rectangle & 3u) || (data & 3u) || r_u32(state + 212u) != 0x1F801810u ||
        r_u32(state + 216u) != 0x1F801814u) {
        gt_draft_failure("GPU image upload binding", rectangle);
    }
    if (!(gtend_gpu_queue_read_word(r_u32(state + 216u)) & 0x04000000u)) {
        /* TODO bind asynchronous upload readiness */
        gt_draft_failure("GPU asynchronous image upload", rectangle);
    }
    words = (count + 1u) >> 1;
    if (words >= 16u &&
        (r_u32(state + 220u) != 0x1F8010A0u ||
         r_u32(state + 224u) != 0x1F8010A4u ||
         r_u32(state + 228u) != 0x1F8010A8u)) {
        gt_draft_failure("GPU image upload DMA binding", rectangle);
    }
    gt_gpu_command_direction(state, 0);
    native_rectangle.x = r_s16(rectangle);
    native_rectangle.y = r_s16(rectangle + 2u);
    native_rectangle.w = r_s16(rectangle + 4u);
    native_rectangle.h = r_s16(rectangle + 6u);
    pixels = psx_addr(data, words * 4u);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU image upload prior transfer", rectangle);
    }
    result = LoadImagePSX(&native_rectangle, pixels);
    if (result < 0) {
        gt_draft_failure("GPU image upload span", rectangle);
    }
    if (words >= 16u) {
        gt_gpu_command_direction(state, 2);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE ||
        gpu_transfer_observation_failed()) {
        gt_draft_failure("GPU image upload submission", rectangle);
    }
    return result;
}

void gtend_gpu_sdk_dws(uint32 rectangle, uint32 data)
{
    gt_gpu_image_write(0x8004091Cu, rectangle, data, gtend_gpu_alarm_begin);
}

void gtend_gpu_sdk_clr(uint32 rectangle, uint32 color)
{
    (void)gt_gpu_clear_packet(rectangle, color, 0x80040920u,
        0x800452FCu, 0x800409F4u, gtend_gpu_sdk_cwc);
}

sint32 gt_gpu_image_read(uint32 state, uint32 rectangle, uint32 data,
    uint32 (*begin)(void))
{
    sint32 result;
    uint32 count;
    uint32 words;
    uint32 *pixels;
    PSX_RECT native_rectangle;

    (void)begin();
    count = gpu_image_shape(state, rectangle);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU read rectangle route", rectangle);
    }
    if (!count) {
        return -1;
    }
    words = (count + 1u) >> 1;
    if ((rectangle & 3u) || (data & 3u) ||
        r_u32(state + 212u) != 0x1F801810u ||
        r_u32(state + 216u) != 0x1F801814u) {
        gt_draft_failure("GPU image read binding", rectangle);
    }
    if (words >= 16u &&
        (r_u32(state + 220u) != 0x1F8010A0u ||
         r_u32(state + 224u) != 0x1F8010A4u ||
         r_u32(state + 228u) != 0x1F8010A8u)) {
        gt_draft_failure("GPU image read DMA binding", rectangle);
    }
    if (!(gtend_gpu_queue_read_word(r_u32(state + 216u)) & 0x04000000u)) {
        /* TODO bind asynchronous read readiness */
        gt_draft_failure("GPU asynchronous image read", rectangle);
    }
    gt_gpu_command_direction(state, 0);
    native_rectangle.x = r_s16(rectangle);
    native_rectangle.y = r_s16(rectangle + 2u);
    native_rectangle.w = r_s16(rectangle + 4u);
    native_rectangle.h = r_s16(rectangle + 6u);
    pixels = psx_addr(data, words * 4u);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU image read prior transfer", rectangle);
    }
    result = StoreImage(&native_rectangle, pixels);
    if (result < 0 || gpu_transfer_observation_failed()) {
        gt_draft_failure("GPU image read span", rectangle);
    }
    if (count & 1u) {
        /* gpu reads zero-fill the unused half of the final word */
        w_u16(data + count * 2u, 0);
    }
    if (words >= 16u) {
        gt_gpu_command_direction(state, 3);
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GPU image read completion", rectangle);
    }
    return result;
}

void gtend_gpu_sdk_drs(uint32 rectangle, uint32 data)
{
    gt_gpu_image_read(0x8004091Cu, rectangle, data, gtend_gpu_alarm_begin);
}

static void gtmenu_gpu_linked_submit(uint32 packet)
{
    gt_gpu_linked_draw(0x8007BDF4u, packet);
}

void gtmenu_gpu_queue_callback(uint32 token, uint32 data, uint32 argument)
{
    switch (token) {
    case 0x8004C34Cu:
        (void)gt_gpu_clear_packet(data, argument, 0x8007BDF8u,
            0x8009B684u, 0x8007BECCu, gtmenu_gpu_linked_submit);
        return;
    case 0x8004CA38u:
        (void)gt_gpu_control_command(0x8007BDF4u, 0x8009B6CCu, data);
        return;
    case 0x8004CA70u:
        gt_gpu_command_words(0x8007BDF4u, data, argument);
        return;
    case 0x8004CAB0u:
        gtmenu_gpu_linked_submit(data);
        return;
    case 0x8004C7B8u:
        gt_gpu_image_read(0x8007BDF4u, data, argument, gtmenu_gpu_alarm_begin);
        return;
    case 0x8004C57Cu:
        gt_gpu_image_write(0x8007BDF4u, data, argument, gtmenu_gpu_alarm_begin);
        return;
    default:
        gt_draft_failure("GTMENU GPU command callback", token);
    }
}

sint32 gtmenu_gpu_clear_rectangle(uint32 rectangle, uint8 red, uint8 green, uint8 blue)
{
    uint32 table;
    uint32 callback;
    uint32 dispatcher;
    uint32 color;

    (void)gt_gpu_rectangle_report(0x8007BDF4u, 0x8004F7C0u,
        0x80056488u, 0x800564A8u, 0x80056494u, 0x800564ACu, rectangle);
    table = r_u32(0x8007BDECu);
    callback = r_u32(table + 12u);
    dispatcher = r_u32(table + 8u);
    if (callback != 0x8004C34Cu || dispatcher != 0x8004CB4Cu ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTMENU ClearImage driver binding", table);
    }
    color = ((uint32)blue << 16) | ((uint32)green << 8) | red;
    return sub_8004CB4C(callback, rectangle, 8, color);
}

static void gtos_gpu_linked_submit(uint32 packet)
{
    gt_gpu_linked_draw(0x80074284u, packet);
}

void gtos_gpu_queue_callback(uint32 token, uint32 data, uint32 argument)
{
    switch (token) {
    case 0x80047B3Cu:
        (void)gt_gpu_clear_packet(data, argument, 0x80074288u,
            0x80076D10u, 0x8007435Cu, gtos_gpu_linked_submit);
        return;
    case 0x80048228u:
        (void)gt_gpu_control_command(0x80074284u, 0x80076D58u, data);
        return;
    case 0x80048260u:
        gt_gpu_command_words(0x80074284u, data, argument);
        return;
    case 0x800482A0u:
        gtos_gpu_linked_submit(data);
        return;
    case 0x80047FA8u:
        gt_gpu_image_read(0x80074284u, data, argument, gtos_gpu_alarm_begin);
        return;
    case 0x80047D6Cu:
        gt_gpu_image_write(0x80074284u, data, argument, gtos_gpu_alarm_begin);
        return;
    default:
        gt_draft_failure("GTOS.EXE GPU command callback", token);
    }
}

static void scus_gpu_linked_submit(uint32 packet)
{
    gt_gpu_linked_draw(0x80036A14u, packet);
}

void scus_gpu_queue_callback(uint32 token, uint32 data, uint32 argument)
{
    switch (token) {
    case 0x8001BA0Cu:
        (void)gt_gpu_clear_packet(data, argument, 0x80036A18u,
            0x80038030u, 0x80036AECu, scus_gpu_linked_submit);
        return;
    case 0x8001C0F8u:
        (void)gt_gpu_control_command(0x80036A14u, 0x80038078u, data);
        return;
    case 0x8001C130u:
        gt_gpu_command_words(0x80036A14u, data, argument);
        return;
    case 0x8001C170u:
        scus_gpu_linked_submit(data);
        return;
    case 0x8001BE78u:
        gt_gpu_image_read(0x80036A14u, data, argument, scus_gpu_alarm_begin);
        return;
    case 0x8001BC3Cu:
        gt_gpu_image_write(0x80036A14u, data, argument, scus_gpu_alarm_begin);
        return;
    default:
        gt_draft_failure("SCUS_941.94 GPU command callback", token);
    }
}

sint32 gtend_8001a22c(sint32 mode)
{
    uint32 table;
    uint32 wait;

    if (r_u8(0x8004091Eu) >= 2u) {
        if (r_u32(0x80040918u) != 0x800237E0u) {
            gt_draft_failure("GTEND DrawSync diagnostic callback", (uint32)mode);
        }
        (void)gtmenu_debug_integer(0x80024ED4u, mode);
    }
    table = r_u32(0x80040914u);
    wait = r_u32(table + 60u);
    if (wait != 0x8001C63Cu ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND DrawSync driver binding", table);
    }
    return sub_8001C63C(mode);
}

sint32 gtend_8001a3b0(uint32 rectangle, uint32 red, uint32 green, uint32 blue)
{
    uint32 table;
    uint32 callback;
    uint32 dispatcher;
    uint32 color;

    (void)gt_gpu_rectangle_report(0x8004091Cu, 0x800237E0u,
        0x80024EE8u, 0x80024F08u, 0x80024EF4u, 0x80024F0Cu, rectangle);
    table = r_u32(0x80040914u);
    callback = r_u32(table + 12u);
    dispatcher = r_u32(table + 8u);
    if (callback != 0x8001B7DCu || dispatcher != 0x8001BFDCu ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND ClearImage driver binding", table);
    }
    color = ((blue & 255u) << 16) | ((green & 255u) << 8) | (red & 255u);
    return sub_8001BFDC(callback, rectangle, 8, color);
}

uint32 gtend_8001a718(uint32 table, uint32 count)
{
    uint32 driver;
    uint32 clear;
    uint32 physical = table & 0x1FFFFFFFu;
    uint32 *ordering;

    if (r_u8(0x8004091Eu) >= 2u) {
        if (r_u32(0x80040918u) != 0x800237E0u) {
            gt_draft_failure("GTEND ClearOTagR diagnostic callback", table);
        }
        (void)printf(psx_addr(0x80024F60u,
            gtmain_string_length(0x80024F60u) + 1u), (unsigned)table, (int)count);
    }
    driver = r_u32(0x80040914u);
    clear = r_u32(driver + 44u);
    if (clear != 0x8001B6FCu || !count || count > 0x10000u ||
        (physical & 3u) || physical > 0x200000u - count * 4u ||
        r_u32(0x80040A04u) != 0x1F8010E0u ||
        r_u32(0x80040A08u) != 0x1F8010E4u ||
        r_u32(0x80040A0Cu) != 0x1F8010E8u ||
        r_u32(0x80040A10u) != 0x1F8010F0u ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND ClearOTagR driver or span", table);
    }
    ordering = psx_addr(table, count * 4u);
    (void)ClearOTagR(ordering, count);
    (void)gtend_gpu_alarm_begin();
    w_u32(0x800409DCu, 0x040409C8u);
    w_u32(table, 0x000409DCu);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND ClearOTagR completion", table);
    }
    return table;
}

uint32 gtend_8001a820(uint32 ordering)
{
    uint32 table;
    uint32 callback;
    uint32 dispatcher;

    if (r_u8(0x8004091Eu) >= 2u) {
        if (r_u32(0x80040918u) != 0x800237E0u) {
            gt_draft_failure("GTEND DrawOTag diagnostic callback", ordering);
        }
        (void)printf(psx_addr(0x80024F78u,
            gtmain_string_length(0x80024F78u) + 1u), (unsigned)ordering);
    }
    table = r_u32(0x80040914u);
    callback = r_u32(table + 24u);
    dispatcher = r_u32(table + 8u);
    if (callback != 0x8001BF40u || dispatcher != 0x8001BFDCu ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND DrawOTag driver binding", table);
    }
    return sub_8001BFDC(callback, ordering, 0, 0);
}

static void gtend_gpu_environment_control(uint32 command)
{
    uint32 table = r_u32(0x80040914u);
    uint32 token = r_u32(table + 16u);

    if (token != 0x8001BEC8u ||
        xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND display environment control binding", table);
    }
    (void)gt_gpu_control_command(0x8004091Cu, 0x80045344u, command);
}

uint32 gtend_8001aa5c(uint32 environment)
{
    return gt_gpu_display_environment(environment, 0x8004091Cu,
        0x800422E8u, 0x800237E0u, 0x80024FC0u, gtend_gpu_environment_control);
}

void gt_gpu_queue_completion_invoke(uint32 state, uint32 callback)
{
    if (state == 0x8004091Cu && callback == 0x80010C10u) {
        gtend_ending_noop();
        return;
    }
    /* TODO bind other nonzero completion tokens with their original image owner */
    gt_draft_failure("GPU queue completion owner or callback", callback);
}

uint32 gtend_gpu_completion_exchange(uint32 callback)
{
    uint32 previous;

    if (callback != 0 && callback != 0x80010C10u) {
        gt_draft_failure("GTEND GPU completion registration", callback);
    }
    if (r_u8(0x8004091Eu) >= 2u) {
        if (r_u32(0x80040918u) != 0x800237E0u) {
            gt_draft_failure("GTEND GPU completion diagnostic callback", callback);
        }
        (void)printf(psx_addr(0x80024EA4u,
            gtmain_string_length(0x80024EA4u) + 1u), (unsigned)callback);
    }
    previous = r_u32(0x80040928u);
    w_u32(0x80040928u, callback);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("GTEND GPU completion slot", callback);
    }
    return previous;
}
