#include "batch.h"
#include "game_local_stack.h"

uint32 sub_80025A04(sint32 mode, uint32 ordering, uint32 x, uint32 base_y,
    uint32 row_y, sint32 intensity, sint32 variant, uint32 side)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, start_x, end_x, color, pulse, result;
    FUNCTION_MARKER(0x80025A04, "GTOS.EXE");
    if (variant != 1) return variant;
    if (mode < 16) return 1;
    if (mode >= 20) return 0;
    frame = gtos_local_stack_push(0x20, 0x80025A04);
    corners = frame.address + 0x18;
    start_x = side ? x + 40 : x - 24;
    if (mode < 18) end_x = side ? x + 48 : x - 12;
    else end_x = side ? x + 31 : x - 29;
    w_u16(corners, start_x);
    w_u16(corners + 2, row_y + 16);
    w_u16(corners + 4, end_x);
    w_u16(corners + 6, base_y + 186);
    pulse = sub_80013F2C(0, intensity >> 1);
    sub_8001E4F4(0x8004ED20, ordering, end_x - 4, base_y + 182, pulse);
    color = sub_80013CBC(6, intensity);
    sub_8002E7FC(ordering, corners, color);
    w_u16(corners, side ? x + 32 : x - 16);
    w_u16(corners + 2, row_y + 16);
    w_u16(corners + 4, start_x);
    w_u16(corners + 6, row_y + 16);
    color = sub_80013CBC(6, intensity);
    result = sub_8002E7FC(ordering, corners, color);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_80025B90(sint32 action, uint32 ordering, uint32 x, uint32 y,
    sint32 intensity, sint32 variant, sint32 preset, uint32 side)
{
    uint32 sprite, index, text, palette = 3, color, draw_x = x;
    FUNCTION_MARKER(0x80025B90, "GTOS.EXE");
    if (variant != 2) {
        if ((uint32)action - 4 >= 16) return ((uint32)action - 4) << 2;
        switch (action) {
        case 4: index = 18; break;
        case 5: index = 21; break;
        case 6: index = 19; break;
        case 7: index = 20; break;
        case 8: index = 29; draw_x -= 8; break;
        case 9: index = 31; draw_x -= 8; break;
        case 10: index = 28; draw_x -= 8; break;
        case 11: index = 30; draw_x -= 8; break;
        case 12: index = 2; break;
        case 13: index = 3; break;
        case 14: index = 0; break;
        case 15: index = 1; break;
        case 16: index = preset < 5 ? side + 14 : 15 - side; draw_x -= 8; break;
        case 17: index = preset < 5 ? side + 12 : 13 - side; draw_x -= 8; break;
        case 18: index = preset < 5 ? side + 8 : 9 - side; draw_x -= 8; break;
        case 19: index = preset < 5 ? side + 6 : 7 - side; draw_x -= 8; break;
        }
        sprite = 0x8004EB20 + (index << 4);
        return sub_8001E4F4(sprite, ordering, draw_x, y, intensity >> 1);
    }
    if ((uint32)action - 4 >= 16) return 0;
    switch (action) {
    case 4: index = 18; break;
    case 5: index = 21; break;
    case 6: index = 19; break;
    case 7: index = 20; break;
    case 14: case 17: index = 4; break;
    case 15: case 18: index = 5; break;
    case 8: text = 0x8004C624; goto text_symbol;
    case 9: text = 0x8004C628; goto text_symbol;
    case 10: case 19: text = 0x8004C61C; goto text_symbol;
    case 11: text = 0x8004C620; goto text_symbol;
    case 12: text = 0x8004C618; palette = 5; goto text_symbol;
    case 13: text = 0x8004C614; palette = 5; goto text_symbol;
    case 16: return 0x80025E24;
    }
    sprite = 0x8004EB20 + (index << 4);
    return sub_8001E4F4(sprite, ordering, x, y, intensity >> 1);
text_symbol:
    sub_8002B460(2);
    color = sub_80013CBC(palette, intensity >> 1);
    sub_8002B544(color);
    return sub_8002B6E0(ordering, x + 4, y, text);
}

uint32 sub_80025E48(uint32 ordering, uint32 x, uint32 base_y, sint32 intensity,
    uint32 rows, uint32 settings, uint32 player, sint32 selected, uint32 reserved, uint32 enabled)
{
    sint32 levels[11];
    uint32 offsets[8] = { 3, 4, 5, 8, 6, 7, 0, 1 };
    uint32 variant, mapping, preset = 0, index, width, color, action;
    sint32 visible, active, row_y, arrow_y, text_x;
    FUNCTION_MARKER(0x80025E48, "GTOS.EXE");
    variant = r_u8(0x8007633C + player);
    w_u8(0x8007633E, enabled);
    for (index = 0; index < 11; ++index) {
        active = r_s8(0x8007633E);
        levels[index] = intensity;
        if (index == selected && active) levels[index] = sub_80013F2C(0, intensity);
    }
    if (!variant) levels[2] >>= 1;
    if (variant == 1) {
        mapping = settings + 26;
        preset = r_u8(settings + 39);
        visible = r_s8(0x8004DC79);
        active = r_s8(0x8007633E);
        if (visible && active) {
            arrow_y = r_s16(rows + 0x68) + 16;
            color = sub_80013CBC(0, intensity);
            sub_8001EE3C(ordering, x - 16, arrow_y, color);
            color = sub_80013CBC(0, intensity);
            sub_8001EDF4(ordering, x + 32, arrow_y, color);
        }
    } else if (!variant) mapping = settings + 1;
    else if (variant == 2) mapping = settings + 10;
    else goto banner;
    if (r_s8(0x8007633E)) {
        sub_8002B460(1);
        sub_8002B544(gtmain_menu_gray(levels[0] >> 1));
        width = sub_8001F1B4(1, 0x80077705, 0);
        text_x = x - (uint32)((sint32)width >> 1) + 4;
        row_y = r_s16(rows + 0x66) - 20;
        sub_8002B6E0(ordering, text_x, row_y, 0x80077705);
        sub_8002B544(gtmain_menu_gray(levels[1] >> 1));
        width = sub_8001F1B4(1, 0x80078E71, 0);
        text_x = x - (uint32)((sint32)width >> 1) + 4;
        row_y = r_s16(rows + 0x66) - 12;
        sub_8002B6E0(ordering, text_x, row_y, 0x80078E71);
    }
    action = r_u8(mapping + 2);
    row_y = r_s16(rows + 0x66);
    sub_80025444(action, ordering, x, base_y, row_y, levels[2], variant,
        intensity >> 1, player);
    for (index = 0; index < 8; ++index) {
        action = r_u8(mapping + offsets[index]);
        row_y = r_s16(rows + 0x68 + 2 * index);
        sub_80025B90(action, ordering, x, row_y, levels[index + 3], variant,
            preset, index == 1);
    }
    action = r_u8(mapping + 3);
    row_y = r_s16(rows + 0x68);
    sub_80025A04(action, ordering, x, base_y, row_y, intensity >> 1, variant, player);
banner:
    if (variant < 3)
        return sub_8001E4F4(0x8004ECB0 + (variant << 4), ordering,
            player ? x + 8 : x - 52, base_y + 162, intensity >> 2);
    return intensity >> 2;
}
