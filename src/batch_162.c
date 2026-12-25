#include "batch.h"

sint32 sub_8001B414(uint32 player)
{
    sint32 category, selected, count, result;
    FUNCTION_MARKER(0x8001B414, "GTOS.EXE");
    if (player == 0) {
        gtmain_menu_parameter_selector_reset(0x8004E454);
        category = r_s8(0x800787D3);
        sub_80018DF0(0x800792A0, category);
        category = r_s8(0x800787D3);
        selected = r_s8(0x8004E455);
        w_u8(0x80079290, 0);
        sub_80018D08(category, selected, 0);
        selected = r_s8(0x8004E455);
        sub_80018DBC(0x8004E424, 0x800792A0, selected, r_s8(0x80079290));
    } else if (player == 1) {
        gtmain_menu_parameter_selector_reset(0x8004E4B4);
        category = r_s8(0x800787D4);
        sub_80018DF0(0x80079280, category);
        category = r_s8(0x800787D4);
        selected = r_s8(0x8004E4B5);
        w_u8(0x80079291, 2);
        sub_80018D08(category, selected, 2);
        selected = r_s8(0x8004E4B5);
        sub_80018DBC(0x8004E484, 0x80079280, selected, r_s8(0x80079291));
    }
    sub_800197E4(player);
    w_u16(0x80079274 + player * 2, 3584);
    category = r_s8(0x800787D3 + player);
    count = sub_800125CC(category, 0);
    w_u8(0x80079278 + player, count);
    result = sub_80019720(count, 0, player);
    w_u8(0x80079270 + player, result);
    return result;
}
