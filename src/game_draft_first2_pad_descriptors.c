#include "game_pad_poll.h"
#include "game_first2_registry.h"



/* GTMAIN.EXE 8007FC84 */
uint32 gtmain_pad_command_clear(uint32 port)
{
    uint32 result = r_u8(port + 54u);
    w_u8(port + 54u, 0);
    w_u8(port + 55u, (uint8)result);
    return result;
}

/* GTMAIN.EXE 8007FC94 */
uint32 gtmain_pad_command_byte(uint32 port)
{
    sint32 index = (sint32)r_u8(port + 69u) - 3;
    uint8 command = r_u8(port + 54u);
    if (command) {
        uint8 count = r_u8(port + 53u);
        if (index >= count) return command == 77u ? 255u : 0u;
        return r_u8(r_u32(port + 44u) + (uint32)index);
    }
    if (index < 6 && !r_u8(port + 87u + (uint32)index)) return 0;
    if (index >= r_u8(port + 52u)) return 0;
    return r_u8(r_u32(port + 40u) + (uint32)index);
}

/* GTMAIN.EXE 8007FD50 */
void gtmain_pad_command_select(uint32 port)
{
    uint32 index;
    for (index = 0; index < 6u; ++index) w_u8(port + 87u + index, 0);
    if (r_u16(port + 230u) && r_u32(port + 40u)) {
        uint32 slots = r_u8(port + 52u), descriptor = 0;
        if (slots >= 7u) slots = 6;
        while (descriptor < r_u8(port + 233u)) {
            uint32 entries = r_u32(port + 4u), offset = descriptor * 5u;
            uint32 mask = r_u8(entries + offset + 2u) ? 255u : 1u;
            uint32 data = r_u32(port + 40u), slot;
            uint32 found = 0;
            for (slot = 0; slot < slots; ++slot) {
                if (r_u8(port + 93u + slot) == descriptor && (r_u8(data + slot) & mask)) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                sint32 sum = (sint32)(r_u32(0x800B1F04u) + r_u8(r_u32(port + 4u) + offset + 3u));
                if (sum < 61) {
                    w_u32(0x800B1F04u, (uint32)sum);
                    for (slot = 0; slot < slots; ++slot)
                        if (r_u8(port + 93u + slot) == descriptor) w_u8(port + 87u + slot, 1);
                }
            }
            ++descriptor;
        }
    } else {
        uint32 kind = r_u8(port + 232u);
        if ((kind == 4u || kind == 5u || kind == 7u) && !r_u16(port + 230u) && r_u8(port + 52u) >= 2u) {
            uint32 data = r_u32(port + 40u);
            if ((r_u8(data) & 0xC0u) == 64u && (r_u8(data + 1u) & 1u) &&
                (sint32)(r_u32(0x800B1F04u) + 10u) < 61) {
                w_u8(port + 88u, 1); w_u8(port + 87u, 1);
                w_u32(0x800B1F04u, r_u32(0x800B1F04u) + 10u);
            }
        } else if (r_u8(port + 232u) == 3u) {
            w_u8(port + 87u, 1);
        } else if (!r_u16(port + 230u)) {
            sint32 slot;
            for (slot = 5; slot >= 0; --slot) w_u8(port + 87u + (uint32)slot, 1);
        }
    }
}

/* GTMAIN.EXE 80081424 */
uint32 gtmain_pad_port_failure(uint32 port)
{
    return gt_pad_port_failure_for_image(0x800B1F0Cu, port);
}

/* GTMAIN.EXE 80080914 */
/* Original: GTMAIN.EXE:sub_80080914. */ static const GT_PAD_PORT_PROFILE gtmain_pad_port_profile = {
    0x800B1F0C, 0x800C4BF0, gt_native_pad_set_rc2_wait, gt_pad_descriptor_invoke, gt_native_pad_wait_rx_ready
};

uint32 gtmain_pad_port_begin(uint32 port)
{
    FUNCTION_MARKER(0x80080914, "GTMAIN.EXE");
    return gt_pad_port_begin(port, &gtmain_pad_port_profile);
}

/* GTMAIN.EXE 8007FB90 */
sint32 gtmain_pad_next_port(sint32 reason)
{
    return (sint32)gt_native_pad_next_port(0x800B1F0Cu, (uint32)reason);
}

uint32 gt_pad_port_begin(uint32 port, const GT_PAD_PORT_PROFILE *profile)
{
    uint32 control = r_u32(profile->state + 20), count_address, index;
    sint32 count;
    w_u16(control + 10u, 64); w_u16(control + 10u, 0);
    w_u16(control + 8u, 13); w_u16(control + 14u, 136);
    profile->snapshot(profile->timer, r_u8(port + 232u) == 8u ? 80u : 145u);
    index = r_u32(profile->state - 16);
    control = r_u32(profile->state + 20);
    w_u16(control + 10u, index ? 12291u : 4099u);
    count_address = profile->state + 8 + 4u * index;
    count = r_s32(count_address);
    if (count >= 0) {
        if (count > 0) do {
            uint32 remaining;
            count_address = profile->state + 8 + 4u * r_u32(profile->state - 16);
            remaining = r_u32(count_address) - 1u;
            w_u32(count_address, remaining);
            {
                uint32 children = r_u32(port + 12u);
                uint32 callback = r_u32(profile->state - 48);
                profile->callback(profile->state, callback, children + 240u * remaining);
            }
            count = r_s32(profile->state + 8 + 4u * r_u32(profile->state - 16));
        } while (count > 0);
        count_address = profile->state + 8 + 4u * r_u32(profile->state - 16);
        if (!r_u32(count_address)) {
            uint32 token = r_u32(profile->state - 48);
            w_u32(count_address, 0xFFFFFFFFu);
            profile->callback(profile->state, token, port);
            profile->callback(profile->state, r_u32(profile->state - 44), port);
        }
    }
    control = r_u32(profile->state + 20);
    if (r_u16(control + 4u) & 0x200u) {
        w_u16(control + 10u, r_u16(control + 10u) | 0x10u);
        if (r_u16(control + 4u) & 0x200u) {
            w_u8(control, 1);
            (void)profile->wait(profile->state);
            (void)r_u8(r_u32(profile->state + 20));
            return 0;
        }
        w_u32(r_u32(profile->state + 16), 0xFFFFFF7Fu);
    }
    if (r_u8(port + 80u) && r_u8(port + 54u)) return 0;
    w_u8(r_u32(port + 60u), 0);
    return 1;
}
