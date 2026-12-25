#include "batch.h"

uint32 sub_80027A3C(uint32 ordering, sint32 x, sint32 y, sint32 intensity,
    sint32 selection, uint32 settings, uint32 player, uint32 enabled)
{
    uint32 mapping = settings + 10, device, variant, axis, text, width;
    sint32 mode, active, first = -1, second = -1, third = -1;
    sint32 left_limit = -1, right_limit = -1, inner = 0, outer = 1;
    sint32 brightness, center, difference, distance, numerator, denominator, quotient;
    uint32 result = 7, angle;
    FUNCTION_MARKER(0x80027A3C, "GTOS.EXE");
    w_u8(0x8007633E, enabled);
    device = r_u32(0x80076334 + (player << 2));
    mode = r_s8(0x8004EB1C);
    variant = r_u8(0x8007633C + player);
    if (mode == 0 || mode == 1) {
        first = r_u8(device + 4);
        if (mode == 1)
            left_limit = r_u8(0x8007633F);
        sub_80026E30(first, 0, 255, ordering, (uint32)x - 128,
            (uint32)y + 35, intensity, left_limit);
        sub_8002B544(gtmain_menu_gray(intensity >> 1));
        sub_8002B460(2);
        sub_8002B530(2);
        text = mode == 0 ? 0x80078FAD : 0x80078FD1;
        width = sub_8001F1B4(2, text, 0);
        return sub_8001F16C(ordering, (uint32)x - (uint32)((sint32)width >> 1),
            (uint32)y + 140, text, 0);
    }
    if (mode == 2) {
        left_limit = r_u8(0x8007633F);
        right_limit = r_u8(0x80076340);
    }
    active = r_s8(0x8007633E) ? selection : -1;
    if (variant == 2) {
        axis = r_u8(mapping + 2);
        if (axis >= 16) {
            outer = r_u8(mapping + 11);
            first = r_u8(device + 4);
            inner = r_u8(mapping + 10);
        }
        axis = r_u8(mapping + 3);
        if (axis >= 16)
            second = r_u8(device + axis - 12);
        axis = r_u8(mapping + 4);
        if (axis >= 16)
            third = r_u8(device + axis - 12);
    }
    center = r_u8(mapping + 9);
    axis = r_u8(mapping + 10);
    variant = r_u8(mapping + 11);
    sub_800270AC(first, 0, 255, center, axis, variant, ordering,
        (uint32)x - 128, (uint32)y + 35, intensity, active, left_limit, right_limit);
    center = r_u8(mapping + 12);
    axis = r_u8(mapping + 13);
    sub_80027704(second, 0, 255, center, axis, ordering,
        (uint32)x - 128, (uint32)y + 78, intensity, (uint32)active - 3, 0x80078AB9);
    center = r_u8(mapping + 14);
    axis = r_u8(mapping + 15);
    sub_80027704(third, 0, 255, center, axis, ordering,
        (uint32)x - 128, (uint32)y + 108, intensity, (uint32)active - 5, 0x80077D19);
    if (r_s8(0x8007633E)) {
        sub_8002B460(1);
        sub_8002B530(0);
        brightness = intensity >> 1;
        if (selection == 7)
            brightness = sub_80013F2C(0, brightness);
        sub_8002B544(sub_80013CBC(6, brightness));
        width = sub_8001F1B4(1, 0x80077705, 0);
        sub_8001F16C(ordering, (uint32)x - (uint32)((sint32)width >> 1) + 64,
            (uint32)y + 24, 0x80077705, 0);
    }
    if (active >= 0) {
        sub_8002B460(1);
        sub_8002B544(gtmain_menu_gray(intensity >> 1));
        text = r_u32(0x8004ED74 + ((uint32)active << 2));
        width = sub_8001F1B4(1, text, 0);
        sub_8001F16C(ordering, (uint32)x - (uint32)((sint32)width >> 1),
            (uint32)y + 146, text, 0);
    }
    if (!r_s8(0x8007633E))
        return 7;
    if (active != 7) {
        sub_8002B544(sub_80013CBC(7, intensity >> 1));
        sub_8002B460(1);
        sub_8002B530(0);
        width = sub_8001F1B4(1, 0x80078F6D, 0);
        result = sub_8001F16C(ordering, (uint32)x - (uint32)((sint32)width >> 1),
            (uint32)y + 8, 0x80078F6D, 0);
    }
    if (first < 0)
        return result;
    center = r_u8(mapping + 9);
    difference = (uint32)first - (uint32)center;
    angle = 0x800;
    if (outer != inner) {
        distance = difference < 0 ? 0 - (uint32)difference : difference;
        distance = sub_80026290(distance, inner, outer);
        numerator = ((uint32)distance - (uint32)inner) << 10;
        denominator = (uint32)outer - (uint32)inner;
        if (!denominator)
            gt_draft_exception(7);
        if (denominator == -1 && numerator == (sint32)0x80000000)
            gt_draft_exception(6);
        quotient = numerator / denominator;
        angle = difference < 0 ? (uint32)quotient + 0x800 : 0x800 - (uint32)quotient;
    }
    return sub_80029500(ordering, x, (uint32)y + 32, 0xE00,
        0, 0, 0, 0x800 - angle, 0, 0, 0, 0x8000, 0x8000,
        0x8013AF7C, 0x15, 0x4018, 0x1D, 0x7C38, 0x1C2, 0x40, 0x40);
}
