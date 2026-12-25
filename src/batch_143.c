#include "batch.h"

sint32 sub_8001C8E0(sint32 value, sint32 minimum, sint32 maximum)
{
    FUNCTION_MARKER(0x8001C8E0, "GTOS.EXE");
    if (value < minimum) value = minimum;
    if (value >= maximum) value = (sint32)((uint32)maximum - 1);
    return value;
}

uint32 sub_8001C908(uint32 input)
{
    uint32 pressed, first, second, limit, settings, field, result;
    sint32 index, change = 0, value;
    FUNCTION_MARKER(0x8001C908, "GTOS.EXE");
    first = r_u16(input + 4);
    second = r_u16(input + 8);
    index = r_s8(0x8004E5B5);
    pressed = first | second;
    if (pressed & 128) {
        sub_8001409C(0);
        change = -1;
    }
    if (pressed & 32) {
        sub_8001409C(0);
        ++change;
    }
    limit = r_u16(0x8004E578 + 2u * (uint32)index);
    if (index >= 0 && index <= 2) {
        field = index == 0 ? 19 : index == 1 ? 28 : 21;
        settings = r_u32(0x800792B4);
        value = sub_8001C8E0(r_u8(settings + field) + change, 0, limit);
        settings = r_u32(0x800792B4);
        w_u8(settings + field, value);
        result = r_u32(0x800792B4);
        w_u8(result + (index == 0 ? 30 : index == 1 ? 40 : 33), value);
        return result;
    }
    if (index == 3 || index == 4) {
        field = index == 3 ? 15 : 16;
        settings = r_u32(0x800792B4);
        value = sub_8001C8E0(r_u8(settings + field) + change * 16, 0, limit);
        settings = r_u32(0x800792B4);
        w_u8(settings + field, value);
        return sub_8001017C();
    }
    if (index == 5) {
        settings = r_u32(0x800792B4);
        value = sub_8001C8E0(r_u8(settings + 14) + change, 0, limit);
        settings = r_u32(0x800792B4);
        w_u8(settings + 14, value);
        return value;
    }
    return (uint32)index << 2;
}

uint32 sub_8001CAE8(uint32 value)
{
    FUNCTION_MARKER(0x8001CAE8, "GTOS.EXE");
    if (value == 154) return 2;
    return value != 244;
}

uint32 sub_8001CB08(uint32 input)
{
    uint32 pressed, first, second, limit, settings, field, result;
    sint32 index, change = 0, value;
    FUNCTION_MARKER(0x8001CB08, "GTOS.EXE");
    first = r_u16(input + 4);
    second = r_u16(input + 8);
    index = r_s8(0x8004E619);
    pressed = first | second;
    if (pressed & 128) {
        sub_8001409C(0);
        change = -1;
    }
    if (pressed & 32) {
        sub_8001409C(0);
        ++change;
    }
    limit = r_u16(0x8004E5F0 + 2u * (uint32)index);
    if (index >= 0 && index <= 2) {
        field = index == 0 ? 5 : index == 1 ? 6 : 4;
        settings = r_u32(0x800792B4);
        value = sub_8001C8E0(r_u8(settings + field) + change, 0, limit);
        settings = r_u32(0x800792B4);
        w_u8(settings + field, value);
        return value;
    }
    if (index == 3) {
        settings = r_u32(0x800792B4);
        result = sub_8001CAE8(r_s16(settings));
        value = sub_8001C8E0((sint32)result + change, 0, limit);
        value = r_s16(0x8004E5E8 + ((uint32)value << 1));
        result = r_u32(0x800792B4);
        w_u16(result, value);
        return result;
    }
    return index < 2 ? 1 : 3;
}

sint32 sub_8001CC94(void)
{
    uint32 state, first, second, flags, descriptor, settings, selection_address;
    sint32 active, event, selection, result;
    FUNCTION_MARKER(0x8001CC94, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_80017C1C();
    sub_800253A4(r_u32(state + 152), 0);
    sub_800253A4(r_u32(state + 156), 1);
    if (!r_s8(state)) return 0;
    sub_800148C8();
    if (!r_s8(0x800762E8)) {
        first = r_u8(0x8004E5BC);
        second = r_u8(0x8004E620);
        w_u8(0x8004E5BC, first | 32);
        w_u8(0x8004E620, second | 32);
        event = sub_80023D98(0x8004E764, state + 2);
        active = r_s8(0x8004E772);
        if (!active && event == -1) {
            if (r_u16(state + 80) & 0x6000) {
                active = r_s8(0x8004E765);
                if (active < 5 && active >= 2) event = 0;
            }
        }
        if (event == -2) {
            sub_8001409C(2);
            return 1;
        }
        if (event == -1 || event == -3) return 0;
        active = r_s8(0x8004E765);
        if (active == 3 || active == 4) {
            uint32 player = active == 4;
            settings = player ? 0x8008174B : 0x80081722;
            if (!sub_80026418(player, settings)) {
                sub_8001409C(6);
                return 0;
            }
            flags = r_u8(0x8004E770);
            w_u8(0x8004E770, flags | 32);
            sub_8001409C(5);
            descriptor = player ? 0x8004E6F0 : 0x8004E6E0;
            gtmain_menu_selector_reset(descriptor);
            w_u8(descriptor + 1, 7);
            gtmain_menu_state_capture(descriptor);
        } else {
            gtmain_menu_selector_reset(0x8004E5B4);
            gtmain_menu_selector_reset(0x8004E618);
            gtmain_menu_selector_reset(0x8004E680);
            gtmain_menu_selector_reset(0x8004E690);
            flags = r_u8(0x8004E770);
            w_u8(0x8004E770, flags | 32);
            sub_8001409C(5);
        }
        w_u8(0x800762E8, 1);
        return 0;
    }
    flags = r_u8(0x8004E5BC);
    w_u8(0x8004E5BC, flags & 31);
    flags = r_u8(0x8004E620);
    active = r_s8(0x8004E765);
    w_u8(0x8004E620, flags & 31);
    switch (active) {
    case 0:
    case 1:
        descriptor = r_u32(0x8004E700 + 4u * (uint32)active);
        event = sub_80022AE4(descriptor, state + 2);
        if (event == -2) {
            sub_8001409C(3);
            goto stop_editing;
        }
        if (event == -1) {
            if (active) sub_8001CB08(state + 2);
            else sub_8001C908(state + 2);
            return 0;
        }
        sub_8001409C(5);
        goto stop_editing;
    case 2:
        if (!(r_u16(state + 4) & 8)) sub_80022AE4(0x8004E680, state + 2);
        if (!r_s8(0x8004E681)) {
            first = r_u16(state + 6);
            if (first & 0x6000) {
                sub_8001409C(5);
                goto stop_editing;
            }
            if (first & 0x9000) {
                sub_8001409C(3);
                goto stop_editing;
            }
        }
        if (!(r_u16(state + 78) & 8)) sub_80022AE4(0x8004E690, state + 76);
        if (!r_s8(0x8004E691)) {
            first = r_u16(state + 80);
            if (first & 0x6000) {
                sub_8001409C(5);
                goto stop_editing;
            }
            if (first & 0x9000) {
                sub_8001409C(3);
                goto stop_editing;
            }
        }
        selection = r_s8(0x8004E681);
        sub_8002524C(selection, state + 2, 0, 0x80081722);
        selection = r_s8(0x8004E691);
        sub_8002524C(selection, state + 76, 1, 0x8008174B);
        return 0;
    case 3:
    case 4:
        first = state + 2;
        second = state + 76;
        settings = active == 3 ? 0x80081722 : 0x8008174B;
        selection_address = active == 3 ? 0x8004E6E1 : 0x8004E6F1;
        selection = r_s8(selection_address);
        result = sub_80026484(selection, first, active == 4, settings);
        w_u8(selection_address, result);
        result = sub_80026484((sint8)result, second, active == 4, settings);
        w_u8(selection_address, result);
        gtmain_menu_state_capture(selection_address - 1);
        selection = r_s8(selection_address);
        result = active == 3 ? sub_800265CC(selection, first, second, 0, settings) :
            sub_800265CC(selection, second, first, 1, settings);
        if (result < 0) goto stop_editing;
        return 0;
    default:
        return 0;
    }
stop_editing:
    flags = r_u8(0x8004E770);
    w_u8(0x800762E8, 0);
    w_u8(0x8004E770, flags & 31);
    return 0;
}
