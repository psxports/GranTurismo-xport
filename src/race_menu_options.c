#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_runtime.h"
#include "game_state.h"
#include "race_program.h"
#include "replay.h"
#include "game_services.h"
#include "xport_trace.h"
#include "game_format.h"

uint32 menu_selector_1c20_initialize(void)
{
    FUNCTION_MARKER(0x80037A38, "GTMAIN.EXE");
    menu_asset_activate(22);
    menu_selector_reset(&race_selectors.practice);
    return 0;
}

uint32 menu_selector_1ca8_initialize(void)
{
    uint32 first, second;
    sint32 enabled;
    FUNCTION_MARKER(0x80037A64, "GTMAIN.EXE");
    menu_asset_activate(22);
    first = race_selectors.trial.rows[0].flags & 63;
    race_selectors.trial.rows[0].flags = first;
    second = race_selectors.trial.rows[4].flags & 63;
    enabled = (sint8)race_menu.enabled;
    race_selectors.trial.rows[4].flags = second;
    if (!enabled)
    {
        race_selectors.trial.rows[0].flags = first | 64;
        race_selectors.trial.rows[4].flags = second | 64;
    }
    menu_selector_reset(&race_selectors.trial);
    return 0;
}

uint32 menu_selector_1d4c_initialize(void)
{
    uint32 first, second;
    sint32 enabled;
    FUNCTION_MARKER(0x80037ADC, "GTMAIN.EXE");
    menu_asset_activate(22);
    first = race_selectors.battle.rows[0].flags & 63;
    race_selectors.battle.rows[0].flags = first;
    second = race_selectors.battle.rows[2].flags & 63;
    enabled = (sint8)race_menu.enabled;
    race_selectors.battle.rows[2].flags = second;
    if (!enabled)
    {
        race_selectors.battle.rows[0].flags = first | 64;
        race_selectors.battle.rows[2].flags = second | 64;
    }
    menu_selector_reset(&race_selectors.battle);
    return 0;
}

uint32 menu_selector_1da8_initialize(void)
{
    uint32 first, second;
    sint32 enabled;
    FUNCTION_MARKER(0x80037B54, "GTMAIN.EXE");
    menu_asset_activate(22);
    first = race_selectors.challenge.rows[0].flags & 63;
    race_selectors.challenge.rows[0].flags = first;
    second = race_selectors.challenge.rows[3].flags & 63;
    enabled = (sint8)race_menu.enabled;
    race_selectors.challenge.rows[3].flags = second;
    if (!enabled)
    {
        race_selectors.challenge.rows[0].flags = first | 64;
        race_selectors.challenge.rows[3].flags = second | 64;
    }
    menu_selector_reset(&race_selectors.challenge);
    return 0;
}

uint32 menu_selector_1e28_initialize(void)
{
    uint32 first, second, third, fourth;
    sint32 enabled, mode;
    FUNCTION_MARKER(0x80037BCC, "GTMAIN.EXE");
    menu_asset_activate(22);
    first = race_selectors.championship_rows[0].flags & 63;
    race_selectors.championship_rows[0].flags = first;
    second = race_selectors.championship_rows[2].flags & 63;
    third = race_selectors.final_rows[0].flags & 63;
    race_selectors.championship_rows[2].flags = second;
    race_selectors.final_rows[0].flags = third;
    fourth = race_selectors.final_rows[1].flags & 63;
    enabled = (sint8)race_menu.enabled;
    race_selectors.final_rows[1].flags = fourth;
    if (!enabled)
    {
        race_selectors.championship_rows[0].flags = first | 64;
        race_selectors.championship_rows[2].flags = second | 64;
        race_selectors.final_rows[0].flags = third | 64;
        race_selectors.final_rows[1].flags = fourth | 64;
    }
    race_menu.actions = &final_actions;
    mode = (sint8)race_menu.has_next;
    race_selectors.championship.rows = race_selectors.final_rows;
    if (mode)
    {
        race_selectors.championship.rows = race_selectors.championship_rows;
        race_menu.actions = &next_actions;
    }
    race_selectors.championship.visible = 3;
    race_selectors.championship.count = 3;
    menu_selector_reset(&race_selectors.championship);
    return 0;
}

sint32 alternate_trial_mode8_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80037DC0, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.hi_res_arcade, disabled, &race_selectors.hires, &alternate_actions, 8);
}

sint32 trial_mode4_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80037E40, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.trial, disabled, &race_selectors.trial, &time_trial_actions, 4);
}

sint32 trial_mode4_course_options(void)
{
    FUNCTION_MARKER(0x80037E80, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.practice, 0, &race_selectors.practice, &practice_actions, 4);
}

sint32 menu_end_title_transition_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 palette, sint32 intensity)
{
    uint32 phase;
    sint32 faded;
    FUNCTION_MARKER(0x800381A4, "GTMAIN.EXE");
    phase = (sint16)license_panel.flash;
    faded = intensity - (uint32)((sint32)(intensity * phase) / 8);
    race_text_color_set(menu_palette_color_get(palette, faded >> 1));
    return font_string_draw(ordering, x + phase * 18, y, text);
}

uint32 menu_license_name_tick(void)
{
    uint32 flags, input_span;
    RACE_PAGE *descriptor;
    sint32 selected, group, section, index;
    FUNCTION_MARKER(0x8003872C, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    selected = menu_name_edit(&license_editor, &race_menu_pads[0]);
    if (selected == -2)
    {
        menu_sound(6);
        return 0;
    }
    if (selected != 0)
        return 0;
    group = (sint8)license_panel.group;
    section = (sint8)license_panel.test;
    index = (sint8)license_panel.rank;
    if ((uint32)group >= 3 || (uint32)section >= 8 || (uint32)index >= 8)
        game_failure("license name", index);
    char *name = race_status.profile.results.license[group][section][index].name;
    input_span = license_editor.length + 1;
    if (input_span > 12)
        game_failure("license name length", input_span);
    const char *input = license_editor.text;
    memcpy(race_status.driver_name, input, input_span);
    memcpy(name, input, input_span);
    printf("license name %d <%s><%s>\n", index, input, name);
    flags = license_panel.flags;
    descriptor = &race_pages.event;
    if (flags & 1)
        descriptor = &race_pages.license_award;
    else if (flags & 4)
    {
        descriptor = &race_pages.machine;
        printf("to get!!!\n");
    }
    menu_push(descriptor);
    menu_sound(4);
    return 3;
}

uint32 menu_license_name_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    FUNCTION_MARKER(0x800388B0, "GTMAIN.EXE");
    menu_name_keyboard_draw(ordering, &license_editor, (uint32)x + 32, (uint32)y + 56, intensity);
    return 0;
}

uint32 menu_license_name_initialize(void)
{
    FUNCTION_MARKER(0x800388E8, "GTMAIN.EXE");
    menu_resource_request_initialize(&license_editor, 11, 128);
    menu_name_text_set(&license_editor, race_status.driver_name);
    return 0;
}

uint32 menu_license_award_tick(void)
{
    uint32 next, flags;
    RACE_PAGE *descriptor;
    FUNCTION_MARKER(0x80038938, "GTMAIN.EXE");
    menu_stream_check();
    menu_model_pose_tick(&reveal_pose, 0);
    if (!race_navigation.enabled)
        return 0;
    license_flash_tick();
    if ((uint32)license_panel.award_phase == 30)
    {
        menu_sound(1);
        next = license_panel.award_phase;
        license_panel.flash = (uint16)8;
        license_panel.award_phase = (uint16)(next + 1);
    }
    else if ((uint32)license_panel.award_phase == 60)
    {
        license_panel.award_phase = (uint16)(license_panel.award_phase + 1);
    }
    else if ((uint32)license_panel.award_phase == 90)
    {
        if (!(race_menu_pads[0].pressed & 0xFF0F))
            return 0;
        flags = license_panel.flags;
        descriptor = flags & 4 ? &race_pages.machine : &race_pages.event;
        menu_push(descriptor);
        menu_sound(4);
        return 3;
    }
    else
    {
        license_panel.award_phase = (uint16)(license_panel.award_phase + 1);
    }
    return 0;
}

uint32 menu_license_award_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    FUNCTION_MARKER(0x80038A88, "GTMAIN.EXE");
    return menu_license_award_draw_carried(ordering, x, y, unused, intensity, ((sint8)license_panel.group), license_panel.award_phase);
}

uint32 menu_license_award_draw_carried(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity, sint32 group, uint32 phase)
{
    static const char *const titles[] = {race_strings.license_b, race_strings.license_a, race_strings.license_ia};
    static const sint8 styles[3][2] = {
        {0, 3},
        {6, 3},
        {2, 3},
    };
    const char *text;
    sint32 centered;
    FUNCTION_MARKER(0x80038A98, "GTMAIN.EXE");
    if ((uint32)group >= 3 || license_panel.group >= 3)
        game_failure("license title", group);
    text = titles[group];
    if (phase >= 31)
    {
        text_flags_set(3);
        text_font(0);
        centered = x - ((uint32)(font_string_width_measure(3, text) >> 1) - 160);
        menu_end_title_transition_draw(ordering, centered, (uint32)y + 64, text, styles[((sint8)license_panel.group)][license_panel.toggle], intensity);
    }
    if (license_panel.award_phase >= 90)
    {
        text_flags_set(2);
        race_text_color_set(menu_pulse_color_calculate(intensity >> 1));
        centered = x - ((uint32)(font_string_width_measure(2, race_strings.press_button) >> 1) - 160);
        font_string_draw(ordering, centered, (uint32)y + 204, race_strings.press_button);
    }
    if ((sint8)license_panel.award == 1)
        menu_pose_model_draw(&reveal_pose, ordering, (uint32)x + 160, (uint32)y + 120, 0x8000, &car_models[2], 9, 0x4018, 6, 0x7FD3, 0x122, 64, 64);
    return 0;
}

uint32 menu_event_options_tick(void)
{
    uint32 buttons, value;
    RACE_PAGE *descriptor;
    sint32 selected, limit;
    FUNCTION_MARKER(0x80038D14, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    menu_caption_enable();
    selected = menu_selector_input(&race_selectors.events, &race_menu_pads[0]);
    switch (selected)
    {
        case -2:
        case 5:
            menu_sound(selected == -2 ? 2 : 4);
            license_panel.result = (uint8)255;
            descriptor = &race_pages.exit_delay;
            break;
        case -1:
            if (race_selectors.events.selected != 2)
                return 0;
            buttons = race_menu_pads[0].pressed;
            buttons |= race_menu_pads[0].repeated;
            if (buttons & 0x80)
            {
                menu_sound(0);
                value = license_panel.selected - 1;
                license_panel.selected = (uint8)value;
                if ((sint8)value < 0)
                {
                    license_panel.selected = (uint8)(license_panel.unlocked - 1);
                }
            }
            else if (buttons & 0x20)
            {
                menu_sound(0);
                value = license_panel.selected;
                limit = (sint8)license_panel.unlocked;
                ++value;
                license_panel.selected = (uint8)value;
                if ((sint8)value >= limit)
                    license_panel.selected = (uint8)0;
            }
            return 0;
        case 3:
            menu_sound(4);
            menu_sound(race_replay_save() > 0 ? 5 : 6);
            return 0;
        case 4:
            menu_sound(4);
            descriptor = &race_pages.event_results;
            break;
        default:
            menu_sound(4);
            license_panel.result = (uint8)selected;
            if (selected == 2)
            {
                if ((uint32)race_status.launch.race == ((sint8)license_panel.selected))
                    license_panel.result = (uint8)1;
                race_status.launch.race = license_panel.selected;
            }
            descriptor = &race_pages.exit_delay;
            break;
    }
    menu_push(descriptor);
    return 3;
}

uint32 menu_event_options_initialize(void)
{
    sint32 count, selected;
    FUNCTION_MARKER(0x80039468, "GTMAIN.EXE");
    tim_upload((const uint8 *)license_texture, sizeof(license_texture), 0x01000250, -1, 0x01000240, -1, 1);
    count = license_test_count_get();
    license_panel.count = (uint8)count;
    if (!license_final_unlocked())
        --count;
    selected = (sint8)license_panel.test;
    license_panel.unlocked = (uint8)count;
    ++selected;
    if (selected >= count)
        selected = count - 1;
    license_panel.selected = (uint8)selected;
    menu_selector_reset(&race_selectors.events);
    if (!(sint8)license_panel.medal)
        menu_list_select(&race_selectors.events, 1);
    menu_asset_release();
    menu_asset_activate(22);
    return 0;
}

uint32 menu_asset_release(void)
{
    FUNCTION_MARKER(0x8003A2DC, "GTMAIN.EXE");
    menu_effects.asset_active = 0;
    return gt_xa_stop(&race_stream);
}

uint32 menu_event_results_tick(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x80039544, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    menu_caption_enable();
    menu_parameter_selector_input(&race_list, &race_menu_pads[0]);
    selected = menu_selector_input(&race_selectors.records, &race_menu_pads[0]);
    menu_selector_layout(&race_selectors.records);
    if (selected == -1)
        return 0;
    menu_sound(selected == -2 ? 2 : 4);
    return 1;
}

uint32 menu_event_results_column_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, const MENU_LAYOUT_ROWS *list, const DRIVER_TIME *resources)
{
    const LICENSE_LESSON *names;
    const char *text;
    char buffer[48];
    uint32 result, row, brightness;
    uint32 arguments[1];
    sint32 half;
    sint32 width;
    sint32 selected;
    uint32 row_y;
    sint32 icon;
    FUNCTION_MARKER(0x800395EC, "GTMAIN.EXE");
    names = license_names();
    text_font(2);
    half = intensity >> 1;
    race_text_color_set(menu_palette_color_get(3, half));
    text_flags_set(2);
    if ((uint32)selection >= 8)
        game_failure("license session", selection);
    arguments[0] = (uint32)selection + 1;
    snprintf(buffer, sizeof(buffer), race_strings.session, (sint32)arguments[0]);
    width = race_menu_text_width_measure(2, buffer, 0);
    font_string_draw(ordering, (uint32)x - (width >> 1), (uint32)y + 48, buffer);
    text = names[selection].title;
    width = menu_caption_width_measure(text);
    race_text_color_set(menu_palette_color_get(6, half));
    text = names[selection].title;
    result = menu_caption_plain_draw(ordering, (uint32)x - (width >> 1), (uint32)y + 63, text);
    row = 0;
    selected = list->selected[0];
    while (selected >= 0)
    {
        icon = 3 - selected;
        row_y = list->y[row];
        brightness = list->brightness[row];
        if (icon <= 0)
            icon = 1;
        menu_sprite_draw(&license_icons[icon], ordering, (uint32)x - 107, row_y + 6, brightness);
        if (selected >= 8 || row >= 24)
            game_failure("license row", selected);
        const DRIVER_TIME *entry = &resources[selected];
        result = menu_option_entry_draw(ordering, selected, 8, (uint32)x - 122, row_y - 5, brightness, entry->name, entry->time, -1, 1, 0);
        if (++row >= 24)
            game_failure("ranking sentinel", row);
        selected = list->selected[row];
    }
    return result;
}

uint32 menu_event_results_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    LIST_TRANSITION record;
    MENU_LAYOUT_ROWS list;
    uint32 color;
    sint32 selected;
    sint16 corners[4];
    FUNCTION_MARKER(0x800397C8, "GTMAIN.EXE");
    menu_item_transition_draw(&record, ordering, &race_list, (uint32)x + 160, (uint32)y + 56, intensity, 1);
    selected = record.previous;
    if (selected >= 0)
    {
        menu_descriptor_draw(ordering, &race_selectors.records, record.previous_x, (uint32)y + 100, record.previous_intensity, &list);
        menu_event_results_column_draw(ordering, record.previous_x, y, record.previous_intensity, selected, &list, license_panel.results[selected]);
    }
    selected = record.selected;
    menu_descriptor_draw(ordering, &race_selectors.records, record.x, (uint32)y + 100, record.intensity, &list);
    menu_event_results_column_draw(ordering, record.x, y, record.intensity, selected, &list, license_panel.results[selected]);
    corners[0] = (sint16)x;
    corners[1] = (sint16)((uint32)y + 48);
    corners[2] = (sint16)((uint32)x + 319);
    corners[3] = (sint16)((uint32)y + 81);
    color = menu_palette_color_get(20, intensity >> 2);
    packet_rectangle_draw(ordering, corners, color);
    menu_gradient_draw(ordering + 16000, x, y, 320, 240, intensity, 0, 32, 64, 32, 16, 16);
    return 0;
}

uint32 menu_event_results_initialize(void)
{
    sint32 group, selected;
    uint32 index;
    FUNCTION_MARKER(0x800399CC, "GTMAIN.EXE");
    group = (sint8)license_panel.group;
    selected = (sint8)license_panel.test;
    if ((uint32)group >= 3)
        game_failure("license group", group);
    license_panel.results = race_status.profile.results.license[group];
    for (index = 0; index < 8; ++index)
    {
        race_list.items[index].flags = 3;
    }
    menu_parameter_selector_reset(&race_list);
    race_list.count = 8;
    if ((uint32)selected >= 8)
        game_failure("race list index", selected);
    race_list.selected = selected;
    race_list.previous = selected;
    race_selectors.records.height = 18;
    race_selectors.records.spacing = 8;
    race_selectors.records.count = 8;
    menu_selector_reset(&race_selectors.records);
    return 0;
}

uint32 resource_entry_decode(const ARCHIVE_TABLE *resource, uint32 index, void *destination, uint32 capacity)
{
    FUNCTION_MARKER(0x800711D0, "GTMAIN.EXE");
    ARCHIVE_SECTION section = archive_section(resource, index);
    if (!section.size || section.size > capacity || section.compressed_size > 13727 || section.offset < 376)
        game_failure("pit section size", index);
    uint32 bytes = section.compressed_size + 4;
    uint8 *packed = temp_acquire(bytes);
    memcpy(packed, resource->data + (section.offset - 16), section.compressed_size);
    memset(packed + section.compressed_size, 0, 4);
    lz_decode(destination, capacity, packed, bytes, section.size);
    temp_release(packed);
    return section.size;
}

/* GTMAIN.EXE 8006BD84 */
/* GTOS.EXE 8002ED38 */
sint32 settings_range_index(sint32 minimum, sint32 maximum, sint32 value, sint32 count)
{
    sint32 span, numerator, index;
    span = maximum - (uint32)minimum;
    if (!span)
        return 0;
    numerator = (value - (uint32)minimum) * ((uint32)count - 1);
    if (span == -1 && numerator == -2147483647 - 1)
        arithmetic_failure(6);
    index = numerator / span;
    if (index < 0)
        index = 0;
    if (index >= count)
        return (uint32)count - 1;
    return index;
}

/* GTMAIN.EXE 80071640 */
/* GTOS.EXE 8002BF90 */
uint32 text_character_encode(uint16 character)
{
    uint32 high, low, encoded;
    if (character == 0x2D7F)
        return 0x877F;
    high = character >> 8;
    low = character & 255;
    encoded = (high + 33) << 7 ^ 0xA000;
    if (high & 1)
        encoded = encoded - (low < 96) + 32;
    else
        encoded -= 2;
    return (uint16)(encoded + low);
}

uint32 playlist_shuffle(uint8 *output, sint32 count)
{
    uint32 seed = frame_random_next();
    uint32 result = seed, candidate, index = 0, previous;

    if (count > 0)
    {
        while ((sint32)index < count)
        {
            candidate = random_step(&seed) % count;
            for (previous = 0; previous < index; ++previous)
            {
                if (output[previous] == candidate)
                    break;
            }
            if (previous != index)
                continue;
            output[index] = (uint8)candidate;
            ++index;
        }
        result = 0;
    }
    return result;
}

uint32 race_playlist_shuffle(uint8 *output, sint32 count)
{
    FUNCTION_MARKER(0x8007917C, "GTMAIN.EXE");
    return playlist_shuffle(output, count);
}
