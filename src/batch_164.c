#include "batch.h"

uint32 sub_8001BB84(uint32 selector, uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 index = 0, result, level, scale, position;
    sint32 item, first_width, second_width, draw_x, draw_y;
    FUNCTION_MARKER(0x8001BB84, "GTOS.EXE");
    frame = gtos_local_stack_push(152, 0x8001BB84);
    sub_80022BC0(ordering, selector, x, y, framebuffer, intensity, 1, frame.address);
    result = r_u8(0x8007ABDD);
    if (!result) {
        item = r_s8(frame.address + 2);
        while (item >= 0) {
            if (item == 1) {
                scale = r_u8(r_u32(selector + 4) + 9);
                first_width = (r_u16(0x8004DD78) * scale) >> 7;
                second_width = (r_u16(0x8004DE28) * scale) >> 7;
                level = r_u8(frame.address + 26 + index);
                if (r_s8(selector + 1) == 1) level = sub_80013F2C(0, level);
                position = frame.address + index * 2;
                draw_x = r_s16(position + 50);
                draw_y = r_s16(position + 98);
                scale = r_u8(r_u32(selector + 4) + 9);
                sub_8001E56C(0x8004DD70, ordering + 4,
                    draw_x - ((first_width + second_width) >> 1), draw_y, level, scale);
                draw_x = r_s16(position + 50);
                draw_y = r_s16(position + 98);
                scale = r_u8(r_u32(selector + 4) + 9);
                sub_8001E56C(0x8004DE20, ordering + 4,
                    draw_x - ((second_width - first_width) >> 1), draw_y, level, scale);
            }
            ++index;
            item = r_s8(frame.address + 2 + index);
            result = 1;
        }
    }
    gtos_local_stack_pop(frame);
    return result;
}

sint32 sub_8001BD20(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 output, corners, width, color;
    sint32 phase, coordinate, selected, rotation;
    sint16 next_rotation;
    FUNCTION_MARKER(0x8001BD20, "GTOS.EXE");
    frame = gtos_local_stack_push(24, 0x8001BD20);
    output = frame.address;
    corners = frame.address + 16;
    width = sub_8002B5D0(2, 0x80078C36);
    color = gtmain_menu_gray(intensity >> 2);
    sub_8002B544(color);
    sub_8002B460(2);
    sub_8002B530(0);
    sub_8002B6E0(ordering, x + 16, y + 16, 0x80078C26);
    sub_8002B6E0(ordering, x - (width - 303), y + 208, 0x80078C36);
    phase = r_s8(0x800792B0);
    if (phase == 0) {
        sub_8001BB84(0x8004E2B0, ordering, x + 198, y + 34, framebuffer, intensity);
    } else {
        if (phase == 2) {
            sub_80024170(output, ordering, 0x8004E454, x + 96, y + 52, intensity, 0);
            sub_8001F314(ordering, 0x8004E464, x + 204, y + 86, intensity, 1, 1, 0);
        } else {
            if (phase == 24)
                sub_8001F314(ordering, 0x8004E474, x + 204, y + 86, intensity, 0, 1, 0);
            sub_80024170(output, ordering, 0x8004E454, x + 96, y + 52, intensity, phase == 1);
        }
        sub_800194B8(ordering, output, 0x800792A0, 0, 0, 0, 0,
            150, y + 86, 1, 54, y + 93, -76, y + 76);
        coordinate = r_s16(output + 2) + 134;
        selected = r_s8(0x80079270);
        rotation = r_s16(0x80079274);
        gtos_arcade_car_model(ordering, coordinate, y + 48, 0, selected, rotation, 470, 6);
        next_rotation = r_u16(0x80079274) + 10;
        w_u16(0x80079274, next_rotation);
        if (next_rotation >= 4096) w_u16(0x80079274, 0);
    }
    phase = r_s8(0x800792B1);
    if (phase == 0) {
        sub_8001BB84(0x8004E2C0, ordering, x + 122, y + 152, framebuffer, intensity);
    } else {
        if (phase == 2)
            sub_8001F314(ordering, 0x8004E4C4, x + 116, y + 143, intensity, 1, 0, 1);
        else if (phase == 24)
            sub_8001F314(ordering, 0x8004E4D4, x + 116, y + 143, intensity, 0, 0, 1);
        sub_80024170(output, ordering, 0x8004E4B4, x + 224, y + 188, intensity, phase == 1);
        sub_800194B8(ordering, output, 0x80079280, 1, 0, 0, 0,
            -102, y + 143, 1, -198, y + 150, -39, y + 144);
        coordinate = r_s16(output + 2) - 134;
        selected = r_s8(0x80079271);
        rotation = r_s16(0x80079276);
        gtos_arcade_car_model(ordering, coordinate, y + 186, 1, selected, rotation, 470, 6);
        next_rotation = r_u16(0x80079276) + 10;
        w_u16(0x80079276, next_rotation);
        if (next_rotation >= 4096) w_u16(0x80079276, 0);
    }
    w_u16(corners, x);
    w_u16(corners + 2, y);
    w_u16(corners + 4, x + 319);
    w_u16(corners + 6, y + 239);
    sub_8002A050(ordering + 4096, corners, 0x02000000);
    sub_8002A00C(ordering + 4096, 512);
    gtos_local_stack_pop(frame);
    return 0;
}
