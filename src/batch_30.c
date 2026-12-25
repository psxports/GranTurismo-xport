#include "batch.h"

uint32 sub_8003BB14(uint32 state, uint32 port, uint32 slot)
{
    uint32 present, entry, request;
    uint8 sdk_state;
    sint32 actuators;
    FUNCTION_MARKER(0x8003BB14, "GTOS.EXE");
    present = 1u << (slot & 31);
    entry = state + slot * 8 + 16;
    sdk_state = PadGetState((sint32)port);
    w_u8(entry, sdk_state);
    actuators = r_u8(entry + 1);
    if (sdk_state == 2) actuators = 1;
    else if (!sdk_state) {
        present = 0;
        actuators = 0;
    } else if (sdk_state == 6) {
        actuators = PadInfoAct((sint32)port, -1, 0);
    }
    request = r_u8(entry + 2);
    w_u8(entry + 1, actuators);
    if (!request) return present;
    {
        uint32 small = r_u8(entry + 3);
        uint32 large = r_u8(entry + 4);
        if (actuators == 1) {
            if (!small) small = large >= 97;
            large = small;
            small = 64;
        }
        w_u8(entry + 5, small);
        w_u8(entry + 6, large);
        PadSetAct((sint32)port, (uint8 *)psx_addr(entry + 5, 2), 2);
    }
    if (sdk_state == 0 || sdk_state == 2)
        w_u8(entry + 2, 0);
    else if (sdk_state == 6 && PadSetActAlign((sint32)port, (uint8 *)psx_addr(0x8007371C, 6)))
        w_u8(entry + 2, 0);
    return present;
}

uint32 sub_8003BC70(uint32 state)
{
    uint32 physical, present = 0;
    FUNCTION_MARKER(0x8003BC70, "GTOS.EXE");
    for (physical = 0; physical < 2; ++physical) {
        uint32 packet = 0x8007AB10 + physical * 64;
        uint32 port = physical * 16;
        uint32 slot = physical * 4;
        w_u8(state + 16 + physical * 8, 0);
        if (r_u8(packet)) continue;
        present |= 1u << (physical + 8);
        if ((r_u8(packet + 1) & 0xF0) == 0x80) {
            uint32 tap;
            present |= 1u << (physical + 10);
            for (tap = 0; tap < 4; ++tap)
                present |= sub_8003BB14(state, port + tap, slot + tap);
        } else {
            present |= sub_8003BB14(state, port, slot);
        }
    }
    return present;
}

uint32 sub_8003AD4C(void)
{
    uint32 present, previous, changed, slot;
    FUNCTION_MARKER(0x8003AD4C, "GTOS.EXE");
    gtend_memory_copy(0x8007AB10, 0x8007AA90, 128);
    sub_8007BD58(0x8007AA80, 0, 16);
    present = sub_8003BC70(0x8007AA30);
    previous = r_u32(0x8007AA30);
    w_u32(0x8007AA30, present);
    changed = previous ^ present;
    w_u32(0x8007AA34, changed);
    for (slot = 0; slot < 8; ++slot) {
        uint32 type = 0;
        if (present & (1u << slot)) {
            uint32 packet = sub_8003ABDC(slot);
            uint32 count_address;
            type = r_u8(packet + 1);
            count_address = 0x8007AA80 + (type >> 4);
            w_u8(count_address, r_u8(count_address) + 1);
        }
        w_u8(0x8007AA38 + slot, type);
    }
    return changed;
}

uint32 sub_8003AC1C(uint32 state, uint32 packet)
{
    uint32 buttons = 0, kind, index, repeats = 0;
    uint32 clear = 1;
    FUNCTION_MARKER(0x8003AC1C, "GTOS.EXE");
    if (packet && !r_u8(packet)) {
        buttons = ~r_u16(packet + 2);
        kind = r_u8(packet + 1) & 0xF0;
        if (kind == 0x20) {
            uint32 first = r_u8(packet + 5);
            uint32 second = r_u8(packet + 6);
            uint32 third = r_u8(packet + 7);
            if (first >= 104) buttons |= 0x4000;
            if (second >= 104) buttons |= 0x8000;
            if (third >= 104) buttons |= 0x400;
            clear = 0;
        } else if (kind != 0x10 && kind != 0x30 && kind != 0x60) {
            clear = 0;
        }
    }
    if (clear) {
        buttons = 0;
        gtend_controller_buttons_clear(state);
    } else {
        gtend_controller_buttons_update(state, buttons & 0xFFFF);
    }
    for (index = 0; index < 16; ++index) {
        uint32 mask = 1u << index;
        sint32 repeat = gtend_controller_repeat(state + 10 + index * 4, buttons & mask);
        repeats |= mask & repeat;
    }
    w_u16(state + 8, repeats);
    return 0;
}
