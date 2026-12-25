#include "batch.h"
#include "game_local_stack.h"

uint32 sub_800253A4(uint32 device, uint32 player)
{
    uint32 type, result = 3;
    FUNCTION_MARKER(0x800253A4, "GTOS.EXE");
    w_u32(0x80076334 + (player << 2), device);
    if (!r_u8(device)) {
        type = r_u8(device + 1) & 0xF0;
        if (type == 0x40) {
            w_u8(0x8007633C + player, 0);
            return 3;
        }
        if (type == 0x20) result = 2;
        else if (type == 0x50 || type == 0x70) result = 1;
    }
    w_u8(0x8007633C + player, result);
    return result;
}

uint32 sub_80025444(sint32 mode, uint32 ordering, uint32 x, uint32 base_y,
    uint32 row_y, sint32 intensity, sint32 variant, sint32 line_intensity, uint32 side)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, color, width, pulse, sprite, marker_x, start_x, end_x, result;
    sint32 visible, enabled, half_width, span;
    FUNCTION_MARKER(0x80025444, "GTOS.EXE");
    if (!variant) {
        if (mode != 7) return 7;
        goto text_mode;
    }
    if (variant == 1) {
        if (mode == 7) goto text_hints;
        if (mode != 16 && mode != 18) return mode < 17 ? 7 : 18;
        frame = gtos_local_stack_push(0x20, 0x80025444);
        corners = frame.address + 0x18;
        visible = r_s8(0x8004DC79);
        enabled = r_s8(0x8007633E);
        if (visible && enabled) {
            color = sub_80013CBC(0, 255);
            sub_8001EE3C(ordering, x - 16, row_y + 7, color);
            color = sub_80013CBC(0, 255);
            sub_8001EDF4(ordering, x + 32, row_y + 7, color);
        }
        sprite = mode == 16 ? 0x8004EC30 : 0x8004EBD0;
        sub_8001E4F4(sprite, ordering, x - 8, row_y, intensity >> 1);
        pulse = sub_80013F2C(0, intensity >> 2);
        if (side) {
            marker_x = x + (mode == 16 ? 44 : 27);
            sub_8001E4F4(0x8004ED20, ordering, marker_x, base_y + 182, pulse);
            w_u16(corners, x + 32);
            w_u16(corners + 2, row_y + 7);
            start_x = x + 56;
            w_u16(corners + 4, start_x);
            w_u16(corners + 6, row_y + 7);
            color = sub_80013CBC(6, line_intensity);
            sub_8002E7FC(ordering, corners, color);
            end_x = x + (mode == 16 ? 48 : 31);
        } else {
            marker_x = mode == 16 ? x - 16 : x - 33;
            sub_8001E4F4(0x8004ED20, ordering, marker_x, base_y + 182, pulse);
            w_u16(corners, x - 16);
            w_u16(corners + 2, row_y + 7);
            start_x = x - 40;
            w_u16(corners + 4, start_x);
            w_u16(corners + 6, row_y + 7);
            color = sub_80013CBC(6, line_intensity);
            sub_8002E7FC(ordering, corners, color);
            end_x = mode == 16 ? x - 12 : x - 29;
        }
        w_u16(corners, start_x);
        w_u16(corners + 2, row_y + 7);
        w_u16(corners + 4, end_x);
        w_u16(corners + 6, base_y + 186);
        color = sub_80013CBC(6, line_intensity);
        result = sub_8002E7FC(ordering, corners, color);
        gtos_local_stack_pop(frame);
        return result;
    }
    if (variant != 2) return 7;
    if (mode == 7) goto text_hints;
    if (mode != 16) return 16;
    visible = r_s8(0x8004DC79);
    enabled = r_s8(0x8007633E);
    if (visible && enabled) {
        color = sub_80013CBC(0, 255);
        sub_8001EE3C(ordering, x - 16, row_y + 7, color);
        color = sub_80013CBC(0, 255);
        sub_8001EDF4(ordering, x + 32, row_y + 7, color);
    }
    return sub_8001E4F4(0x8004ECA0, ordering, x - 8, row_y, intensity >> 1);

text_hints:
    visible = r_s8(0x8004DC79);
    enabled = r_s8(0x8007633E);
    if (visible && enabled) {
        width = sub_8001F1B4(2, 0x80078E8A, 0);
        color = sub_80013CBC(0, 255);
        span = ((sint32)width >> 1) + 12;
        sub_8001EE3C(ordering, x - (uint32)span, row_y + 7, color);
        color = sub_80013CBC(0, 255);
        sub_8001EDF4(ordering, x + (uint32)span + 16, row_y + 7, color);
    }
text_mode:
    sub_8002B460(2);
    sub_8002B544(gtmain_menu_gray(intensity >> 1));
    width = sub_8001F1B4(2, 0x80078E8A, 0);
    half_width = (sint32)width >> 1;
    sub_8002B6E0(ordering, x - (uint32)half_width + 12, row_y, 0x80078E8A);
    return sub_8001E4F4(0x8004EC90, ordering, x - (uint32)half_width - 4,
        row_y, intensity >> 1);
}
