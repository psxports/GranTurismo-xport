#include "batch.h"
#include "game_local_stack.h"

sint32 sub_8002648C(sint32 selection, uint32 input, uint32 reserved, uint32 settings, sint32 mode)
{
    uint32 first, second, third, buttons;
    FUNCTION_MARKER(0x8002648C, "GTOS.EXE");
    first = r_u8(settings + 12);
    second = r_u8(settings + 13);
    third = r_u8(settings + 14);
    if (mode >= 0 && mode < 2) return selection;
    buttons = r_u16(input + 4);
    buttons |= r_u16(input + 8);
    if (buttons & 16) {
        sub_8001409C(0);
        selection = (uint32)selection - 1;
        switch (selection) {
        case -1: return 7;
        case 7: selection = 5; goto left_third;
        case 5: case 6:
left_third:
            if (third >= 16) return selection;
            selection = 4;
            goto left_second;
        case 3: case 4:
left_second:
            if (second >= 16) return selection;
            selection = 1;
            goto left_first;
        case 0: case 1: case 2:
left_first:
            return first < 16 ? 7 : selection;
        default: return selection;
        }
    }
    if (!(buttons & 64)) return selection;
    sub_8001409C(0);
    selection = (uint32)selection + 1;
    switch (selection) {
    case 8: selection = 0; goto right_first;
    case 0: case 1: case 2:
right_first:
        if (first >= 16) return selection;
        selection = 3;
        goto right_second;
    case 3: case 4:
right_second:
        if (second >= 16) return selection;
        selection = 5;
        goto right_third;
    case 5: case 6:
right_third:
        return third < 16 ? 7 : selection;
    default: return selection;
    }
}

sint32 sub_80026484(sint32 selection, uint32 input, uint32 reserved, uint32 settings)
{
    FUNCTION_MARKER(0x80026484, "GTOS.EXE");
    return sub_8002648C(selection, input, reserved, settings, r_s8(0x8004EB1C));
}

sint32 sub_800265CC(sint32 selection, uint32 input, uint32 alternate, uint32 player, uint32 settings)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 variant, mode, device, mapping, buttons, pressed, axis, lower_byte, upper_byte;
    sint32 sample, lower, upper, value, result = 0, apply = 0, reconcile = 0, difference;
    FUNCTION_MARKER(0x800265CC, "GTOS.EXE");
    variant = r_u8(0x8007633C + player);
    mode = r_u8(0x8004EB1C);
    device = r_u32(0x80076334 + (player << 2));
    mapping = settings + 10;
    if (mode < 2) {
        buttons = r_u16(input + 4);
        buttons |= r_u16(alternate + 4);
        if (buttons & 0x9000) {
            sub_8001409C(3);
            w_u8(0x8004EB1C, 3);
            return -1;
        }
    }
    pressed = r_u16(input + 4);
    if (variant != 2) {
        sub_8001409C(6);
        w_u8(0x8004EB1C, 3);
        return -1;
    }
    axis = r_u8(mapping + 2);
    mode = r_s8(0x8004EB1C);
    sample = r_u8(device + axis - 12);
    if (!mode) {
        if (!(pressed & 0x800)) return 0;
        sub_8001409C(5);
        w_u8(0x8007633F, sample);
        w_u8(0x8004EB1C, 1);
        return 0;
    }
    if (mode == 1) {
        if (!(pressed & 0x800)) return 0;
        sub_8001409C(5);
        lower_byte = r_u8(0x8007633F);
        w_u8(0x80076340, sample);
        lower = sub_800262B8(lower_byte, sample);
        lower_byte = r_u8(0x8007633F);
        upper_byte = r_u8(0x80076340);
        upper = sub_800262D4(lower_byte, upper_byte);
        w_u8(0x8007633F, lower);
        w_u8(0x80076340, upper);
        w_u8(0x8004EB1C, 2);
        reconcile = 1;
    } else {
        if (selection >= 0 && selection <= 2) axis = r_u8(mapping + 2);
        else if (selection == 3 || selection == 4) axis = r_u8(mapping + 3);
        else if (selection == 5 || selection == 6) axis = r_u8(mapping + 4);
        else axis = 0;
        if (axis >= 16 && (pressed & 0x800)) {
            apply = 1;
            sample = r_u8(device + axis - 12);
        }
        buttons = r_u16(input + 4);
        buttons |= r_u16(input + 8);
        pressed = r_u16(alternate + 4);
        pressed |= r_u16(alternate + 8);
        buttons |= pressed;
        switch (selection) {
        case 0:
            lower = sub_800262D4(64, r_u8(0x8007633F));
            upper = sub_800262B8(192, r_u8(0x80076340));
            value = sub_8002638C(r_u8(mapping + 9), lower, upper, buttons & 0x80, buttons & 0x20);
            w_u8(mapping + 9, value);
            if (apply) {
                sub_8001409C(5);
                w_u8(mapping + 9, sub_80026290(sample, lower, upper));
            }
            reconcile = 1;
            break;
        case 1:
            value = r_u8(mapping + 11);
            lower = r_u8(mapping + 10);
            value = sub_8002638C(value, lower, 127, buttons & 0x80, buttons & 0x20);
            w_u8(mapping + 11, value);
            if (apply) {
                sub_8001409C(5);
                difference = sample - r_u8(mapping + 9);
                if (difference < 0) difference = -difference;
                lower = r_u8(mapping + 10);
                w_u8(mapping + 11, sub_80026290(difference, lower, 127));
            }
            reconcile = 1;
            break;
        case 2:
            value = r_u8(mapping + 10);
            upper = r_u8(mapping + 11);
            value = sub_8002638C(value, 0, upper, buttons & 0x80, buttons & 0x20);
            w_u8(mapping + 10, value);
            if (apply) {
                sub_8001409C(5);
                difference = sample - r_u8(mapping + 9);
                if (difference < 0) difference = -difference;
                upper = r_u8(mapping + 11);
                w_u8(mapping + 10, sub_80026290(difference, 0, upper));
            }
            reconcile = 1;
            break;
        case 3: case 5:
            axis = selection == 3 ? 13 : 15;
            value = r_u8(mapping + axis);
            lower = r_u8(mapping + axis - 1) + 1;
            value = sub_8002638C(value, lower, 255, buttons & 0x80, buttons & 0x20);
            w_u8(mapping + axis, value);
            if (apply) {
                sub_8001409C(5);
                lower = r_u8(mapping + axis - 1) + 1;
                w_u8(mapping + axis, sub_80026290(sample, lower, 255));
            }
            break;
        case 4: case 6:
            axis = selection == 4 ? 12 : 14;
            value = r_u8(mapping + axis);
            upper = r_u8(mapping + axis + 1) - 1;
            value = sub_8002638C(value, 1, upper, buttons & 0x80, buttons & 0x20);
            w_u8(mapping + axis, value);
            if (apply) {
                sub_8001409C(5);
                upper = r_u8(mapping + axis + 1) - 1;
                w_u8(mapping + axis, sub_80026290(sample, 1, upper));
            }
            break;
        case 7:
            pressed = r_u16(input + 4);
            pressed |= r_u16(alternate + 4);
            if (pressed & 0x6000) {
                sub_8001409C(5);
                result = -1;
                w_u8(0x8004EB1C, 3);
            }
            break;
        }
    }
    if (reconcile) {
        frame = gtos_local_stack_push(0x28, 0x800265CC);
        value = r_u8(mapping + 9);
        lower = r_u8(0x8007633F);
        w_u32(frame.address + 0x18, value);
        value = r_u8(mapping + 10);
        w_u32(frame.address + 0x1C, value);
        value = r_u8(mapping + 11);
        upper = r_u8(0x80076340);
        w_u32(frame.address + 0x20, value);
        sub_800262F0(frame.address + 0x18, frame.address + 0x1C, frame.address + 0x20, lower, upper);
        value = r_s32(frame.address + 0x18);
        w_u8(mapping + 9, value);
        value = r_s32(frame.address + 0x1C);
        w_u8(mapping + 10, value);
        value = r_s32(frame.address + 0x20);
        w_u8(mapping + 11, value);
        gtos_local_stack_pop(frame);
    }
    return result;
}
