#include "batch.h"

static void replay_row_corners(uint32 output, uint32 left, uint32 top,
    uint32 right, uint32 bottom)
{
    w_u16(output, left);
    w_u16(output + 2u, top);
    w_u16(output + 4u, right);
    w_u16(output + 6u, bottom);
}

uint32 sub_80048BA4(uint32 ordering, sint32 x, sint32 y, sint32 intensity,
    sint32 entry, uint32 selected, sint32 mode, uint32 footer,
    uint32 incoming_animation, uint32 records)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 center = (uint32)x, top = (uint32)y, origin_x, origin_y;
    uint32 details = 0, blocks = 0, kind, record, title, first, second;
    uint32 course, execution, run_mode, subtype, argument, color, value, width;
    uint32 corners, vehicle_name, formatted_name, scratch, time_text, count_text, result;
    sint32 background;
    FUNCTION_MARKER(0x80048BA4, "GTMAIN.EXE");
    frame = gt_local_stack_push(0x3A0u, 0x80048BA4u);
    corners = frame.address + 0x18u;
    vehicle_name = frame.address + 0x20u;
    formatted_name = frame.address + 0x120u;
    scratch = frame.address + 0x220u;
    time_text = frame.address + 0x320u;
    count_text = frame.address + 0x330u;
    if (incoming_animation != 0 && (selected & 1u) != 0) {
        uint32 remaining = 16u - incoming_animation;
        sint32 adjustment = (sint32)((uint32)intensity * remaining) / 16;
        center += remaining << 4;
        intensity = (sint32)((uint32)intensity - (uint32)adjustment);
    }
    kind = r_u8(r_u32(0x800B53ACu) + ((uint32)entry << 3) + 1u);
    background = intensity;
    if (r_s8(0x800B53B8u) != 0 ? kind == 2 || kind == 3 : kind == 1 || kind == 3) {
        intensity = background >> 1;
        background >>= 2;
    }
    if (kind >= 2 && kind <= 5) {
        if (kind == 5) {
            title = 0x800BD48Du;
        } else if (kind == 4) {
            title = 0x800BD481u;
        } else {
            title = 0x800BD46Du;
        }
        width = (uint32)gtmain_text_width(2, title);
        origin_x = center - (uint32)((sint32)width >> 1);
        first = title;
        second = title;
        origin_y = top + 9u;
    } else {
        record = records + (uint32)entry * 52u;
        title = record + 8u;
        value = gtmain_resource_name(r_u16(record + 0x2Cu));
        (void)gtmain_string_copy(vehicle_name, value);
        course = r_u8(record + 0x31u);
        execution = r_u8(record + 0x2Eu);
        run_mode = r_u8(record + 0x30u);
        subtype = r_u8(record + 0x2Fu);
        if (run_mode == 4) {
            uint32 format;
            if ((subtype >> 4) == 0) {
                format = 0x800BD4F6u;
            } else if ((subtype >> 4) == 1) {
                format = 0x800BD504u;
            } else {
                format = 0x800BD512u;
            }
            argument = (subtype & 15u) + 1u;
            (void)gtmain_string_format(formatted_name, format, &argument, 1);
            first = 0x800BD4EDu;
            second = formatted_name;
        } else if (run_mode == 5) {
            if (subtype == 0) {
                first = 0x800BD4A9u;
            } else if (subtype == 1) {
                first = 0x800BD4AFu;
            } else {
                first = 0x800BD4B6u;
            }
            second = 0x800BD4DAu;
        } else {
            if (run_mode == 3) {
                first = r_u32(0x800921D8u + (subtype << 2));
            } else if (run_mode == 1 && execution == 1) {
                first = 0x800BD495u;
            } else {
                first = r_u32(0x80099964u + (run_mode << 2));
            }
            second = gtmain_course_resource_name(course);
        }
        origin_x = center - 136u;
        origin_y = top;
        value = r_u32(record + 0x34u);
        blocks = r_u16(record + 0x2Au);
        details = 1;
        (void)gtmain_time_string(time_text, value);
        w_u8(time_text + 5u, 0);
    }
    if (r_u8(0x800B53B9u) == 0 && (selected & 1u) != 0) {
        value = (uint32)gtmain_menu_pulse_component(0, intensity);
        replay_row_corners(corners, center - 144u, top - 1u, center + 143u, top + 38u);
        if (r_s8(0x800B53B6u) != 0) {
            color = 0x022F2F00u | ((uint32)((sint32)(value * 63u) >> 7) + 127u) & 255u;
        } else {
            uint32 red = ((uint32)((sint32)(value * 63u) >> 7) + 127u) & 255u;
            uint32 green = ((uint32)((sint32)(value * 127u) >> 7) + 127u) & 255u;
            color = 0x02000000u | red | (green << 8) | (green << 16);
        }
        (void)gtmain_packet_outline(ordering, corners, color);
    }
    gtmain_text_flags(0);
    (void)gtmain_text_color(gtmain_menu_gray((uint8)intensity));
    (void)gtmain_text_font(2);
    (void)gtmain_font_text_draw(ordering, (sint32)origin_x, (sint32)origin_y, title);
    if (details != 0) {
        (void)gtmain_text_color(gtmain_menu_palette_color(7, intensity));
        (void)gtmain_text_font(1);
        (void)gtmain_string_copy(scratch, first);
        (void)gtmain_menu_text_fit(scratch, 112);
        (void)gtmain_menu_text_draw(ordering, (sint32)(origin_x + 16u),
            (sint32)(origin_y + 18u), scratch, 0);
        value = gtmain_menu_name(second);
        (void)gtmain_string_copy(scratch, value);
        (void)gtmain_menu_text_fit(scratch, 120);
        (void)gtmain_menu_text_draw(ordering, (sint32)(origin_x + 144u),
            (sint32)(origin_y + 18u), scratch, 0);
        (void)gtmain_menu_text_fit(vehicle_name, 140);
        (void)gtmain_menu_text_draw(ordering, (sint32)(origin_x + 16u),
            (sint32)(origin_y + 28u), vehicle_name, 0);
        (void)gtmain_text_color(gtmain_menu_palette_color(6, intensity));
        (void)gtmain_menu_text_digits(ordering, (sint32)(origin_x + 170u),
            (sint32)(origin_y + 28u), time_text);
        if (footer != 0) {
            argument = blocks;
            (void)gtmain_string_format(count_text, 0x8008DC3Cu, &argument, 1);
            width = gtmain_menu_text_width(1, count_text, 0);
            (void)gtmain_menu_text_draw(ordering, (sint32)(origin_x - (width - 234u)),
                (sint32)(origin_y + 28u), count_text, 0);
            (void)gtmain_menu_text_draw(ordering, (sint32)(origin_x + 236u),
                (sint32)(origin_y + 28u), 0x800BD6D8u, 0);
        }
    }
    replay_row_corners(corners, center - 144u, top, center + 143u, top + 37u);
    if (mode >= 3 && mode < 5) {
        color = (((uint32)background * 126u) & 0xFF00u)
            | ((((uint32)((sint32)((uint32)background * 79u) >> 7)) & 255u) << 16);
    } else {
        color = (((uint32)((sint32)((uint32)background * 63u) >> 7)) & 255u)
            | (((uint32)background * 62u) & 0xFF00u);
    }
    (void)gtmain_packet_rectangle(ordering, corners, color | 0x02000000u);
    result = gtmain_packet_page(ordering, 544);
    gt_local_stack_pop(frame);
    return result;
}

uint32 sub_80048B94(uint32 ordering, sint32 x, sint32 y, sint32 intensity,
    sint32 entry, uint32 selected, uint32 mode, uint32 footer)
{
    uint32 animation, records;
    FUNCTION_MARKER(0x80048B94, "GTMAIN.EXE");
    animation = r_u8(0x800B53B9u);
    records = r_u32(0x800BEA34u);
    return sub_80048BA4(ordering, x, y, intensity, entry, selected, (sint32)mode,
        footer, animation, records);
}
