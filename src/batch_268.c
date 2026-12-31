#include "batch.h"
#include "psx.h"

static void gt_pad_response_clear_info(uint32 context, uint32 callback_slot, uint32 expected_callback)
{
    uint32 callback = r_u32(callback_slot);
    if (callback != expected_callback) {
        gt_draft_failure("GTEND PAD clear-info callback", callback);
    }
    (void)psx_pad_owner_cleanup(context);
}

uint32 sub_80043234(uint32 context)
{
    uint32 packet, output, value, previous, nibble, index, state, callback, delta;
    uint32 check_remaining = 1, check_state;
    FUNCTION_MARKER(0x80043234, "GTMENU.EXE");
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
                gt_pad_response_clear_info(context, 0x8007B580u, 0x80041B9Cu);
                check_remaining = 0;
            }
        }
    }
    if (check_remaining != 0) {
        if (gtmain_pad_response_pending(context) == 0 && r_u8(context + 0x37u) == 0
            && r_u8(context + 0x4Au) == 0 && r_u8(context + 0xE8u) != previous) {
            gt_pad_response_clear_info(context, 0x8007B580u, 0x80041B9Cu);
        }
    }
    state = r_u8(context + 0x46u);
    check_state = (uint8)(state - 2u) < 252u;
    w_u8(context + 0x4Au, 0);
    if (check_state != 0 && r_u8(r_u32(context + 0x3Cu)) != 0xF3u) {
        gt_pad_response_clear_info(context, 0x8007B580u, 0x80041B9Cu);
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
        delta = gt_pad_response_invoke(callback, context);
    } else {
        delta = gt_pad_response_invoke(0x8004364Cu, context);
    }
    state = r_u8(context + 0x46u);
    w_u8(context + 0x46u, state + delta);
    return delta;
}

uint32 sub_8003F418(uint32 context)
{
    uint32 packet, output, value, previous, nibble, index, state, callback, delta;
    uint32 check_remaining = 1, check_state;
    FUNCTION_MARKER(0x8003F418, "GTOS.EXE");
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
                gt_pad_response_clear_info(context, 0x80073A10u, 0x8003DD80u);
                check_remaining = 0;
            }
        }
    }
    if (check_remaining != 0) {
        if (gtmain_pad_response_pending(context) == 0 && r_u8(context + 0x37u) == 0
            && r_u8(context + 0x4Au) == 0 && r_u8(context + 0xE8u) != previous) {
            gt_pad_response_clear_info(context, 0x80073A10u, 0x8003DD80u);
        }
    }
    state = r_u8(context + 0x46u);
    check_state = (uint8)(state - 2u) < 252u;
    w_u8(context + 0x4Au, 0);
    if (check_state != 0 && r_u8(r_u32(context + 0x3Cu)) != 0xF3u) {
        gt_pad_response_clear_info(context, 0x80073A10u, 0x8003DD80u);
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
        delta = gt_pad_response_invoke(callback, context);
    } else {
        delta = gt_pad_response_invoke(0x8003F830u, context);
    }
    state = r_u8(context + 0x46u);
    w_u8(context + 0x46u, state + delta);
    return delta;
}

uint32 sub_80014CA8(uint32 context)
{
    uint32 packet, output, value, previous, nibble, index, state, callback, delta;
    uint32 check_remaining = 1, check_state;
    FUNCTION_MARKER(0x80014CA8, "SCUS_941.94");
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
                gt_pad_response_clear_info(context, 0x80036398u, 0x80013610u);
                check_remaining = 0;
            }
        }
    }
    if (check_remaining != 0) {
        if (gtmain_pad_response_pending(context) == 0 && r_u8(context + 0x37u) == 0
            && r_u8(context + 0x4Au) == 0 && r_u8(context + 0xE8u) != previous) {
            gt_pad_response_clear_info(context, 0x80036398u, 0x80013610u);
        }
    }
    state = r_u8(context + 0x46u);
    check_state = (uint8)(state - 2u) < 252u;
    w_u8(context + 0x4Au, 0);
    if (check_state != 0 && r_u8(r_u32(context + 0x3Cu)) != 0xF3u) {
        gt_pad_response_clear_info(context, 0x80036398u, 0x80013610u);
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
        delta = gt_pad_response_invoke(callback, context);
    } else {
        delta = gt_pad_response_invoke(0x800150C0u, context);
    }
    state = r_u8(context + 0x46u);
    w_u8(context + 0x46u, state + delta);
    return delta;
}
