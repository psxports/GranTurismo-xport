#include "batch.h"

sint32 sub_8001B584(uint32 player, uint32 input, uint32 category_selector, uint32 selector, uint32 entries, uint32 progress, uint32 first_transition, uint32 second_transition)
{
    sint32 category, selected, choice, count;
    uint32 pressed, style, car;
    FUNCTION_MARKER(0x8001B584, "GTOS.EXE");
    sub_80019824(player);
    category = r_s8(0x800787D3 + player);
    choice = r_s8(selector + 1);
    sub_80018274(category, choice, player);
    switch (r_s8(0x800792B0 + player)) {
    case 0:
        selected = sub_80022AE4(category_selector, input);
        if (selected == -2) return -1;
        if (selected == -1) return 0;
        sub_8001409C(5);
        w_u8(0x800787D3 + player, selected);
        w_u8(selector, r_u8(0x8004DF20 + (uint32)selected));
        w_u8(0x800792B0 + player, 1);
        sub_8001B414(player);
        return 0;
    case 1:
        selected = sub_80023D98(selector, input);
        if (selected == -2) {
            sub_8001409C(3);
            w_u8(0x800792B0 + player, 0);
            sub_800198CC(player);
            return 0;
        }
        if (selected == -1) {
            pressed = r_u16(input + 4);
            choice = r_s8(0x80079270 + player);
            if (pressed & 16) {
                --choice;
                if (choice < 0) choice = r_s8(0x80079278 + player) - 1;
            }
            if (pressed & 64) {
                count = r_s8(0x80079278 + player);
                ++choice;
                if (choice >= count) choice = 0;
            }
            if (choice != r_s8(0x80079270 + player)) sub_8001409C(0);
            w_u8(0x80079270 + player, choice);
            return 0;
        }
        if (selected == -3) {
            style = r_u8(0x80079290 + player) ^ 1;
            w_u8(0x80079290 + player, style);
            category = r_s8(0x800787D3 + player);
            choice = r_s8(selector + 1);
            sub_80018D08(category, choice, (sint8)style);
            choice = r_s8(selector + 1);
            style = r_s8(0x80079290 + player);
            sub_80018DBC(entries, progress, choice, style);
            choice = r_s8(selector + 1);
            sub_80018240(choice, player);
            category = r_s8(0x800787D3 + player);
            choice = r_s8(selector + 1);
            count = sub_800125CC(category, choice);
            w_u8(0x80079278 + player, count);
            choice = r_s8(selector + 1);
            selected = sub_80019720(count, choice, player);
            w_u8(0x80079270 + player, selected);
            w_u16(0x80079274 + player * 2, 3584);
            return 0;
        }
        sub_8001409C(5);
        car = r_u8(0x80079270 + player);
        w_u8(0x800787D5 + player, selected);
        w_u8(0x800792B0 + player, 2);
        w_u8(0x800787D7 + player, car);
        gtmain_menu_transition_enter(first_transition);
        return 0;
    case 2:
        selected = sub_8001F24C(first_transition, input);
        if (selected == -2) {
            sub_8001409C(3);
            w_u8(0x800792B0 + player, 1);
        } else if (selected != -1) {
            sub_8001409C(5);
            w_u8(0x800787D9 + player, selected);
            w_u8(0x800792B0 + player, 24);
            gtmain_menu_transition_enter(second_transition);
        }
        return 0;
    case 4:
        w_u8(0x800792B0 + player, 24);
        gtmain_menu_transition_enter(second_transition);
        return 0;
    case 24:
        selected = sub_8001F24C(second_transition, input);
        if (selected == -2) {
            sub_8001409C(3);
            w_u8(0x800792B0 + player, 2);
            sub_8001F240(first_transition);
            return 0;
        }
        if (selected == -1) return 0;
        sub_8001409C(5);
        w_u8(0x800792B0 + player, 25);
        w_u8(0x800787DB + player, selected);
        return 1;
    case 25:
        if (!(r_u16(input + 4) & 0x9000)) return 1;
        sub_8001409C(3);
        w_u8(0x800792B0 + player, 24);
        sub_8001F240(second_transition);
        return 0;
    default:
        w_u8(0x800792B0 + player, r_u8(0x800792B0 + player) + 1);
        return 0;
    }
}

sint32 sub_8001BA1C(void)
{
    uint32 input;
    sint32 first, second, result = 0;
    FUNCTION_MARKER(0x8001BA1C, "GTOS.EXE");
    input = r_u32(0x80078588);
    sub_80012718();
    if (!r_s8(input)) return 0;
    first = sub_8001B584(0, input + 2, 0x8004E2B0, 0x8004E454,
        0x8004E424, 0x800792A0, 0x8004E464, 0x8004E474);
    second = sub_8001B584(1, input + 76, 0x8004E2C0, 0x8004E4B4,
        0x8004E484, 0x80079280, 0x8004E4C4, 0x8004E4D4);
    if (first < 0 || second < 0) {
        sub_8001409C(2);
        result = 1;
        sub_80019924();
        sub_800198CC(0);
        sub_800198CC(1);
        sub_800125EC();
    }
    if (first > 0 && second > 0) {
        sub_8001409C(4);
        result = 3;
        sub_80013C00(0x8004E3AC);
        w_u8(0x800792B0, 3);
        w_u8(0x800792B1, 3);
    }
    return result;
}
