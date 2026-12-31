#include "game_pad_poll.h"
#include "game_first2_registry.h"

static void packet_hardware(uint32 address)
{
    /* TODO Bind actual SIO and IRQ access with the original width */
    if (address >= 0x1F801000u && address < 0x1F802000u)
        gt_draft_failure("Native pad SIO IRQ timer adapter", address);
}
static uint32 packet_callback(uint32 token, uint32 port)
{
    return gt_pad_packet_invoke(0x800B1F0Cu, token, port);
}
static void packet_notify(uint32 token, uint32 port)
{
    if (token == 0x8007FD50u) gtmain_pad_command_select(port);
    else if (token == 0x8007FB28u) gtmain_pad_reset_port(port);
    else (void)packet_callback(token, port);
}
static uint32 packet_command_callback(uint32 token, uint32 port, uint32 multitap)
{
    /* The reviewed default overwrites its incoming second argument */
    if (token == 0x8007FC94u) return gtmain_pad_command_byte(port);
    /* TODO Bind other command callbacks with their actual two-argument ABI */
    gt_draft_failure("Native pad two argument command callback", token);
}
static void packet_noarg(uint32 token)
{
    if (token == 0x80080684u) (void)gtmain_pad_poll();
    else if (token == 0x8008061Cu) (void)gtmain_pad_irq_test();
    else if (token == 0x800810B8u) (void)sub_800810B8();
    else gt_draft_failure("Native pad zero argument callback", token);
}
static void packet_ack_delay(uint32 delay)
{
    gt_native_pad_set_rc2_wait(0x800C4BF0u, delay);
}

/* Original: GTMAIN.EXE:sub_800805F0. */ uint32 gtmain_pad_irq_bind(void)
{
    w_u32(0x800B5EF0u, 0x80080684u);
    w_u32(0x800B5EF4u, 0x8008061Cu);
    w_u32(0x800B5EECu, 0); w_u32(0x800B5EF8u, 0);
    return 0x800B5EF0u;
}
/* Original: GTMAIN.EXE:sub_8008061C. */ uint32 gtmain_pad_irq_test(void)
{
    uint32 irq = r_u32(0x800B1F1Cu);
    packet_hardware(irq + 4u);
    if (r_u32(irq + 4u) & 1u) {
        packet_hardware(irq);
        if (r_u32(irq) & 1u) {
            uint32 token = r_u32(0x800B1EE4u);
            if (token) packet_noarg(token);
            return 1;
        }
    }
    return 0;
}
uint32 gtmain_pad_port_address(uint8 selector)
{
    return selector & 0xF0u ? 0x800B5DFCu : 0x800B5D0Cu;
}
void gtmain_pad_command_data_bind(uint32 port, uint32 data, uint8 count)
{
    w_u32(port + 40u, data); w_u8(port + 52u, count);
}
static const GT_PAD_START_PROFILE gtmain_pad_start_profile = {
    0x800B1F0C, gt_pad_packet_invoke, gtmain_pad_exchange
};

/* Original: GTMAIN.EXE:sub_80081F58. */
sint32 gtmain_pad_packet_start(uint32 port)
{
    FUNCTION_MARKER(0x80081F58, "GTMAIN.EXE");
    return gt_pad_packet_start(port, &gtmain_pad_start_profile);
}

sint32 gt_pad_packet_start(uint32 port, const GT_PAD_START_PROFILE *profile)
{
    uint32 value = profile->callback(profile->state, r_u32(profile->state - 56), port);
    w_u32(profile->state + 48, value);
    return profile->exchange(port, -2);
}
/* Original: GTMAIN.EXE:sub_80081F98. */ sint32 gtmain_pad_packet_command(uint32 port)
{
    uint32 index = r_u32(0x800B1EFCu);
    uint32 first = r_u32(0x800B1F0Cu);
    return gtmain_pad_packet_command_tail(port, index == first);
}
/* Original: GTMAIN.EXE:sub_80081FA8. */ sint32 gtmain_pad_packet_command_tail(uint32 port, uint32 is_first_port)
{
    uint32 command;
    if (is_first_port && r_u32(0x800B1EF8u)) {
        packet_noarg(r_u32(0x800B1EECu)); packet_noarg(r_u32(0x800B1EE8u));
    }
    if (r_u32(0x800B1F3Cu)) {
        uint32 children = r_u32(port + 12u);
        uint32 callback = r_u32(0x800B1ED4u);
        (void)packet_callback(callback, children);
        children = r_u32(port + 12u);
        callback = r_u32(0x800B1ED4u);
        (void)packet_callback(callback, children + 240u);
    }
    command = r_u8(port + 54u);
    command = command ? r_u8(port + 54u) : 66u;
    return gtmain_pad_exchange_timed(port, (uint8)command);
}
/* Original: GTMAIN.EXE:sub_80082070. */ sint32 gtmain_pad_packet_length(uint32 port)
{
    return gtmain_pad_packet_length_tail(port, r_u32(0x800B1F3Cu));
}
/* Original: GTMAIN.EXE:sub_80082078. */ sint32 gtmain_pad_packet_length_tail(uint32 port, uint32 prepare_children)
{
    uint32 outgoing = 0, length;
    sint32 result;
    if (prepare_children) {
        uint32 children = r_u32(port + 12u);
        uint32 callback = r_u32(0x800B1ED4u);
        (void)packet_callback(callback, children + 480u);
        children = r_u32(port + 12u);
        callback = r_u32(0x800B1ED4u);
        (void)packet_callback(callback, children + 720u);
    }
    if (!r_u8(port + 54u)) outgoing = r_u32(0x800B1F08u);
    result = gtmain_pad_exchange_timed(port, (uint8)outgoing);
    if (result < 0) return result;
    if (!(result & 0xF0)) return -9;
    length = 2u * ((uint32)result & 15u);
    w_u32(0x800B1F34u, length);
    if (!length) w_u32(0x800B1F34u, 32);
    return 0;
}
/* Original: GTMAIN.EXE:sub_80082130. */ sint32 gtmain_pad_packet_ack(uint32 port)
{
    uint32 multitap = 0, outgoing;
    sint32 result;
    if ((r_u8(r_u32(port + 60u)) >> 4) == 8u) multitap = !r_u8(port + 54u);
    outgoing = packet_command_callback(r_u32(0x800B1EC4u), port, multitap);
    result = gtmain_pad_exchange_timed(port, (uint8)outgoing);
    if (result == 90 || !result || result < 0) return result;
    return -9;
}
/* Original: GTMAIN.EXE:sub_800821BC. */ sint32 gtmain_pad_packet_read(uint32 port)
{
    uint32 multitap = 0, related = 0, related_valid = 0, other, count_address, offset;
    sint32 result;
    packet_notify(r_u32(0x800B1EC8u), port);
    if (r_u32(0x800B1F08u) && (r_u8(r_u32(port + 60u)) >> 4) == 8u)
        multitap = !r_u8(port + 54u);
    if (multitap) {
        sint32 index = -1;
        uint32 child_offset = (uint32)-240;
        do {
            uint32 remaining = r_u32(0x800B1F34u) - 1u;
            w_u32(0x800B1F34u, remaining);
            if ((sint32)remaining <= 0) break;
            if (index >= 0) {
                uint32 children = r_u32(port + 12u);
                uint32 callback = r_u32(0x800B1EC8u);
                packet_notify(callback, children + child_offset);
            }
            result = gtmain_pad_exchange_timed(port, (uint8)packet_command_callback(r_u32(0x800B1EC4u), port, 1u));
            if (result < 0) return result;
            packet_ack_delay(60u);
            result = gtmain_pad_serial_ack(); ++index;
            if (!result) return -3;
            child_offset += 240u;
        } while (index < 4);
    }
    other = r_u32(0x800B1EFCu) == 0;
    count_address = 0x800B1F14u + 4u * other; offset = 240u * other;
    if ((sint32)r_u32(0x800B1F34u) >= 2) for (;;) {
        sint32 count = (sint32)r_u32(count_address);
        if (count < 0) break;
        if (count > 0) {
            related = r_u32(r_u32(0x800B1EF0u) + offset + 12u) + 240u * (uint32)count - 240u;
            related_valid = 1; packet_notify(r_u32(0x800B1EDCu), related);
        }
        count = (sint32)r_u32(count_address);
        if (count == 3) {
            uint32 callback = r_u32(0x800B1EDCu);
            /* A zero count cannot change here under the serialized native contract */
            if (!related_valid) gt_draft_failure("Native pad concurrent counter mutation", 0x800823A8u);
            packet_notify(callback, related - 240u); w_u32(count_address, 1);
        } else if (count >= 4) {
            if (count == 4) w_u32(count_address, 3);
        } else if (count < 2 && count >= 0) {
            related = r_u32(0x800B1EF0u) + offset; related_valid = 1;
            packet_notify(r_u32(0x800B1EDCu), related);
            packet_notify(r_u32(0x800B1EE0u), related); w_u32(count_address, (uint32)-1);
        }
        result = gtmain_pad_exchange(port, (uint8)packet_command_callback(r_u32(0x800B1EC4u), port, multitap));
        if (result < 0) return result;
        packet_ack_delay(60u); if (!gtmain_pad_serial_ack()) return -3;
        {
            uint32 remaining = r_u32(0x800B1F34u) - 1u;
            w_u32(0x800B1F34u, remaining);
            if ((sint32)remaining < 2) break;
        }
    }
    for (;;) {
        uint32 remaining = r_u32(0x800B1F34u) - 1u;
        w_u32(0x800B1F34u, remaining);
        if ((sint32)remaining <= 0) break;
        result = gtmain_pad_exchange(port, (uint8)packet_command_callback(r_u32(0x800B1EC4u), port, multitap));
        if (result < 0) return result;
        packet_ack_delay(60u); if (!gtmain_pad_serial_ack()) return -3;
    }
    (void)gtmain_pad_serial_wait();
    {
        uint32 length = r_u8(port + 68u), serial, input;
        w_u8(port + 68u, (uint8)(length + 1u));
        serial = r_u32(0x800B1F38u); input = r_u32(port + 60u);
        packet_hardware(serial); w_u8(input + length, r_u8(serial));
    }
    packet_notify(r_u32(0x800B1EBCu), 0);
    return 0;
}
static uint32 gtmain_pad_poll_begin(uint32 port)
{
    return gtmain_pad_port_begin(port);
}

static uint32 gtmain_pad_poll_step(uint32 port)
{
    return gtmain_pad_protocol_step(port);
}

static const GT_PAD_POLL_PROFILE gtmain_pad_poll_profile = {
    0x800B1F0C, 0x800B5EFC,
    gtmain_pad_poll_begin, gtmain_pad_poll_step, packet_notify
};

/* Original: GTMAIN.EXE:sub_80080684. */
uint32 gtmain_pad_poll(void)
{
    FUNCTION_MARKER(0x80080684, "GTMAIN.EXE");
    return gt_pad_poll(&gtmain_pad_poll_profile);
}

uint32 gt_pad_poll(const GT_PAD_POLL_PROFILE *profile)
{
    uint32 first = r_u32(profile->state), index, limit, base, control, count;
    w_u32(profile->state + 24, 1);
    if (first) {
        count = r_u32(profile->counters);
        if ((sint32)count < 150) w_u32(profile->counters, count + 1u);
    }
    if (!r_u32(profile->state + 4)) {
        count = r_u32(profile->counters + 4);
        if ((sint32)count < 150) w_u32(profile->counters + 4, count + 1u);
    }
    if (!r_u32(profile->state - 24)) return 0;
    first = r_u32(profile->state);
    limit = r_u32(profile->state + 4);
    if ((sint32)limit < (sint32)first) return 0;
    base = r_u32(profile->state - 28);
    w_u32(profile->state - 12, 0); w_u32(profile->state - 16, first);
    if (!profile->begin(base + 240u * first))
        profile->notify(r_u32(profile->state - 80), 65535);
    index = r_u32(profile->state - 16);
    limit = r_u32(profile->state + 4);
    w_u32(profile->state - 8, 0);
    while ((sint32)limit >= (sint32)index) {
        base = r_u32(profile->state - 28);
        (void)profile->step(base + 240u * index);
        index = r_u32(profile->state - 16);
        limit = r_u32(profile->state + 4);
    }
    control = r_u32(profile->state + 20); packet_hardware(control + 14u); w_u16(control + 14u, 136);
    return 0;
}
uint32 gt_pad_poll_notify(uint32 token, uint32 value, uint32 expected, uint32 state,
    uint32 (*notify)(uint32 state, uint32 value))
{
    if (token != expected) {
        gt_draft_failure("Unknown image pad poll callback", token);
    }
    return notify(state, value);
}
