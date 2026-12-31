#include "batch.h"
#include "psx.h"

void gtend_pad_send_callback(uint32 callback, uint32 context)
{
    switch (callback) {
    case 0x80015318:
    case 0x8003FA88:
    case 0x800438A4:
    case 0x80081830:
    case 0x800191A8u:
        gtend_pad_sdk_send_load_act(context);
        return;
    case 0x8001569C:
    case 0x8003FE0C:
    case 0x80043C28:
    case 0x80081BB4:
    case 0x8001952Cu:
        gtend_pad_sdk_send_align(context);
        return;
    case 0x80015818:
    case 0x8003FF88:
    case 0x80043DA4:
    case 0x80081D30:
    case 0x800196A8u:
        gtend_pad_sdk_send_main_mode(context);
        return;
    default:
        gt_draft_failure("GTEND PAD send callback", callback);
    }
}

static uint32 gtend_pad_receive_callback(uint32 callback, uint32 context)
{
    switch (callback) {
    case 0x80019250u:
        return gtend_pad_sdk_receive_load_act(context);
    case 0x80019548u:
        return gtend_pad_sdk_receive_align(context);
    case 0x800196FCu:
        return gtend_pad_sdk_receive_main_mode(context);
    default:
        gt_draft_failure("GTEND PAD receive callback", callback);
    }
}

static void gtend_pad_clear_info(uint32 context)
{
    uint32 callback = r_u32(0x80040838u);
    if (callback != 0x800174A0u) {
        gt_draft_failure("GTEND PAD clear-info callback", callback);
    }
    (void)psx_pad_owner_cleanup(context);
}

uint32 sub_80018A64(uint32 context)
{
    uint32 state, callback;
    FUNCTION_MARKER(0x80018A64, "GTEND.EXE");
    if (r_u8(r_u32(context + 0x3Cu)) == 0xF3u && r_u8(context + 0xE8u) == 0) {
        (void)gtmain_pad_config_command(context, 0);
        return 0;
    }
    state = r_u8(context + 0x46u);
    if (state == 1) {
        (void)gtmain_pad_config_command(context, 1);
    } else if (state == 254) {
        (void)gtmain_pad_config_command(context, 0);
    } else if (state != 0 && state != 255) {
        callback = r_u32(context + 0x14u);
        if (callback != 0) {
            gtend_pad_send_callback(callback, context);
        } else {
            gtend_pad_sdk_send_load_info(context);
        }
    }
    return 0;
}

uint32 sub_80018B38(uint32 context)
{
    uint32 packet, output, value, previous, nibble, index, state, callback, delta;
    uint32 check_remaining = 1, check_state;
    FUNCTION_MARKER(0x80018B38, "GTEND.EXE");
    packet = r_u32(context + 0x3Cu);
    value = r_u8(packet);
    previous = r_u8(context + 0xE8u);
    nibble = value >> 4;
    w_u8(context + 0xE8u, nibble);
    if (nibble == 15) {
        w_u8(context + 0xE8u, previous);
    } else {
        output = r_u32(context + 0x30u);
        w_u8(output, 0);
        packet = r_u32(context + 0x3Cu);
        output = r_u32(context + 0x30u);
        value = r_u8(packet);
        w_u8(output + 1u, value);
        index = 2;
        if (index < r_u8(context + 0x44u)) {
            do {
                packet = r_u32(context + 0x3Cu);
                output = r_u32(context + 0x30u);
                value = r_u8(packet + index);
                w_u8(output + index, value);
                value = r_u8(context + 0x44u);
                ++index;
            } while (index < value);
        }
    }
    if (r_u8(r_u32(context + 0x3Cu) + 1u) == 0) {
        state = r_u8(context + 0x46u);
        if (state != 1 || r_u32(context + 0x14u) != 0) {
            if (r_u8(context + 0x50u) == 0) {
                gtend_pad_clear_info(context);
                check_remaining = 0;
            }
        }
    }
    if (check_remaining != 0) {
        if (gtmain_pad_response_pending(context) == 0 && r_u8(context + 0x37u) == 0
            && r_u8(context + 0x4Au) == 0 && r_u8(context + 0xE8u) != previous) {
            gtend_pad_clear_info(context);
        }
    }
    state = r_u8(context + 0x46u);
    check_state = (uint8)(state - 2u) < 252u;
    w_u8(context + 0x4Au, 0);
    if (check_state != 0 && r_u8(r_u32(context + 0x3Cu)) != 0xF3u) {
        gtend_pad_clear_info(context);
    }
    state = r_u8(context + 0x46u);
    if (state != 0 && state != 255 && r_u8(context + 0x36u) == 0) {
        return 0;
    }
    if (state == 0) {
        value = r_u8(context + 0xE8u);
        if (value == 0) {
            return 0;
        }
        value = r_u8(context + 0x46u);
        w_u8(context + 0x49u, 1);
        ++value;
        w_u8(context + 0x46u, value);
        return value;
    }
    if (state == 1) {
        value = r_u8(context + 0x46u);
        w_u8(context + 0x47u, 0);
        ++value;
        w_u8(context + 0x46u, value);
        return value;
    }
    if (state == 254) {
        w_u8(context + 0x46u, 255);
        return 255;
    }
    if (state == 255) {
        return 255;
    }
    callback = r_u32(context + 0x18u);
    if (callback != 0) {
        delta = gtend_pad_receive_callback(callback, context);
    } else {
        delta = gtend_pad_sdk_receive_load_info(context);
    }
    state = r_u8(context + 0x46u);
    w_u8(context + 0x46u, state + delta);
    return delta;
}
