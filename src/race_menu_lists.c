#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"
#include "ending.h"
#include "game_runtime.h"

void menu_stack_replace(RACE_PAGE *descriptor)
{
    FUNCTION_MARKER(0x80035364, "GTMAIN.EXE");
    race_navigation.pages[race_navigation.depth].race = descriptor;
}

TEXT_SURFACE race_caption, arcade_caption;

/* GTMAIN.EXE 80070F9C */
/* GTOS.EXE 8002BD5C */
static uint32 caption_initialize(TEXT_SURFACE *surface)
{
    surface->root = NULL;
    surface->count = 0;
    surface->offset = 0;
    surface->colors = 15;
    surface->color = 0x808080;
    surface->page = 0;
    return surface->colors;
}

uint32 caption_prepare(TEXT_SURFACE *surface)
{
    static const PSX_RECT bounds = {384, 128, 64, 128};
    caption_initialize(surface);
    surface->page = 0x02200114;
    text_surface_bind(surface, &bounds);
    surface->color = 0x02C0C0C0;
    return surface->color;
}

uint32 menu_font_prepare(void)
{
    FUNCTION_MARKER(0x80035DC0, "GTMAIN.EXE");
    return caption_prepare(&race_caption);
}

uint32 menu_caption_plain_draw(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80035E40, "GTMAIN.EXE");
    if (race_navigation.caption != 1)
        return 1;
    return race_menu_text_draw(ordering, x, (uint32)y + 2, text, 0);
}

uint32 menu_caption_mixed_draw(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    uint32 character, position = x, vertical = (uint32)y << 16;
    char glyph[2] = {0};
    FUNCTION_MARKER(0x80035E74, "GTMAIN.EXE");
    if (race_navigation.caption != 1)
        return 1;
    character = (uint8)*text;
    if (!character)
    {
        return 1;
    }
    do
    {
        if (((character ^ 0xA0) - 0x20 & 255) < 64)
        {
            uint32 xy = position & 0xFFFF | vertical;
            uint32 low;
            position += 12;
            low = (uint8)text[1];
            text += 2;
            caption_glyph_draw(&race_caption, &race_frame.cursor, character << 8 | low, ordering, xy, 0x000C000C);
        }
        else
        {
            glyph[0] = (char)character;
            race_menu_text_draw(ordering, position, (uint32)y + 2, glyph, 0);
            position += 8;
            ++text;
        }
        character = (uint8)*text;
    } while (character);
    return 0xA0;
}

uint32 event_all_medals_four(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x80035228, "GTMAIN.EXE");
    for (row = 0; row < 8; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            if (race_status.profile.options.medals[row][column] < 4)
                return 0;
        }
    }
    return 1;
}

uint32 menu_caption_width_measure(const char *text)
{
    FUNCTION_MARKER(0x80035F7C, "GTMAIN.EXE");
    return race_menu_text_width_measure(2, text, 0);
}

uint32 menu_caption_enable(void)
{
    FUNCTION_MARKER(0x80035FA4, "GTMAIN.EXE");
    race_navigation.caption = 1;
    return 1;
}

uint32 menu_option_selector_initialize(void)
{
    FUNCTION_MARKER(0x80036ABC, "GTMAIN.EXE");
    menu_selector_reset(&race_selectors.grid);
    return 0;
}

uint32 menu_option_background_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    FUNCTION_MARKER(0x80036AE0, "GTMAIN.EXE");
    return menu_gradient_draw(ordering + 16000, x, y, 320, 240, intensity, 0, 32, 64, 32, 16, 16);
}

uint32 menu_option_column_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, const MENU_LAYOUT_ROWS *list, const ARCADE_TIME *resources, const char *const *names, uint32 highlight)
{
    sint32 width;
    uint32 result;
    uint32 row = 0;
    sint32 half = intensity >> 1, selected;
    FUNCTION_MARKER(0x80036BD8, "GTMAIN.EXE");
    text_flags_set(2);
    race_text_color_set(menu_palette_color_get(3, half));
    if (highlight)
    {
        sint32 pulse = menu_pulse_component(0, half);
        race_text_color_set(menu_palette_color_get(6, pulse));
    }
    text_font(2);
    const char *text = menu_name_strip_prefix(course_resource_name_get(course_name_find(names[selection])));
    width = font_string_width_measure(2, text) - (sint32)strlen(text);
    result = font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x - (uint32)(width >> 1), (uint32)y + 48, text, 0, 0);
    selected = list->selected[0];
    while (selected >= 0)
    {
        if (selected >= 8 || row >= 24)
            game_failure("arcade ranking row", selected);
        const ARCADE_TIME *entry = &resources[selected];
        result = menu_option_entry_draw(ordering, selected, 8, (uint32)x - 122, list->y[row], list->brightness[row], entry->name, entry->time, entry->car, 0, 1);
        if (++row >= 24)
            game_failure("ranking sentinel", row);
        selected = list->selected[row];
    }
    return result;
}

uint32 menu_option_columns_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    LIST_TRANSITION record;
    const ARCADE_RANKING *resources;
    MENU_LAYOUT_ROWS list;
    uint32 color;
    const char *const *names;
    sint32 selected;
    sint16 corners[4];
    FUNCTION_MARKER(0x80036D74, "GTMAIN.EXE");
    if ((sint8)race_menu.style == 8)
    {
        resources = race_status.profile.results.hifi;
        names = hifi_courses;
    }
    else
    {
        resources = race_status.profile.results.arcade;
        names = arcade_courses;
    }
    menu_item_transition_draw(&record, ordering, &race_list, (uint32)x + 160, (uint32)y + 56, intensity, 1);
    selected = record.previous;
    if (selected >= 0)
    {
        menu_descriptor_draw(ordering, &race_selectors.records, record.previous_x, (uint32)y + 76, record.previous_intensity, &list);
        menu_option_column_draw(ordering, record.previous_x, y, record.previous_intensity, selected, &list, resources[selected].totals, names, selected == ((sint8)race_menu.course));
    }
    selected = record.selected;
    menu_descriptor_draw(ordering, &race_selectors.records, record.x, (uint32)y + 76, record.intensity, &list);
    menu_option_column_draw(ordering, record.x, y, record.intensity, selected, &list, resources[selected].totals, names, selected == ((sint8)race_menu.course));
    corners[0] = (sint16)x;
    corners[1] = (sint16)((uint32)y + 48);
    corners[2] = (sint16)((uint32)x + 319);
    corners[3] = (sint16)((uint32)y + 64);
    color = menu_palette_color_get(5, intensity >> 1);
    packet_rectangle_draw(ordering, corners, color);
    menu_option_background_draw(ordering, x, y, intensity);
    return 0;
}

uint32 menu_option_entry_draw(uint8 *ordering, sint32 selection, sint32 maximum, sint32 x, sint32 y, uint32 brightness, const char *name, uint32 value, sint32 extra, uint32 flags, uint32 full_height)
{
    uint32 result, width, position, number, digit_x;
    char digit[2] = {0}, formatted[32];
    FUNCTION_MARKER(0x80040BBC, "GTMAIN.EXE");
    text_flags_set(2);
    menu_rank_bar_draw(ordering + 8, selection, maximum, x, y, brightness, full_height);
    if (selection >= 0)
    {
        text_font(2);
        race_text_color_set(menu_gray(brightness));
        number = (uint32)selection + 1;
        digit_x = (uint32)x + 2;
        if ((sint32)number >= 10)
        {
            uint32 tens = (sint32)number / 10;
            digit_x = (uint32)x + 10;
            digit[0] = (char)(tens + 48);
            font_string_draw(ordering, (uint32)x + 2, (uint32)y + 12, digit);
            number -= tens * 10;
        }
        digit[0] = (char)(number + 48);
        font_string_draw(ordering, digit_x, (uint32)y + 12, digit);
        digit[0] = (char)46;
        font_string_draw(ordering, digit_x + 8, (uint32)y + 12, digit);
    }
    text_font(2);
    if (!value)
    {
        race_text_color_set(menu_gray((sint32)brightness >> 1));
        position = x + (uint32)((sint32)(220 - (uint32)font_string_width_measure(2, race_strings.no_entry)) >> 1) + 24;
        return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), position, (uint32)y + 11, race_strings.no_entry, 1, 0);
    }
    race_text_color_set(menu_gray(brightness));
    if (!memchr(name, 0, flags & 3 ? 12 : 4))
        game_failure("ranking name", selection);
    font_string_draw(ordering, (uint32)x + 31, (uint32)y + 12, name);
    if (!(flags & 4))
    {
        time_string_format(formatted, value);
        result = menu_text_wave(ordering, (uint32)x + 170, (uint32)y + 12, formatted);
    }
    else
    {
        if (value > 10000)
            value = 9999;
        snprintf(formatted, sizeof(formatted), race_strings.mph_value, (int)value);
        width = font_string_width_measure(2, formatted) - (sint32)strlen(formatted);
        result = font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x - (width - 240), (uint32)y + 12, formatted, 0, 0);
    }
    if (extra >= 0)
    {
        text_font(1);
        race_text_color_set(menu_palette_color_get(6, brightness));
        const char *text = resource_name_get(extra);
        result = font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 46, (uint32)y + 2, text, 0, 0);
    }
    return result;
}

uint32 menu_option_columns_initialize(void)
{
    uint32 index, count, first, second;
    FUNCTION_MARKER(0x80036FC4, "GTMAIN.EXE");
    if ((sint8)race_menu.style == 8)
    {
        count = 3;
        for (index = 0; index < 3; ++index)
        {
            race_list.items[index].flags = 3;
        }
    }
    else
    {
        count = 8;
        for (index = 0; index < 8; ++index)
        {
            race_list.items[index].flags = 0x43;
            if (event_competitor_complete(index))
                race_list.items[index].flags &= 63;
        }
    }
    menu_parameter_selector_reset(&race_list);
    first = race_menu.course;
    second = race_menu.course;
    race_list.count = count;
    if (first >= count)
        game_failure("option list index", first);
    race_list.selected = first;
    race_list.previous = second;
    race_selectors.records.count = 8;
    menu_selector_reset(&race_selectors.records);
    return 0;
}

uint32 menu_option_list_tick(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x80037128, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    selected = menu_selector_input(&race_selectors.records, &race_menu_pads[0]);
    menu_selector_layout(&race_selectors.records);
    if (selected == -1)
        return 0;
    menu_sound(selected == -2 ? 2 : 4);
    return 1;
}

uint32 menu_option_list_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    MENU_LAYOUT_ROWS list;
    uint32 flags, row;
    sint32 selected;
    FUNCTION_MARKER(0x800371B8, "GTMAIN.EXE");
    flags = (sint8)race_menu.style == 2 ? 5 : 1;
    menu_descriptor_draw(ordering, &race_selectors.records, (uint32)x + 160, (uint32)y + 72, intensity, &list);
    text_font(2);
    row = 0;
    selected = list.selected[0];
    while (selected >= 0)
    {
        if (selected >= 20 || row >= 24)
            game_failure("ranking row", selected);
        const DRIVER_TIME *entry = &race_menu.ranking[selected];
        menu_option_entry_draw(ordering, selected, 20, (uint32)x + 38, list.y[row], list.brightness[row], entry->name, entry->time, entry->car, flags, 1);
        if (++row >= 24)
            game_failure("ranking sentinel", row);
        selected = list.selected[row];
    }
    menu_option_background_draw(ordering, x, y, intensity);
    return 0;
}

uint32 menu_selector_layout(VERTICAL_MENU *selector)
{
    sint32 selected, before, after;
    uint32 result;
    FUNCTION_MARKER(0x8003B88C, "GTMAIN.EXE");
    selected = selector->selected;
    before = selector->visible >> 1;
    after = selector->visible - before;
    if (selected < before)
        selected = before;
    if (selected + after >= selector->count)
        selected = selector->count - after;
    result = selected < selector->count;
    if (!result)
        selected = selector->count - 1;
    if (selected < 0)
        selected = 0;
    selector->selected = (sint8)selected;
    return result;
}

uint32 menu_option_list_initialize(void)
{
    FUNCTION_MARKER(0x8003731C, "GTMAIN.EXE");
    race_menu.ranking = trial_ranking_table(((sint8)race_menu.style));
    race_selectors.records.count = 20;
    menu_selector_reset(&race_selectors.records);
    return 0;
}

uint32 menu_option_detail_tick(void)
{
    uint32 buttons, result = 0;
    FUNCTION_MARKER(0x800373D4, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    menu_parameter_selector_input(&race_list, &race_menu_pads[0]);
    buttons = race_menu_pads[0].pressed;
    if (buttons & 0x6000)
    {
        menu_sound(4);
        result = 1;
    }
    if (buttons & 0x9000)
    {
        menu_sound(2);
        result = 1;
    }
    return result;
}

uint32 menu_option_detail_entry_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, const DRIVER_TIME *entry, const char *caption, sint32 palette)
{
    uint32 color;
    sint32 left, half;
    sint16 corners[4];
    FUNCTION_MARKER(0x80037460, "GTMAIN.EXE");
    text_flags_set(2);
    left = (uint32)x - 122;
    corners[0] = (sint16)left;
    corners[1] = (sint16)((uint32)y - 2);
    corners[2] = (sint16)((uint32)x + 197);
    corners[3] = (sint16)((uint32)y - 2);
    color = menu_palette_color_get(palette, intensity);
    packet_outline_draw(ordering, corners, color | 0x02000000);
    half = intensity >> 1;
    race_text_color_set(menu_gray(half));
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), left, (uint32)y - 18, caption, 0, 0);
    return menu_option_entry_draw(ordering, -1, 1, (uint32)x - 130, y, half, entry->name, entry->time, entry->car, 1, 1);
}

uint32 menu_option_detail_column_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selected, const DRIVER_TIME (*resources)[2], uint32 highlight)
{
    const char *text;
    const DRIVER_TIME *entry;
    const char *name;
    sint32 half, width, pulse;
    FUNCTION_MARKER(0x8003758C, "GTMAIN.EXE");
    name = trial_courses[selected];
    text_font(2);
    text_flags_set(2);
    half = intensity >> 1;
    if ((sint8)race_menu.style == 9)
        name = hifi_courses[selected];
    race_text_color_set(menu_palette_color_get(3, half));
    if (highlight)
    {
        pulse = menu_pulse_component(0, half);
        race_text_color_set(menu_palette_color_get(6, pulse));
    }
    text = menu_name_strip_prefix(course_resource_name_get(course_name_find(name)));
    width = font_string_width_measure(2, text) - (sint32)strlen(text);
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x - (width >> 1), (uint32)y + 48, text, 0, 0);
    entry = resources[selected];
    menu_option_detail_entry_draw(ordering, x, (uint32)y + 104, intensity, entry + 1, race_strings.total_time, 4);
    return menu_option_detail_entry_draw(ordering, x, (uint32)y + 176, intensity, entry, race_strings.lap_time, 0);
}

uint32 menu_option_detail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    LIST_TRANSITION record;
    const DRIVER_TIME(*resources)[2];
    uint32 color;
    sint32 selected;
    sint16 corners[4];
    FUNCTION_MARKER(0x80037728, "GTMAIN.EXE");
    resources = race_menu.trials;
    menu_item_transition_draw(&record, ordering, &race_list, (uint32)x + 160, (uint32)y + 56, intensity, 1);
    selected = record.previous;
    if (selected >= 0)
    {
        menu_option_detail_column_draw(ordering, (sint32)record.previous_x, y, (sint32)record.previous_intensity, selected, resources, selected == ((sint8)race_menu.course));
    }
    selected = record.selected;
    menu_option_detail_column_draw(ordering, (sint32)record.x, y, (sint32)record.intensity, selected, resources, selected == ((sint8)race_menu.course));
    corners[0] = (sint16)x;
    corners[1] = (sint16)((uint32)y + 48);
    corners[2] = (sint16)((uint32)x + 319);
    corners[3] = (sint16)((uint32)y + 64);
    color = menu_palette_color_get(5, intensity >> 1);
    packet_rectangle_draw(ordering, corners, color);
    menu_option_background_draw(ordering, x, y, intensity);
    return 0;
}

uint32 menu_option_detail_initialize(void)
{
    sint32 mode;
    uint32 count = 21, index, first, second;
    FUNCTION_MARKER(0x80037878, "GTMAIN.EXE");
    mode = (sint8)race_menu.style;
    race_menu.trials = race_status.profile.results.trials;
    if (mode == 9)
    {
        count = 3;
        race_menu.trials = race_status.profile.results.alternate;
    }
    for (index = 0; index < count; ++index)
    {
        race_list.items[index].flags = 3;
    }
    menu_parameter_selector_reset(&race_list);
    first = race_menu.course;
    second = race_menu.course;
    race_list.count = count;
    if (first >= count)
        game_failure("option list index", first);
    race_list.selected = first;
    race_list.previous = second;
    return 0;
}

uint32 menu_quick_options_initialize(void)
{
    uint32 first, second;
    sint32 enabled;
    FUNCTION_MARKER(0x80037948, "GTMAIN.EXE");
    menu_asset_activate(22);
    first = race_selectors.hires.rows[0].flags & 63;
    race_selectors.hires.rows[0].flags = first;
    second = race_selectors.hires.rows[3].flags & 63;
    enabled = (sint8)race_menu.enabled;
    race_selectors.hires.rows[3].flags = second;
    if (!enabled)
    {
        race_selectors.hires.rows[0].flags = first | 64;
        race_selectors.hires.rows[3].flags = second | 64;
    }
    menu_selector_reset(&race_selectors.hires);
    return 0;
}

uint32 menu_text_layout(uint32 index, uint32 draw, uint32 y, uint8 *ordering)
{
    uint32 groups, group, indent;
    FUNCTION_MARKER(0x80029130, "GTMAIN.EXE");
    if (index >= 24)
        game_failure("license lesson", index);
    const LICENSE_LESSON *lesson = &license_lessons[index];
    groups = lesson->groups;
    if (draw)
    {
        const char *title = lesson->title;
        sint32 remaining;
        text_font(2);
        remaining = 288 - (uint32)font_string_width_measure(2, title);
        font_string_draw(ordering, remaining / 2 + 16, y + 2, title);
        text_font(1);
        y += 24;
    }
    indent = race_status.language != 3 ? 8 : 0;
    for (group = 0; group < groups; ++group)
    {
        uint32 words = lesson->starts[group + 1];
        uint32 first = lesson->starts[group];
        while (first < words)
        {
            uint32 used = indent, end = first;
            while (end < words)
            {
                uint32 width = font_string_width_measure(1, lesson->words[end]);
                uint32 candidate;
                if (end != first)
                    width += 4;
                candidate = used + width;
                if ((sint32)candidate >= 289)
                    break;
                ++end;
                used = candidate;
            }
            if (draw)
            {
                uint32 slack = 288 - used;
                sint32 gaps = end - first - 1;
                uint32 x = indent + 16, word;
                if (!gaps)
                    gaps = 1;
                for (word = first; word < end; ++word)
                {
                    const char *text = lesson->words[word];
                    uint32 width = font_string_width_measure(1, text);
                    font_string_draw(ordering, x, y, text);
                    x += 4 + width;
                    if (end != words)
                    {
                        x += (uint32)((sint32)(slack * (word - first + 1)) / gaps) - (uint32)((sint32)(slack * (word - first)) / gaps);
                    }
                }
                y += 12;
            }
            first = end;
            indent = 0;
        }
    }
    return groups + 2;
}

uint32 menu_text_panel_draw(uint8 *ordering, uint32 index)
{
    sint32 lines;
    uint32 y = 64, page, offset;
    FUNCTION_MARKER(0x80029430, "GTMAIN.EXE");
    lines = (sint8)race_session.license.line;
    if (lines)
        y -= 12 * lines;
    page = race_frame.display ? 240 : 0;
    y -= ((sint8)race_session.license.offset);
    offset = page << 11;
    packet_draw_area_set(ordering, offset, page << 10, (page + 239) << 10 | 0x13F);
    text_font(1);
    race_text_color_set(0x808080);
    menu_text_layout(index, 1, y, ordering);
    return packet_draw_area_set(ordering, offset, (page + 64) << 10 | 8, (page + 195) << 10 | 0x137);
}

uint32 menu_panel_background_draw(uint8 *ordering)
{
    static const sint16 menu_panel[4] = {8, 56, 312, 204};
    FUNCTION_MARKER(0x80029520, "GTMAIN.EXE");
    packet_rectangle_draw(ordering, menu_panel, 0x02000000);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 512));
}

sint32 menu_heading_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x8002955C, "GTMAIN.EXE");
    text_font(3);
    race_text_color_set(0x808080);
    return font_string_draw(ordering, 16, 17, race_captions.route);
}

sint32 menu_status_draw(uint8 *ordering)
{
    sint32 width;
    FUNCTION_MARKER(0x800295A8, "GTMAIN.EXE");
    width = font_string_width_measure(1, race_messages.license_test);
    text_font(1);
    race_text_color_set(0x808080);
    return font_string_draw(ordering, 304 - (uint32)width, 32, race_messages.license_test);
}

uint32 menu_result_footer_draw(uint8 *ordering)
{
    static const sint16 title_strip[4] = {0, 0, 320, 28};
    static const sint16 subtitle_strip[4] = {0, 28, 320, 48};
    static const sint16 footer_strip[4] = {0, 216, 320, 240};
    static const sint16 title_divider[4] = {0, 41, 320, 41};
    FUNCTION_MARKER(0x80029614, "GTMAIN.EXE");
    packet_line_segment(ordering, title_divider, 255);
    packet_rectangle_draw(ordering, title_strip, 0x00AA162C);
    packet_rectangle_draw(ordering, subtitle_strip, 0);
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering, footer_strip, 0));
}

uint32 menu_button_draw(uint8 *ordering, uint32 color, const char *text, const sint16 corners[4], uint32 x)
{
    sint32 remaining;
    FUNCTION_MARKER(0x80029684, "GTMAIN.EXE");
    text_font(1);
    race_text_color_set(0x808080);
    remaining = 96 - (uint32)font_string_width_measure(1, text);
    font_string_draw(ordering, x + remaining / 2, 213, text);
    packet_outline_draw(ordering, corners, 0x404040);
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering, corners, color));
}

uint32 packet_line_segment(uint8 *ordering, const sint16 endpoints[4], uint32 color)
{
    uint8 *packet;
    uint32 first, second;
    FUNCTION_MARKER(0x8006F5D4, "GTMAIN.EXE");
    first = (uint16)endpoints[0] | (uint32)(uint16)endpoints[1] << 16;
    second = (uint16)endpoints[2] | (uint32)(uint16)endpoints[3] << 16;
    packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x03000000;
    ((uint32 *)packet)[1] = color ^ 0x41000000;
    ((uint32 *)packet)[2] = first;
    ((uint32 *)packet)[3] = second;
    AddPrim(ordering, packet);
    race_frame.cursor = packet + 16;
    return gpu_packet_link((uintptr)packet);
}

uint32 menu_request_draw(uint8 *ordering, const char *first_text, const char *second_text, uint32 request)
{
    static const sint16 left_button[4] = {64, 209, 160, 225};
    static const sint16 right_button[4] = {160, 209, 256, 225};
    uint32 first, second = 0;
    FUNCTION_MARKER(0x80029740, "GTMAIN.EXE");
    first = menu_request_pulse_color_calculate(0);
    if (race_session.license.selected)
    {
        second = first;
        first = 0;
    }
    menu_button_draw(ordering, first, first_text, left_button, 64);
    menu_button_draw(ordering, second, second_text, right_button, 160);
    menu_text_panel_draw(ordering, request);
    menu_panel_background_draw(ordering);
    text_flags_set(2);
    menu_heading_draw(ordering);
    menu_status_draw(ordering);
    text_flags_set(0);
    return menu_result_footer_draw(ordering);
}

uint32 menu_scroll_tick(void)
{
    sint32 velocity, offset, line;
    uint32 upward;
    FUNCTION_MARKER(0x80029830, "GTMAIN.EXE");
    velocity = (sint8)race_session.license.velocity;
    offset = (sint8)race_session.license.offset;
    line = (sint8)race_session.license.line;
    offset += velocity;
    if (offset >= 12)
    {
        offset = 0;
        velocity = 0;
        ++line;
    }
    upward = offset < -11;
    if (upward)
    {
        offset = 0;
        velocity = 0;
        --line;
    }
    race_session.license.velocity = (uint8)velocity;
    race_session.license.offset = (uint8)offset;
    race_session.license.line = (uint8)line;
    return upward;
}

uint32 menu_request_phase_tick(void)
{
    uint32 phase;
    FUNCTION_MARKER(0x80029898, "GTMAIN.EXE");
    phase = race_session.license.pulse + 1;
    race_session.license.pulse = (uint8)phase;
    return phase;
}

uint32 menu_scroll_limit(uint32 request)
{
    sint32 lines;
    FUNCTION_MARKER(0x800298B4, "GTMAIN.EXE");
    lines = menu_text_layout(request, 0, 0, 0);
    lines -= 11;
    return lines < 0 ? 0 : lines;
}

uint32 menu_request_pulse_color_calculate(uint32 flags)
{
    uint32 intensity;
    FUNCTION_MARKER(0x800298EC, "GTMAIN.EXE");
    intensity = race_session.license.pulse & 7;
    if (race_session.license.pulse & 8)
        intensity ^= 7;
    intensity <<= 5;
    return flags << 24 | intensity | intensity << 8;
}

uint32 save_payload_read(const PROFILE_FILE *source)
{
    FUNCTION_MARKER(0x8002CA80, "GTMAIN.EXE");
    if (data_checksum((const uint8 *)source, 27556) != source->checksum)
        return 0;
    race_status.profile = *source;
    return 1;
}

uint32 save_payload_write(PROFILE_FILE *destination)
{
    FUNCTION_MARKER(0x8002CAD0, "GTMAIN.EXE");
    race_status.profile.checksum = data_checksum((const uint8 *)&race_status.profile, 27556);
    *destination = race_status.profile;
    return sizeof(*destination);
}

uint32 race_time_notice(uint32 unused0, uint32 unused1, uint32 unused2, uint32 time)
{
    uint32 ticks, duration;
    FUNCTION_MARKER(0x8002E06C, "GTMAIN.EXE");
    time_string_format(race_captions.record, time);
    ticks = race_session.tick_rate;
    race_session.timing.message_style = 1;
    duration = ticks * 3;
    race_session.timing.message_ticks = (uint16)duration;
    return duration;
}

uint32 race_result_hints_draw(uint8 *ordering, const char *first_text, const char *second_text)
{
    static const sint16 left_button[4] = {64, 209, 160, 225};
    static const sint16 right_button[4] = {160, 209, 256, 225};
    uint32 first, second = 0;
    FUNCTION_MARKER(0x80030A3C, "GTMAIN.EXE");
    first = race_choice_highlight(0);
    if (race_session.timing.choice)
    {
        second = first;
        first = 0;
    }
    race_centered_label_box_draw(ordering, first, first_text, left_button, 64);
    return race_centered_label_box_draw(ordering, second, second_text, right_button, 160);
}

uint32 race_choice_initialize(void)
{
    uint32 selected;
    FUNCTION_MARKER(0x80030C08, "GTMAIN.EXE");
    selected = race_roster.setup[0].variant != 0;
    race_session.timing.choice = (uint16)selected;
    return selected;
}

uint32 menu_result_mode5_run(uint8 flags, sint16 index, uint32 unused, uint32 alternate, DRIVER_TIME *record, const uint32 *lap_times, sint16 threshold, uint32 extra, uint8 panel)
{
    DRIVER_TIME *second;
    FUNCTION_MARKER(0x80033FF8, "GTMAIN.EXE");
    if (alternate)
    {
        second = record + 2;
        printf("final\n");
    }
    else
    {
        second = record + 1;
        printf("qualify\n");
    }
    race_effect_target(&race_pages.laps);
    return menu_result_panel_run(flags, index, ((RESULT_RECORDS){.first = record, .second = second}), lap_times, threshold, extra, 5, 23, panel);
}

uint32 menu_reward_title_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 palette, sint32 intensity, sint32 elapsed)
{
    uint32 remaining;
    sint32 brightness;
    uint32 position;
    FUNCTION_MARKER(0x80034248, "GTMAIN.EXE");
    if (elapsed >= 9)
        elapsed = 8;
    remaining = 8 - (uint32)elapsed;
    brightness = intensity - (uint32)((sint32)(intensity * remaining) / 8);
    position = x + remaining * 18;
    if (palette < 0)
    {
        palette = reward_colors[(uint32)(reward_panel.animation & 3)];
        race_text_color_set(menu_palette_color_get(palette, brightness >> 1));
        return menu_fixed_text_draw(ordering, position, y, text, 3);
    }
    race_text_color_set(menu_palette_color_get(palette, brightness >> 1));
    return font_string_draw(ordering, position, y, text);
}
