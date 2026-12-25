#include "batch.h"
#include "game_local_stack.h"

uint32 sub_8002341C(uint32 ordering, uint32 x, uint32 y, sint32 intensity, sint32 competitor)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, flags, row, sprite, color, result;
    sint32 bit;
    FUNCTION_MARKER(0x8002341C, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x8002341C);
    corners = frame.address + 0x18;
    w_u16(corners, x);
    w_u16(corners + 2, y);
    w_u16(corners + 4, x + 63);
    w_u16(corners + 6, y + 47);
    if (!sub_80023C00(competitor)) {
        sub_8001E4F4(0x8004EA30, ordering, x + 20, y + 8, intensity >> 1);
        color = ((uint32)(intensity >> 2) & 255) << 16;
    } else {
        flags = 0x800816D8 + (uint32)competitor * 4;
        for (row = 0; row < 3; ++row) {
            sprite = 0x8004EA10;
            for (bit = 2; bit >= 0; --bit) {
                if ((r_u8(flags + row) >> bit) & 1)
                    sub_8001E4F4(sprite, ordering, x + 8 + 16 * row, y + 4, intensity >> 1);
                sprite -= 16;
            }
        }
        sub_8001E4F4(0x8004EA20, ordering, x + 8, y + 6, intensity >> 1);
        sub_8001E4F4(0x8004EA40 + ((uint32)competitor << 4), ordering,
            x + 4, y + 20, intensity >> 1);
        color = ((uint32)intensity & 255) << 16;
    }
    result = sub_8002CB00(ordering, corners, color);
    gtos_local_stack_pop(frame);
    return result;
}

sint32 sub_800235E8(void)
{
    uint32 state, buttons;
    uint8 changed;
    sint32 result = 0, selected;
    FUNCTION_MARKER(0x800235E8, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_80019AB4();
    if (!r_s8(state)) return 0;
    buttons = r_u16(state + 6);
    buttons |= r_u16(state + 10);
    if (r_s8(0x80076331) > 0) {
        if (buttons & 0x40) {
            sub_8001409C(0);
            changed = r_u8(0x80076330) + 1;
            w_u8(0x80076330, changed);
            if ((sint8)changed >= r_s8(0x80076331)) w_u8(0x80076330, 0);
        }
        if (buttons & 0x10) {
            sub_8001409C(0);
            changed = r_u8(0x80076330) - 1;
            w_u8(0x80076330, changed);
            if ((sint8)changed < 0) w_u8(0x80076330, r_u8(0x80076331) - 1);
        }
        buttons = r_u16(state + 6);
        if (buttons & 0x6000) {
            selected = r_s8(0x80076330);
            if (selected == 1) {
                sub_8001409C(4);
                sub_80013C00(0x8004E374);
                sub_8001994C(6);
                return 3;
            }
            if (!selected) {
                sub_8001409C(4);
                w_u8(0x800787D0, 2);
                sub_80013C00(0x8004DD44);
                result = 3;
            }
        }
    }
    if (buttons & 0x9000) {
        sub_8001409C(2);
        result = 1;
    }
    return result;
}

sint32 sub_80023784(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, index, sprite, text, color, width;
    sint32 completed, level, text_x;
    FUNCTION_MARKER(0x80023784, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x80023784);
    corners = frame.address + 0x18;
    sprite = 0x8004E990 + ((uint32)r_u8(0x8007ABDD) << 4);
    sub_8001E4F4(sprite, ordering, x + 96, y + 49, intensity >> 1);
    for (index = 0; index < 8; ++index)
        sub_8002341C(ordering, x + 72 * (index & 3) + 20,
            y + (index < 4 ? 62 : 112), intensity, index);
    sub_8002B460(2);
    sub_8002B530(0);
    completed = sub_80023C54();
    level = intensity;
    if (!completed) {
        sub_8002B544(gtmain_menu_gray(intensity >> 2));
        width = sub_8001F1B4(2, 0x80079137, 0);
        text_x = x - (uint32)((sint32)width >> 1) + 160;
        sub_8001F16C(ordering + 4, text_x, y + 162, 0x80079137, 0);
        level = intensity >> 1;
    } else if (completed > 0) {
        sprite = 0x8004EAC0;
        for (index = 0; (sint32)index < completed; ++index) {
            sub_8001E4F4(sprite, ordering + 4, x + 72 * (index & 3) + 24,
                y + 159, intensity >> 1);
            sprite += 16;
        }
    }
    w_u16(corners, x + 20);
    w_u16(corners + 2, y + 162);
    w_u16(corners + 4, x + 299);
    w_u16(corners + 6, y + 179);
    sub_8002CB00(ordering, corners, ((uint32)level & 255) << 16);
    level = intensity;
    if (sub_80023C9C() == 1) {
        color = !r_s8(0x80076330) ? sub_80013E60(intensity >> 1) :
            gtmain_menu_gray(intensity >> 1);
        text = 0x80079139;
    } else {
        color = gtmain_menu_gray(intensity >> 2);
        text = 0x80079137;
        level = intensity >> 1;
    }
    sub_8002B544(color);
    width = sub_8001F1B4(2, text, 0);
    text_x = x - (uint32)((sint32)width >> 1) + 160;
    sub_8001F16C(ordering + 4, text_x, y + 182, text, 0);
    w_u16(corners, x + 20);
    w_u16(corners + 2, y + 182);
    w_u16(corners + 4, x + 299);
    w_u16(corners + 6, y + 199);
    color = sub_80013CBC(14, level >> 1);
    sub_8002CB00(ordering, corners, color);
    level = intensity;
    if (sub_80023CF0() == 1) {
        color = r_s8(0x80076330) == 1 ? sub_80013E60(intensity >> 1) :
            gtmain_menu_gray(intensity >> 1);
        text = 0x80079152;
    } else {
        color = gtmain_menu_gray(intensity >> 2);
        text = 0x80079137;
        level = intensity >> 1;
    }
    sub_8002B544(color);
    width = sub_8001F1B4(2, text, 0);
    text_x = x - (uint32)((sint32)width >> 1) + 160;
    sub_8001F16C(ordering + 4, text_x, y + 202, text, 0);
    w_u16(corners, x + 20);
    w_u16(corners + 2, y + 202);
    w_u16(corners + 4, x + 299);
    w_u16(corners + 6, y + 219);
    color = sub_80013CBC(4, level >> 1);
    sub_8002CB00(ordering, corners, color);
    gtos_local_stack_pop(frame);
    return 0;
}
