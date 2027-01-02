#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

static sint32 rank_bar_ratio(sint32 numerator, sint32 denominator)
{
    /* Preserve original division faults through the fail-fast exception boundary */
    if (!denominator)
        arithmetic_failure(7);
    if (numerator == -2147483647 - 1 && denominator == -1)
        arithmetic_failure(6);
    return numerator / denominator;
}

/* GTMAIN.EXE 800409A4 */
uint32 menu_rank_bar_draw(uint8 *ordering, sint32 value, sint32 maximum, sint32 x, sint32 y, sint32 intensity, uint32 full_height)
{
    sint32 selected = value;
    uint32 offset = 0;
    uint32 color;
    sint32 ratio;
    uint32 horizontal = x, vertical = y;
    uint32 brightness = intensity, height = 30;
    sint16 corners[4];
    if (value < 0)
    {
        selected = maximum;
        offset = 24;
    }
    color = menu_palette_color_get(6, intensity);
    corners[0] = (sint16)(horizontal + offset);
    corners[1] = (sint16)(vertical + 30);
    corners[2] = (sint16)(horizontal + 243);
    corners[3] = corners[1];
    packet_rectangle_draw(ordering, corners, color);
    ratio = rank_bar_ratio(selected * 255u, maximum);
    corners[0] = (sint16)(horizontal + 31);
    corners[1] = (sint16)(vertical + 28);
    corners[2] = (sint16)(horizontal + 248);
    corners[3] = corners[1];
    packet_rectangle_draw(ordering, corners, (uint8)((sint32)((255u - ratio) * brightness) >> 7) | brightness << 4 & 0xFF00 | (uint32)(uint8)((sint32)(ratio * brightness) >> 7) << 16);
    if (!full_height)
    {
        vertical += 6;
        height = 24;
    }
    corners[0] = (sint16)(horizontal + offset);
    corners[1] = (sint16)vertical;
    corners[2] = (sint16)(horizontal + 247);
    corners[3] = (sint16)(vertical + height - 1);
    packet_rectangle_draw(ordering, corners, (uint8)(intensity >> 3) | brightness << 6 & 0xFF00 | (uint32)(uint8)(intensity >> 1) << 16 | 0x02000000);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 544));
}

/* GTMAIN.EXE 800362E4 */
/* GTMAIN.EXE 80038CA8 */
uint32 menu_player_indicator_draw(uint8 *ordering, sint32 x, sint32 y)
{
    menu_stream_check();
    return menu_indicator_draw(ordering, x + 160u, y + 136u, -512, 0x208, 0, 2, 1);
}

/* GTMAIN.EXE 800365EC */
uint32 menu_race_list_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    MENU_LAYOUT_ROWS descriptor;
    uint32 index = 0;
    sint32 descriptor_y;
    menu_race_caption_draw(ordering, x, y, intensity, (sint8)race_menu.style >= 3);
    descriptor_y = y - ((menu_list_extent(race_menu.selector) >> 1) - 128u);
    menu_descriptor_draw(ordering + 4, race_menu.selector, x + 32u, descriptor_y, intensity, &descriptor);
    for (;;)
    {
        sint32 row;
        if (index >= sizeof descriptor - 2u)
            game_failure("Native race list descriptor sentinel extent", 0x800365EC);
        row = descriptor.selected[index];
        if (row < 0)
            break;
        if (!race_menu.actions || (uint32)row >= race_menu.actions->count)
            game_failure("race action", row);
        if (race_menu.actions->items[row] == 4)
        {
            const char *label = race_strings.on;
            uint32 width;
            uint32 label_x;
            sint32 label_y;
            if (race_status.profile.options.hud == 1)
                label = race_strings.off;
            text_flags_set(0);
            text_font(2);
            race_text_color_set(menu_palette_color_get(6, intensity >> 1));
            width = font_string_width_measure(2, race_strings.ghost);
            if (index >= (sizeof descriptor - 98u) / 2u)
                game_failure("Native race list descriptor coordinates extent", 0x800365EC);
            label_x = descriptor.x[index];
            label_y = descriptor.y[index];
            font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), label_x + width + 16, label_y, label, 1, 0);
        }
        ++index;
    }
    if ((sint8)race_menu.indicator == 1)
        menu_indicator_draw(ordering + 8, x + 196u, y + 136u, (sint16)race_menu.angle, 520, 0, 3, 2);
    return 0;
}

static sint32 roster_width_measure(sint32 font, const char *text, sint32 spacing)
{
    return font_string_width_measure(font, text) + (sint32)strlen(text) * (spacing - 1);
}

static uint32 roster_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 spacing)
{
    return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x, y, text, spacing, 0);
}

/* GTMAIN.EXE 8003687C */
uint32 menu_race_roster_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    MENU_LAYOUT_ROWS descriptor;
    char digit[8];
    uint32 row;
    digit[0] = 0;
    digit[1] = 0;
    menu_descriptor_draw(ordering + 4, &race_selectors.grid, x + 32u, y + 72u, intensity, &descriptor);
    text_flags_set(0);
    text_font(2);
    for (row = 0; row < 6; ++row)
    {
        sint32 brightness;
        uint32 selected;
        uint32 color, slot;
        sint32 width;
        digit[0] = (char)(row + 49);
        brightness = descriptor.brightness[row];
        selected = row == (uint32)race_selectors.grid.selected;
        race_text_color_set(menu_palette_color_get(6, brightness));
        color = menu_gray((uint8)brightness);
        if (selected)
        {
            sint32 pulse = menu_pulse_component(0, brightness);
            race_text_color_set(menu_palette_color_get(6, pulse));
            pulse = menu_pulse_component(0, brightness);
            color = menu_gray((uint8)pulse);
        }
        width = roster_width_measure(2, digit, 0);
        roster_draw(ordering, x - ((width >> 1) - 32u), descriptor.y[row], digit, 0);
        for (slot = 0; slot < ROSTER_CAPACITY; ++slot)
        {
            const char *name;
            if (race_roster.cars[slot].grid_pos != row)
                continue;
            name = resource_name_get(race_roster.cars[slot].id);
            race_text_color_set(color);
            roster_draw(ordering, x + 48u, descriptor.y[row], name, 0);
            if ((sint8)race_menu.roster_indicator == 1 && selected)
                menu_indicator_draw(ordering + 8, x + 196u, y + 136u, (sint16)race_menu.angle, 520, slot, 3, 2);
            break;
        }
    }
    return 0;
}

/* GTMAIN.EXE 800325C4 */
sint32 menu_result_list_tick(void)
{
    sint32 result = 0;
    uint32 phase;
    FUNCTION_MARKER(0x800325C4, "GTMAIN.EXE");
    menu_phase_tick();
    menu_stream_check();
    phase = result_panel.phase;
    switch (phase)
    {
        case 54:
        {
            sint32 mode = (sint8)result_panel.mode;
            if (mode >= 7 && mode < 9)
                result_panel.phase = 78;
            menu_sound(1);
            goto capture_and_advance;
        }
        case 78:
        case 102:
            menu_sound(1);
            goto capture_and_advance;
        case 66:
            menu_sound(1);
            phase = result_panel.phase;
            result_panel.heading_timer = 6;
            result_panel.phase = (uint16)(phase + 1);
            break;
        case 90:
            menu_sound(1);
            phase = result_panel.phase;
            result_panel.total_timer = 6;
            result_panel.phase = (uint16)(phase + 1);
            break;
        case 114:
        {
            uint32 count;
            sint32 signed_count, step = 1;
            menu_sound(1);
            count = result_panel.revealed;
            result_panel.lap_timer = 6;
            count += 1;
            result_panel.revealed = (uint16)count;
            signed_count = (sint16)count;
            if (signed_count >= 3)
            {
                step = (signed_count - 2) / 2 + 1;
                if ((sint16)result_panel.phase + step >= 126)
                {
                    result_panel.phase = 126;
                    step = 0;
                }
            }
            result_panel.phase = (uint16)(result_panel.phase + (uint32)step);
            break;
        }
        case 126:
        {
            sint32 count = (sint16)result_panel.revealed;
            if (count < ((sint16)result_panel.lap_count))
            {
                count = (sint16)result_panel.revealed;
                result_panel.phase = 114;
                menu_list_select(&race_selectors.laps, count - 1);
            }
            else
                result_panel.phase = 127;
            break;
        }
        case 127:
            if ((sint16)result_panel.lap_count >= 4)
            {
                uint32 buttons = race_menu_pads[0].pressed;
                sint32 row = race_selectors.laps.selected;
                buttons |= race_menu_pads[0].repeated;
                if (buttons & 0x400)
                {
                    menu_sound(0);
                    menu_list_select(&race_selectors.laps, row - 10);
                }
                else if (buttons & 0x800)
                {
                    menu_sound(0);
                    menu_list_select(&race_selectors.laps, row + 10);
                }
                else
                    menu_selector_input(&race_selectors.laps, &race_menu_pads[0]);
            }
            menu_selector_layout(&race_selectors.laps);
            if (race_menu_pads[0].pressed & 0xFF0F)
            {
                sint32 mode;
                RACE_PAGE *descriptor = &race_pages.exit_delay;
                menu_sound(4);
                mode = (sint8)result_panel.mode;
                if (mode != 5)
                {
                    if (mode == 1 || mode == 6)
                    {
                        if (((sint16)result_panel.index) >= 0 || result_panel.flags)
                            descriptor = &race_pages.entry;
                    }
                    else if (result_panel.flags)
                        descriptor = &race_pages.entry;
                }
                result = 3;
                menu_push(descriptor);
            }
            break;
        default:
        capture_and_advance:
            menu_state_capture(&race_selectors.laps);
            result_panel.phase = (uint16)(result_panel.phase + 1);
            break;
    }
    menu_counters_tick();
    return result;
}

RESULT_PANEL result_panel;

/* GTMAIN.EXE 80033ABC */
uint32 menu_result_panel_run(uint8 flags, sint16 index, RESULT_RECORDS records, const uint32 *lap_times, sint16 threshold, uint32 extra, uint8 mode, uint8 style, uint8 panel)
{
    printf("arc result menu\n");
    result_panel.flags = flags;
    result_panel.index = index;
    result_panel.records = records;
    result_panel.palette_frame = 0;
    result_panel.value = extra;
    if (threshold > 100)
    {
        game_failure("result lap count", (uint32)threshold);
    }
    result_panel.lap_times = lap_times;
    result_panel.lap_count = threshold;
    result_panel.panel = panel;
    race_selectors.laps = (VERTICAL_MENU){.height = 13, .spacing = 2};
    menu_panel_special_bind(&race_pages.begin);
    result_panel.angle = 3584;
    result_panel.revealed = 0;
    result_panel.lap_timer = 0xFFFF;
    result_panel.total_timer = 0xFFFF;
    result_panel.heading_timer = 0xFFFF;
    result_panel.phase = 0;
    result_panel.mode = mode;
    race_pages.entry.palette = style;
    race_pages.laps.palette = style;
    race_music_init();
    gt_xa_stop(&race_stream);
    menu_frame_run();
    result_panel.lap_times = NULL;
    result_panel.records = (RESULT_RECORDS){0};
    gt_xa_stop(&race_stream);
    return 0;
}

/* GTMAIN.EXE 80033E44 */
uint32 menu_result_mode7_run(uint8 flags, DRIVER_TIME *first, DRIVER_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra)
{
    race_effect_target(&race_pages.laps);
    return menu_result_panel_run(flags, 0, ((RESULT_RECORDS){.first = first, .second = second}), lap_times, threshold, extra, 7, 4, 0);
}

/* GTMAIN.EXE 80033EE0 */
uint32 menu_result_mode8_run(uint8 flags, DRIVER_TIME *first, DRIVER_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra)
{
    race_effect_target(&race_pages.laps);
    return menu_result_panel_run(flags, 0, ((RESULT_RECORDS){.first = first, .second = second}), lap_times, threshold, extra, 8, 24, 0);
}

/* GTMAIN.EXE 800340D4 */
uint32 menu_result_mode4_run(uint32 extra, sint16 index, DRIVER_TIME *first)
{
    race_effect_target(&race_pages.results);
    return menu_result_panel_run(0, index, ((RESULT_RECORDS){.first = first}), NULL, 1, extra, 4, 22, 0);
}

/* GTMAIN.EXE 80034150 */
uint32 menu_result_mode4_alternate_run(uint32 extra, sint16 index, DRIVER_TIME *first)
{
    race_effect_target(&race_pages.results);
    return menu_result_panel_run(0, index, ((RESULT_RECORDS){.first = first}), NULL, 1, extra, 4, 22, 0);
}

const sint8 place_colors[4][4] = {
    {2, 2, 3, 3},
    {6, 6, 3, 3},
    {0, 4, 0, 4},
    {6, 6, 6, 6},
};

static sint32 result_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

static sint32 result_phase(void)
{
    return (sint16)result_panel.phase;
}

static void result_mode(sint32 mode)
{
    menu_mode_setup(mode);
}

static void result_place_format(char output[32], sint32 number)
{
    snprintf(output, 32, race_strings.ordinal, number);
}

static void result_circle(uint8 *ordering, sint32 x, sint32 y)
{
    menu_indicator_draw(ordering, x, y, ((sint16)result_panel.angle), 630, 0, 3, 2);
}

static void result_label(uint8 *ordering, sint32 x, sint32 y, const char *label, sint32 intensity, sint32 threshold, sint32 palette)
{
    sint32 width = font_string_width_measure(3, label);
    sint32 centered = x - (uint32)((width >> 1) - 160);
    sint32 phase = result_phase() - threshold;
    menu_row_transition(ordering, centered, y, label, intensity, phase, palette);
}

/* GTMAIN.EXE 800335EC */
uint32 menu_result_prepare(void)
{
    return menu_result_tail_prepare((sint16)result_panel.index);
}

/* GTMAIN.EXE 800335F4 */
/* receives the competitor predicate in v0 */
uint32 menu_result_tail_prepare(sint32 competitor)
{
    sint32 mode;
    const char *name;
    race_pages.results.title = race_strings.results;
    if (competitor >= 0)
        race_pages.results.title = race_strings.new_record;
    name = resource_name_get(((sint16)race_session.players[0].car_id));
    mode = (sint8)result_panel.mode;
    result_panel.car_name = name;
    result_panel.course_name = "";
    if (mode == 3)
    {
        if (result_panel.value >= 10001)
            result_panel.value = 9999;
        snprintf(result_panel.total, sizeof(result_panel.total), race_strings.mph_value, (int)result_panel.value);
    }
    else
        time_string_format(result_panel.total, result_panel.value);
    result_mode((sint8)result_panel.mode);
    return 0;
}

/* GTMAIN.EXE 80032D1C */
uint32 menu_lap_results_prepare(void)
{
    return menu_lap_results_tail_prepare(result_panel.flags);
}

/* GTMAIN.EXE 80032D24 */
/* receives record flags in v0 */
uint32 menu_lap_results_tail_prepare(uint32 record_flags)
{
    const char *name;
    uint32 active = record_flags & 1, record = 0, flag, course, i = 0;
    sint32 laps;
    if (active)
    {
        record = result_panel.records.first ? result_panel.records.first->time : result_panel.records.lap->time;
    }
    flag = result_panel.flags;
    race_pages.laps.title = race_strings.results;
    if (flag)
        race_pages.laps.title = race_strings.new_record;
    name = resource_name_get(((sint16)race_session.players[0].car_id));
    course = race_session.course;
    result_panel.car_name = name;
    name = menu_name_strip_prefix(course_resource_name_get(course));
    laps = (sint16)result_panel.lap_count;
    result_panel.course_name = name;
    if (laps > 0)
        do
        {
            uint32 value = result_panel.lap_times[i];
            time_string_format(result_panel.laps[i], value);
            result_panel.record_laps[i] = active && record == value;
            laps = (sint16)result_panel.lap_count;
            ++i;
        } while ((sint32)i < laps);
    time_string_format(result_panel.total, result_panel.value);
    laps = (sint16)result_panel.lap_count;
    race_selectors.laps.count = result_panel.lap_count;
    race_selectors.laps.visible = laps > 3 ? 3 : (uint32)laps;
    menu_selector_reset(&race_selectors.laps);
    printf("record %d\n", result_panel.flags);
    printf("laps %d\n", (sint16)result_panel.lap_count);
    result_mode((sint8)result_panel.mode);
    return 0;
}

/* GTMAIN.EXE 80033330 */
uint32 menu_result_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    return menu_result_tail_draw(ordering, x, y, intensity, ((sint8)result_panel.mode), ((sint16)result_panel.index));
}

/* GTMAIN.EXE 80033340 */
/* receives mode and competitor in v0 and v1 */
uint32 menu_result_tail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 mode, sint32 competitor)
{
    uint32 alternate = mode == 3, present = competitor >= 0;
    const char *label;
    sint32 row_x, palette;
    char formatted[32];
    if (!present)
    {
        row_x = result_add(x, 124);
        label = race_strings.unranked;
        palette = 5;
    }
    else
    {
        row_x = result_add(x, 100);
        if (competitor >= 3)
        {
            label = formatted;
            palette = 3;
            result_place_format(formatted, (sint16)result_panel.index + 1);
        }
        else
        {
            label = race_ordinal(competitor);
            palette = place_colors[competitor][result_panel.palette_frame];
        }
    }
    text_font(1);
    text_flags_set(0);
    menu_footer_draw(ordering, result_add(x, 160), result_add(y, 48), intensity);
    text_font(2);
    race_text_color_set(menu_gray((uint8)(intensity >> 1)));
    if (result_phase() >= 54)
        menu_row_transition(ordering, result_add(x, 40), result_add(y, 80), alternate ? race_strings.max_speed : race_strings.time, intensity, result_phase() - 54, 3);
    if (result_phase() >= 78)
        menu_row_transition(ordering, result_add(x, 40), result_add(y, 128), race_strings.ranking, intensity, result_phase() - 78, 3);
    if ((sint16)result_panel.total_timer >= 0)
        menu_row_draw(ordering, row_x, result_add(y, 96), result_panel.total, intensity, (sint16)result_panel.total_timer, present, -1, alternate);
    text_font(3);
    if (result_phase() >= 90)
        result_label(ordering, x, result_add(y, 144), label, intensity, 90, palette);
    result_circle(ordering + 8, result_add(x, 160), result_add(y, 136));
    return 0;
}

/* GTMAIN.EXE 800328AC */
uint32 menu_lap_results_draw(uint8 *ordering, sint32 x, sint32 y, uint32 descriptor_mode, sint32 intensity)
{
    /* The descriptor owner does not read this original argument */
    return menu_lap_results_tail_draw(ordering, x, y, intensity, ((sint8)result_panel.mode));
}

/* GTMAIN.EXE 800328B4 */
/* receives its initial mode in v1 */
uint32 menu_lap_results_tail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 initial_mode)
{
    sint32 mode = initial_mode, vertical_a = 0, vertical_b = 0, competitor, palette, list_x, scroll_x;
    uint32 flag, animated, i = 0, descriptor_value = 0;
    const char *label;
    MENU_LAYOUT_ROWS descriptor;
    char formatted[32];
    sint16 slide;
    if (mode >= 7 && mode < 9)
    {
        vertical_a = 24;
        vertical_b = 16;
    }
    competitor = (sint16)result_panel.index;
    if (competitor < 0)
    {
        label = race_strings.unranked;
        palette = 5;
    }
    else if (competitor >= 3)
    {
        label = formatted;
        palette = 3;
        result_place_format(formatted, (sint16)result_panel.index + 1);
    }
    else
    {
        label = race_ordinal(competitor);
        palette = place_colors[competitor][result_panel.palette_frame];
    }
    flag = result_panel.flags;
    animated = flag & 2;
    list_x = result_add(x, (flag & 1) ? 100 : 148);
    scroll_x = result_add(x, (flag & 1) ? 164 : 176);
    if (result_phase() != 127)
        scroll_x = result_add(x, -256);
    menu_descriptor_draw(ordering, &race_selectors.laps, scroll_x, result_add(y, 168 - vertical_b), intensity, &descriptor);
    slide = descriptor.scroll;
    text_font(1);
    text_flags_set(0);
    menu_footer_draw(ordering, result_add(x, 160), result_add(y, 48), intensity);
    text_font(2);
    mode = (sint8)result_panel.mode;
    if ((mode < 7 || mode >= 9) && result_phase() >= 54)
        menu_row_transition(ordering, result_add(x, 32), result_add(y, 72), race_strings.ranking, intensity, result_phase() - 54, 3);
    race_text_color_set(menu_gray((uint8)(intensity >> 1)));
    if (result_phase() >= 78)
        menu_row_transition(ordering, result_add(x, 32), result_add(y, 114 - vertical_a), race_strings.total_time, intensity, result_phase() - 78, 3);
    if (result_phase() >= 102)
        menu_row_transition(ordering, result_add(x, 32), result_add(y, 152 - vertical_b), race_strings.lap_time, intensity, result_phase() - 102, 3);
    if ((sint16)result_panel.total_timer >= 0)
        menu_row_draw(ordering, result_add(x, animated ? 100 : 148), result_add(y, 130 - vertical_a), result_panel.total, intensity, (sint16)result_panel.total_timer, animated, -1, 0);
    if ((sint16)result_panel.revealed > 0)
        do
        {
            sint32 row = 0, position = (sint16)menu_descriptor_lookup(&descriptor, i, &descriptor_value);
            if ((sint32)i == (sint16)result_panel.revealed - 1)
            {
                row = (sint16)result_panel.lap_timer;
                if (row)
                    position = result_add(position, slide);
            }
            if (position != -256)
            {
                menu_row_draw(ordering, list_x, position, result_panel.laps[i], descriptor_value * 2, row, result_panel.record_laps[i], (sint32)i + 1, 0);
            }
            ++i;
        } while ((sint32)i < (sint16)result_panel.revealed);
    mode = (sint8)result_panel.mode;
    if (mode < 7 || mode >= 9)
    {
        text_font(3);
        if (result_phase() >= 66)
            result_label(ordering, x, result_add(y, 88), label, intensity, 66, palette);
    }
    result_circle(ordering + 8, result_add(x, 160), result_add(y, 136));
    return 0;
}

uint32 menu_roster_panel_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    const LICENSE_LESSON *table;
    const char *entry;
    char formatted[48];
    uint32 arrow_color, shade;
    uint32 arguments[1], selected, row = 0, unsigned_count, width, highlight;
    uint32 label_x, label_y;
    sint32 count, selection, half = intensity >> 1, offset = 0, pulse;
    sint16 corners[4];
    FUNCTION_MARKER(0x80039030, "GTMAIN.EXE");
    table = license_names();
    arrow_color = menu_palette_color_get(0, intensity);
    menu_machine_caption_draw(ordering, x, y, intensity);
    text_flags_set(2);
    text_font(0);
    race_text_color_set(menu_palette_color_get(6, half));
    selected = race_status.launch.race;
    arguments[0] = selected + 1;
    snprintf(formatted, sizeof(formatted), race_strings.session, (sint32)arguments[0]);
    if (selected >= 8)
        game_failure("license race", selected);
    entry = table[selected].title;
    menu_caption_plain_draw(ordering, x - ((uint32)((sint32)menu_caption_width_measure(entry) >> 1) - 160), (uint32)y + 40, entry);
    corners[0] = (sint16)x;
    corners[1] = (sint16)((uint32)y + 42);
    corners[2] = (sint16)((uint32)x + 319);
    corners[3] = (sint16)((uint32)y + 57);
    shade = intensity >> 3 & 255;
    packet_rectangle_draw(ordering, corners, shade | shade << 8 | (intensity >> 2 & 255) << 16);
    count = (sint8)license_panel.count;
    unsigned_count = license_panel.count;
    if (count > 0)
    {
        do
        {
            menu_roster_slot_draw(ordering, offset - ((uint32)(sint8)unsigned_count * 12 - 168), (uint32)y + 62, intensity, row);
            ++row;
            count = (sint8)license_panel.count;
            unsigned_count = license_panel.count;
            offset += 24;
        } while ((sint32)row < count);
    }
    text_flags_set(2);
    highlight = race_selectors.events.selected == 2;
    selection = (sint8)license_panel.selected;
    race_text_color_set(menu_gray(half));
    width = race_menu_text_width_measure(2, race_strings.try_session, 0);
    label_x = (uint32)x + 72;
    label_y = (uint32)y + 132;
    race_menu_text_draw(ordering, label_x, label_y, race_strings.try_session, 0);
    if (race_navigation.visible != 0 && highlight)
    {
        packet_triangle_left(ordering, x + width + 72 - 9, (uint32)y + 140, arrow_color);
        packet_triangle_right(ordering, x + width + 72 + 19, (uint32)y + 140, arrow_color);
    }
    arguments[0] = (uint32)selection + 1;
    snprintf(formatted, sizeof(formatted), race_strings.number, (sint32)arguments[0]);
    race_text_color_set(menu_gray(half));
    if (highlight)
    {
        pulse = menu_pulse_component(0, half);
        race_text_color_set(menu_gray(pulse));
    }
    race_menu_text_draw(ordering, x + width + 72, label_y, formatted, 0);
    text_flags_set(1);
    race_text_color_set(menu_palette_color_get(6, half));
    if ((uint32)selection >= 8)
        game_failure("license choice", selection);
    entry = table[selection].title;
    menu_caption_width_measure(entry);
    menu_caption_plain_draw(ordering, (uint32)x + 80, (uint32)y + 149, entry);
    arrow_color = menu_palette_color_get(4, intensity);
    corners[1] = (sint16)((uint32)y + 162);
    corners[2] = (sint16)((uint32)x + 391);
    corners[3] = (sint16)((uint32)y + 162);
    corners[0] = (sint16)label_x;
    packet_rectangle_draw(ordering + 4, corners, arrow_color);
    corners[0] = (sint16)((uint32)x + 52);
    corners[1] = (sint16)((uint32)y + 142);
    corners[2] = (sint16)((uint32)x + 62);
    corners[3] = (sint16)((uint32)y + 152);
    packet_rectangle_draw(ordering + 4, corners, arrow_color);
    menu_list_extent(&race_selectors.events);
    menu_descriptor_draw(ordering, &race_selectors.events, label_x, (uint32)y + 96, intensity, NULL);
    menu_backdrop_draw(ordering + 8000, x, y, half, half, half);
    return 0;
}

const MENU_SPRITE license_icons[4] = {
    {25, 0x40250000, 16, 16},
    {25, 0x40650000, 16, 16},
    {25, 0x40A50000, 16, 16},
    {25, 0x40E50000, 16, 16},
};

static uint32 roster_slot_outline_draw(uint8 *ordering, const sint16 *corners, uint32 color)
{
    return packet_outline_draw(ordering, corners, color);
}

static sint32 roster_slot_width_measure(sint32 font, const char *text)
{
    return font_string_width_measure(font, text);
}

/* GTMAIN.EXE 80038F08 */
sint32 menu_roster_slot_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 slot)
{
    char digit[8];
    const MENU_SPRITE *descriptor;
    uint32 shade;
    sint16 corners[4];
    sint32 width;
    digit[0] = 0;
    digit[1] = 0;
    if (slot >= 8)
        game_failure("license slot", slot);
    uint32 medal = license_medals()[slot];
    if (medal >= 4)
        game_failure("license medal", medal);
    descriptor = &license_icons[medal];
    menu_sprite_draw(descriptor, ordering, (uint16)(x - 8u), y + 10u, (uint8)intensity);
    corners[0] = (sint16)(x - 9u);
    corners[1] = (sint16)(y + 9u);
    corners[2] = (sint16)(x + 8u);
    corners[3] = (sint16)(y + 26u);
    shade = (uint8)(intensity >> 2);
    roster_slot_outline_draw(ordering, corners, shade | shade << 8 | shade << 16);
    race_text_color_set(menu_gray((uint8)(intensity >> 1)));
    text_font(1);
    text_flags_set(0);
    digit[0] = (char)(uint8)(slot + 49);
    width = roster_slot_width_measure(2, digit);
    return font_string_draw(ordering, x - (uint32)(width >> 1), y, digit);
}

static void time_roster_fixed_text(uint8 *ordering, sint32 x, sint32 y, const char text[64])
{
    race_text_draw(ordering, (sint16)x, (sint16)y, text);
}

static void time_roster_time_format(char output[64], uint32 milliseconds)
{
    time_string_format(output, milliseconds);
}

static void time_roster_interval(char output[64], sint32 difference)
{
    snprintf(output, 64, "%+5d'%03d\"", difference / 1000, difference % 1000);
}

static sint32 time_roster_width_measure(sint32 font, const char text[64])
{
    return font_string_width_measure(font, text);
}

/* GTMAIN.EXE 800214C8 */
void race_time_roster_draw(uint8 *ordering, sint32 y, sint32 count)
{
    uint32 leader_time, row = 0;
    char text[64];
    text_font(2);
    text_advance(10);
    const RACE_STANDING *node = race_session.time_leader;
    if (!node)
        return;
    leader_time = node->time;
    while (node)
    {
        uint32 color = 0x00808080;
        if ((sint32)row >= count)
            return;
        if (node->player == 1)
            color = 0x00808000;
        race_text_color_set(color);
        text[0] = (char)(uint8)(row + 49);
        text[1] = 0;
        time_roster_fixed_text(ordering, 16, y, text);
        const char *name = resource_name_get(node->model);
        font_string_draw(ordering, 32, y, name);
        if (!row)
        {
            time_roster_time_format(text, leader_time);
            time_roster_fixed_text(ordering, 204, y, text);
        }
        else if (node->time == 0xFFFFFFFF)
        {
            sint32 width;
            memcpy(text, race_messages.running, sizeof(race_messages.running));
            width = time_roster_width_measure(2, text);
            font_string_draw(ordering, 304u - width, y, text);
        }
        else
        {
            sint32 difference = node->time - leader_time;
            if (difference > 99999999)
                difference = 99999999;
            time_roster_interval(text, difference);
            time_roster_fixed_text(ordering, 204, y, text);
        }
        y += 18u;
        node = node->next_time;
        ++row;
    }
}
