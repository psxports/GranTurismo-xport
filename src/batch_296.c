#include "batch.h"

static void gtos_replay_row_corners(uint32 output, uint32 x0, uint32 y0,
    uint32 x1, uint32 y1)
{
    w_u16(output, x0);
    w_u16(output + 2u, y0);
    w_u16(output + 4u, x1);
    w_u16(output + 6u, y1);
}

uint32 sub_800212FC(uint32 ordering, sint32 x, sint32 y, sint32 intensity,
    sint32 entry, uint32 selected, sint32 mode, uint32 footer,
    uint32 animation, uint32 records)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 center_x = (uint32)x;
    uint32 y_bits = (uint32)y;
    sint32 background;
    sint32 mute;
    uint32 slot;
    uint32 kind;
    uint32 title;
    uint32 category;
    uint32 course;
    uint32 draw_x;
    uint32 draw_y;
    uint32 blocks = 0;
    uint32 detailed = 0;
    uint32 color;
    uint32 corners;
    uint32 car;
    uint32 formatted;
    uint32 scratch;
    uint32 time;
    uint32 count_text;
    uint32 argument;
    uint32 result;
    FUNCTION_MARKER(0x800212FC, "GTOS.EXE");
    frame = gtos_local_stack_push(0x350u, 0x800212FCu);
    corners = frame.address + 0x18u;
    car = frame.address + 0x20u;
    formatted = frame.address + 0x120u;
    scratch = frame.address + 0x220u;
    time = frame.address + 0x320u;
    count_text = frame.address + 0x330u;
    if (animation && (selected & 1u)) {
        uint32 remaining = 16u - animation;
        sint32 product = (sint32)((uint32)intensity * remaining);
        center_x += remaining << 4u;
        intensity = (sint32)((uint32)intensity - (uint32)(product / 16));
    }
    slot = r_u32(0x8007631Cu) + ((uint32)entry << 3u);
    mute = r_s8(0x80076328u);
    kind = r_u8(slot + 1u);
    background = intensity;
    if (mute ? kind - 2u < 2u : kind == 3u || kind == 1u) {
        intensity = background >> 1;
        background >>= 2;
    }
    switch (kind) {
    case 2:
    case 3:
        title = 0x8007803Du;
        break;
    case 4:
        title = 0x80078051u;
        break;
    case 5:
        title = 0x8007805Du;
        break;
    default:
        detailed = 1u;
        break;
    }
    if (!detailed) {
        sint32 width = sub_8002B5D0(2, title);
        draw_x = center_x - (uint32)(width >> 1);
        draw_y = y_bits + 9u;
        category = title;
        course = title;
    } else {
        uint32 record = records + 52u * (uint32)entry;
        uint32 name = sub_8002BC10(r_u16(record + 44u));
        uint32 course_index;
        uint32 exec_mode;
        uint32 run_mode;
        uint32 subtype;
        uint32 milliseconds;
        title = record + 8u;
        gtmain_string_copy(car, name);
        course_index = r_u8(record + 49u);
        exec_mode = r_u8(record + 46u);
        run_mode = r_u8(record + 48u);
        subtype = r_u8(record + 47u);
        if (run_mode == 4u) {
            uint32 group = subtype >> 4u;
            uint32 format = group == 0u ? 0x800780C6u :
                group == 1u ? 0x800780D4u : 0x800780E2u;
            argument = (subtype & 15u) + 1u;
            sub_80040DF0(formatted, format, &argument, 1u);
            category = 0x800780BDu;
            course = formatted;
        } else if (run_mode == 5u) {
            category = subtype == 0u ? 0x80078079u :
                subtype == 1u ? 0x8007807Fu : 0x80078086u;
            course = 0x800780AAu;
        } else {
            if (run_mode == 3u) {
                category = r_u32(0x8004E8FCu + subtype * 4u);
            } else if (run_mode == 1u && exec_mode == 1u) {
                category = 0x80078065u;
            } else {
                category = r_u32(0x80052364u + run_mode * 4u);
            }
            course = sub_8002E7D0(course_index);
        }
        draw_x = center_x - 136u;
        draw_y = y_bits;
        record = records + 52u * (uint32)entry;
        milliseconds = r_u32(record + 52u);
        blocks = r_u16(record + 42u);
        sub_8002C9B4(time, milliseconds);
        w_u8(time + 5u, 0u);
    }
    if (r_u8(0x80076329u) == 0u && (selected & 1u)) {
        sint32 pulse = sub_80013F2C(0, intensity);
        uint32 red;
        gtos_replay_row_corners(corners, center_x - 144u, y_bits - 1u,
            center_x + 143u, y_bits + 38u);
        red = ((uint32)((sint32)((uint32)pulse * 63u) >> 7) + 127u) & 255u;
        if (r_s8(0x80076326u)) {
            color = 0x022F2F00u | red;
        } else {
            uint32 high = ((uint32)((sint32)((uint32)pulse * 127u) >> 7) + 127u) & 255u;
            color = red | (high << 8u) | (high << 16u) | 0x02000000u;
        }
        sub_8002CB00(ordering, corners, color);
    }
    sub_8002B530(0u);
    color = gtmain_menu_gray(intensity);
    sub_8002B544(color);
    sub_8002B460(2);
    sub_8002B6E0(ordering, draw_x, draw_y, title);
    if (detailed) {
        uint32 text;
        color = sub_80013CBC(7u, intensity);
        sub_8002B544(color);
        sub_8002B460(1);
        gtmain_string_copy(scratch, category);
        sub_80021250(scratch, 112);
        sub_8001F16C(ordering, draw_x + 16u, draw_y + 18u, scratch, 0u);
        text = sub_80013BC0(course);
        gtmain_string_copy(scratch, text);
        sub_80021250(scratch, 120);
        sub_8001F16C(ordering, draw_x + 144u, draw_y + 18u, scratch, 0u);
        sub_80021250(car, 140);
        sub_8001F16C(ordering, draw_x + 16u, draw_y + 28u, car, 0u);
        color = sub_80013CBC(6u, intensity);
        sub_8002B544(color);
        sub_8001E32C(ordering, (sint32)(draw_x + 170u), (sint32)(draw_y + 28u), time);
        if (footer) {
            sint32 width;
            argument = blocks;
            sub_80040DF0(count_text, 0x8004C4D0u, &argument, 1u);
            width = sub_8001F1B4(1, count_text, 0u);
            sub_8001F16C(ordering, draw_x - ((uint32)width - 234u), draw_y + 28u, count_text, 0u);
            sub_8001F16C(ordering, draw_x + 236u, draw_y + 28u, 0x800782A8u, 0u);
        }
    }
    gtos_replay_row_corners(corners, center_x - 144u, y_bits,
        center_x + 143u, y_bits + 37u);
    if (mode >= 3 && mode < 5) {
        uint32 high = ((uint32)((sint32)((uint32)background * 79u) >> 7) & 255u) << 16u;
        color = ((uint32)background * 126u & 0xFF00u) | high;
    } else {
        uint32 low = (uint32)((sint32)((uint32)background * 63u) >> 7) & 255u;
        color = low | ((uint32)background * 62u & 0xFF00u);
    }
    sub_8002A050(ordering, corners, color | 0x02000000u);
    result = sub_8002A00C(ordering, 0x220u);
    gtos_local_stack_pop(frame);
    return result;
}
