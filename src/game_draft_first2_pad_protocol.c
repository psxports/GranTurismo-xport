#include "game_pad_poll.h"
#include "game_first2_registry.h"
#include "xport_trace.h"
#include "psx.h"

static void pad_mmio_boundary(uint32 address)
{
    /* TODO Bind actual native SIO IRQ and timer services */
    if (address >= 0x1F801000u && address < 0x1F802000u)
        gt_draft_failure("Native pad SIO IRQ timer adapter", address);
}
static uint32 pad_read8(uint32 address) { pad_mmio_boundary(address); return r_u8(address); }
static uint32 pad_read16(uint32 address) { pad_mmio_boundary(address); return r_u16(address); }
static uint32 pad_read32(uint32 address) { pad_mmio_boundary(address); return r_u32(address); }
static void pad_write8(uint32 address, uint32 value) { pad_mmio_boundary(address); w_u8(address, value); }
static void pad_write16(uint32 address, uint32 value) { pad_mmio_boundary(address); w_u16(address, value); }
static void pad_write32(uint32 address, uint32 value) { pad_mmio_boundary(address); w_u32(address, value); }
void gt_native_pad_set_rc2_wait(uint32 timer, uint32 value)
{
    uint32 counter = r_u16(0x1F801120u);
    w_u32(timer + 4u, value);
    w_u32(timer, counter);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("PAD timer snapshot route", timer);
    }
}

uint32 gt_native_pad_check_rc2_wait(uint32 timer)
{
    uint32 current = r_u16(0x1F801120u);
    uint32 start = r_u32(timer);
    uint32 mode;
    uint32 limit;
    uint32 elapsed;

    if (current < start) {
        if (r_u16(0x1F801128u)) {
            current += r_u16(0x1F801128u);
        } else {
            current += 0x10000u;
        }
    }
    mode = r_u16(0x1F801124u);
    start = r_u32(timer);
    limit = r_u32(timer + 4u);
    elapsed = current - start;
    if (!(mode & 0x200u)) {
        elapsed >>= 3;
    }
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE) {
        gt_draft_failure("PAD timer expiry route", timer);
    }
    return elapsed >= limit;
}

static uint32 pad_serial_port(uint32 state)
{
    uint32 port = r_u32(state - 16u);
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE || port >= 2u) {
        gt_draft_failure("PAD serial selected port", state);
    }
    return port;
}

uint32 gt_native_pad_wait_rx_ready(uint32 state)
{
    uint32 port = pad_serial_port(state);
    uint32 ready;
    do {
        ready = psx_pad_serial_ready(port);
    } while (!ready);
    return ready;
}

uint32 gt_native_pad_clear_sio0_irq(uint32 state)
{
    /* the native serial service owns the completed ACK pulse */
    return psx_pad_serial_release_ack(pad_serial_port(state));
}

static uint32 pad_expired(void)
{
    return gt_native_pad_check_rc2_wait(0x800C4BF0u);
}

static uint32 pad_port_callback(uint32 token, uint32 port)
{
    if (token == 0x8007FB28u)
        return psx_pad_owner_cleanup(port);
    if (token == 0x8007FC84u) return gtmain_pad_command_clear(port);
    if (token == 0x800811C0u) return sub_800811C0(port);
    if (token == 0x800810ECu) return sub_800810EC(port);
    if (token == 0x80081500u) return gtmain_pad_response_pending(port);
    if (token == 0x8007FB90u) return (uint32)gtmain_pad_next_port((sint32)port);
    /* TODO Bind actual native callback result for the remaining token */
    gt_draft_failure("Native pad protocol callback", token);
}
static void pad_reset_callback(uint32 port)
{
    uint32 token = r_u32(0x800B1EC0u);
    if (token == 0x8007FB28u) gtmain_pad_reset_port(port);
    else (void)pad_port_callback(token, port);
}
static uint32 pad_stage_callback(uint32 token, uint32 port)
{
    if (token == 0x80080B28u) return (uint32)gtmain_pad_protocol_step(port);
    if (token == 0x80080FFCu) return gtmain_pad_serial_ack();
    if (token == 0x8008108Cu) return gtmain_pad_serial_wait();
    /* TODO Bind remaining stage callbacks with their actual port ABI */
    return gt_draft_unresolved_call(token, port, 0, 0, 0, 0, 0, 0, 0);
}
static void pad_prepare_state_callback(uint32 token, uint32 port)
{
    if (token == 0x80081554u) {
        gtend_pad_sdk_send_load_info(port);
        return;
    }
    gtend_pad_send_callback(token, port);
}
static uint32 pad_response_state_callback(uint32 token, uint32 port)
{
    return gt_pad_response_invoke(token, port);
}

/* GTMAIN.EXE 80081500 */
uint32 gtmain_pad_response_pending(uint32 port)
{
    if (!r_u16(port + 230u)) return 1;
    return r_u8(port + 70u) != 255u;
}

/* GTMAIN.EXE 80081DE4 */
uint32 gtmain_pad_config_command(uint32 port, uint8 enabled)
{
    w_u8(port + 54u, 67);
    w_u32(port + 44u, port + 36u);
    w_u8(port + 36u, enabled);
    w_u8(port + 53u, 1);
    return 1;
}

/* GTMAIN.EXE 800810B8 */
uint32 sub_800810B8(void)
{
    FUNCTION_MARKER(0x800810B8, "GTMAIN.EXE");
    w_u32(0x800B1ED4u, 0x800810ECu);
    w_u32(0x800B1ED8u, 0x80081500u);
    w_u32(0x800B1EDCu, 0x800811C0u);
    return 0x800811C0u;
}

/* GTMAIN.EXE 8008108C */
/* Original: GTMAIN.EXE:sub_8008108C. */ uint32 gtmain_pad_serial_wait(void)
{
    uint32 control = r_u32(0x800B1F20u), value;
    do value = pad_read16(control + 4u) & 2u; while (!value);
    return value;
}

/* GTMAIN.EXE 800810EC */
uint32 sub_800810EC(uint32 port)
{
    FUNCTION_MARKER(0x800810EC, "GTMAIN.EXE");
    uint32 state;
    if (r_u8(r_u32(port + 60u)) == 243u && !r_u8(port + 232u)) {
        gtmain_pad_config_command(port, 0);
        return 0;
    }
    state = r_u8(port + 70u);
    if (state == 1u) gtmain_pad_config_command(port, 1);
    else if (state == 254u) gtmain_pad_config_command(port, 0);
    else if (state && state != 255u) {
        uint32 token = r_u32(port + 20u);
        pad_prepare_state_callback(token ? token : 0x80081554u, port);
    }
    return 0;
}

/* GTMAIN.EXE 800811C0 */
uint32 sub_800811C0(uint32 port)
{
    FUNCTION_MARKER(0x800811C0, "GTMAIN.EXE");
    uint32 input = r_u32(port + 60u);
    uint32 kind = r_u8(input) >> 4;
    uint32 old_kind = r_u8(port + 232u), state, result;
    w_u8(port + 232u, kind);
    if (kind == 15u) w_u8(port + 232u, old_kind);
    else {
        uint32 index = 2u, length;
        w_u8(r_u32(port + 48u), 0);
        input = r_u32(port + 60u);
        {
            uint32 output = r_u32(port + 48u);
            w_u8(output + 1u, r_u8(input));
        }
        length = r_u8(port + 68u);
        while (index < length) {
            uint32 source = r_u32(port + 60u);
            uint32 destination = r_u32(port + 48u);
            uint32 value = r_u8(source + index);
            w_u8(destination + index, value);
            length = r_u8(port + 68u);
            ++index;
        }
    }
    if ((!r_u8(r_u32(port + 60u) + 1u) &&
        (r_u8(port + 70u) != 1u || r_u32(port + 20u)) && !r_u8(port + 80u)) ||
        (!gtmain_pad_response_pending(port) && !r_u8(port + 55u) && !r_u8(port + 74u) &&
        r_u8(port + 232u) != old_kind)) pad_reset_callback(port);
    state = (r_u8(port + 70u) - 2u) & 255u;
    w_u8(port + 74u, 0);
    if (state < 252u && r_u8(r_u32(port + 60u)) != 243u) pad_reset_callback(port);
    state = r_u8(port + 70u);
    if (state && state != 255u) {
        result = r_u8(port + 54u);
        if (!result) return result;
    }
    if (state == 1u) {
        result = r_u8(port + 70u);
        w_u8(port + 71u, 0);
    } else if (state >= 2u) {
        if (state == 254u) { w_u8(port + 70u, 255); return 255; }
        if (state == 255u) return 255;
        {
            uint32 token = r_u32(port + 24u);
            result = pad_response_state_callback(token ? token : 0x800815D8u, port);
            w_u8(port + 70u, r_u8(port + 70u) + result);
            return result;
        }
    } else {
        result = r_u8(port + 232u);
        if (!result) return result;
        result = r_u8(port + 70u);
        w_u8(port + 73u, 1);
    }
    ++result;
    w_u8(port + 70u, result);
    return result;
}

/* GTMAIN.EXE 80080FFC */
/* Original: GTMAIN.EXE:sub_80080FFC. */ uint32 gtmain_pad_serial_ack(void)
{
    uint32 irq = r_u32(0x800B1F1Cu), control = r_u32(0x800B1F20u);
    pad_write32(irq, 0xFFFFFF7Fu);
    if (pad_read16(control + 4u) & 0x80u) {
        do {
            if (pad_expired()) return 0;
            control = r_u32(0x800B1F20u);
        } while (pad_read16(control + 4u) & 0x80u);
    }
    control = r_u32(0x800B1F20u);
    pad_write16(control + 10u, pad_read16(control + 10u) | 0x10u);
    return 1;
}

static sint32 gtmain_pad_protocol_stage(uint32 token, uint32 port)
{
    if (token == 0x80081F58u) return gtmain_pad_packet_start(port);
    if (token == 0x80081F98u) return gtmain_pad_packet_command(port);
    if (token == 0x80082070u) return gtmain_pad_packet_length(port);
    if (token == 0x80082130u) return gtmain_pad_packet_ack(port);
    if (token == 0x800821BCu) return gtmain_pad_packet_read(port);
    return pad_stage_callback(token, port);
}

static const GT_PAD_STEP_PROFILE gtmain_pad_step_profile = {
    0x800B1F0C, 0x800C4BF0, gtmain_pad_protocol_stage, pad_port_callback,
    gt_native_pad_set_rc2_wait, gt_native_pad_clear_sio0_irq
};

/* GTMAIN.EXE 80080B28 */
/* Original: GTMAIN.EXE:sub_80080B28. */
sint32 gtmain_pad_protocol_step(uint32 port)
{
    FUNCTION_MARKER(0x80080B28, "GTMAIN.EXE");
    return gt_pad_protocol_step(port, &gtmain_pad_step_profile);
}

/* GTMAIN.EXE 80080BF0 */
/* Original: GTMAIN.EXE:sub_80080BF0. */ sint32 gtmain_pad_exchange(uint32 port, sint32 outgoing)
{
    uint32 control, value, result;
    if (outgoing < 0) {
        uint32 output;
        control = r_u32(0x800B1F20u);
        output = r_u32(port + 64u);
        result = pad_read8(control);
        w_u8(port + 68u, 255); w_u8(port + 69u, 1);
        w_u8(output, (uint8)~outgoing);
        control = r_u32(0x800B1F20u);
        while (!(pad_read16(control + 4u) & 1u)) {}
        while (!pad_expired()) {}
        pad_write8(r_u32(0x800B1F20u), (uint8)~outgoing);
        return (sint32)result;
    }
    value = 136;
    if ((r_u8(r_u32(port + 60u)) >> 4) == 8u && r_u8(port + 68u) >= 9u) value = 34;
    {
        uint32 counter, status;
        control = r_u32(0x800B1F20u);
        counter = pad_read16(0x1F801120u);
        status = pad_read16(control + 4u);
        w_u32(0x800C4BF4u, 430); w_u32(0x800C4BF0u, counter);
        while (!(status & 2u)) status = pad_read16(control + 4u);
    }
    control = r_u32(0x800B1F20u);
    {
        uint32 irq = r_u32(0x800B1F1Cu);
        result = pad_read8(control);
        pad_write16(control + 14u, value);
        if (!(pad_read32(irq) & 0x80u)) {
            do {
                if (pad_expired()) return -20;
                irq = r_u32(0x800B1F1Cu);
            } while (!(pad_read32(irq) & 0x80u));
        }
    }
    pad_write8(r_u32(0x800B1F20u), (uint8)outgoing);
    {
        uint32 position = r_u8(port + 69u), length = r_u8(port + 68u);
        uint32 input = r_u32(port + 60u);
        w_u8(port + 69u, (uint8)(position + 1u));
        w_u8(input + length, (uint8)result);
        w_u8(port + 68u, (uint8)(r_u8(port + 68u) + 1u));
    }
    return (sint32)result;
}

static const GT_PAD_EXCHANGE_PROFILE gtmain_pad_exchange_profile = {
    0x800B1F0C, 0x800C4BF0, gt_native_pad_set_rc2_wait, gt_native_pad_check_rc2_wait
};

/* GTMAIN.EXE 80080DC8 */
/* Original: GTMAIN.EXE:sub_80080DC8. */ sint32 gtmain_pad_exchange_timed(uint32 port, uint8 outgoing)
{
    FUNCTION_MARKER(0x80080DC8, "GTMAIN.EXE");
    return gt_pad_exchange_timed(port, outgoing, &gtmain_pad_exchange_profile);
}

sint32 gt_pad_protocol_step(uint32 port, const GT_PAD_STEP_PROFILE *profile)
{
    uint32 index = r_u32(profile->state - 12), previous;
    uint32 token = r_u32(profile->state + 52 + 4u * index);
    sint32 result;
    w_u32(profile->state - 12, index + 1u);
    result = profile->stage(token, port);
    if (result < 0) return profile->notify(r_u32(profile->state - 80), result);
    if (r_u32(profile->state - 12)) {
        profile->snapshot(profile->timer, 60);
        if (!profile->ack(profile->state)) (void)profile->notify(r_u32(profile->state - 80), -3);
    }
    index = r_u32(profile->state - 12);
    previous = index - 1u;
    if ((sint32)index >= 5) w_u32(profile->state - 12, previous);
    return previous;
}

sint32 gt_pad_exchange_timed(uint32 port, uint8 outgoing,
    const GT_PAD_EXCHANGE_PROFILE *profile)
{
    uint32 baud = 136, control, length, irq;
    uint8 received;
    if ((r_u8(r_u32(port + 60u)) >> 4) == 8u && r_u8(port + 68u) >= 9u) baud = 34;
    control = r_u32(profile->state + 20);
    while (!(pad_read16(control + 4u) & 2u)) {}
    profile->snapshot(profile->timer, 400);
    control = r_u32(profile->state + 20);
    received = pad_read8(control); length = r_u8(port + 68u);
    pad_write16(control + 14u, !length && (received >> 4) == 8u ? 34u : baud);
    irq = r_u32(profile->state + 16);
    if (!(pad_read32(irq) & 0x80u)) {
        uint32 start = r_u32(profile->timer), delay = r_u32(profile->timer + 4);
        do {
            uint32 counter = pad_read16(0x1F801120u), elapsed;
            if (counter < start) {
                if (pad_read16(0x1F801128u)) counter += pad_read16(0x1F801128u);
                else counter += 0x10000u;
            }
            elapsed = counter - start;
            if ((pad_read16(0x1F801124u) & 0x200u) && elapsed >= delay) return -2;
            if ((elapsed >> 3) >= delay) return -2;
        } while (!(pad_read32(irq) & 0x80u));
    }
    if (r_u8(port + 232u) != 8u && r_u32(profile->state - 12) == 2u) {
        profile->snapshot(profile->timer, 60);
        while (!profile->expired(profile->timer)) {}
    }
    pad_write8(r_u32(profile->state + 20), outgoing);
    {
        uint32 position = r_u8(port + 69u);
        length = r_u8(port + 68u);
        w_u8(port + 69u, (uint8)(position + 1u));
        if (length != 255u) {
            length = r_u8(port + 68u);
            w_u8(r_u32(port + 60u) + length, received);
        }
        w_u8(port + 68u, (uint8)(r_u8(port + 68u) + 1u));
    }
    return received;
}
