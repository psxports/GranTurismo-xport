#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_runtime.h"
#include "game_state.h"
#include "pit_menu.h"
#include "archive.h"
#include "race_transitions.h"
#include "save.h"
#include "game_services.h"
#include "xport_trace.h"
#include "game_format.h"

uint32 pit_menu_textures_load(void)
{
    const char *path;
    uint32 palette_count = 0, entry = 0, index;
    PIT_SPRITE *descriptor;
    uint32 palette_row, clut, u, v, previous, level;
    static const uint8 localized_uv[4][5][2] = {
        {{0, 0},     {112, 0},  {0, 16},    {0, 32},  {144, 16} },
        {{144, 32},  {0, 48},   {112, 48},  {0, 64},  {144, 64} },
        {{0, 80},    {112, 80}, {0, 96},    {0, 112}, {144, 96} },
        {{144, 112}, {0, 128},  {112, 128}, {0, 144}, {144, 144}},
    };
    uint32 texture_x;
    sint32 texture_y;
    FUNCTION_MARKER(0x80039CA8, "GTMAIN.EXE");
    stream_mode_set(128);
    path = environment_value_get("pitmenu.file");
    uint8 *archive = malloc(42168);
    if (!archive || !sections_read_retry(path, archive, 42168))
        game_failure("pit archive", 42165);
    ARCHIVE_TABLE resource = {0};
    resource.file_size = 42165;
    memcpy(&resource.flags, archive + 12, 2);
    memcpy(&resource.entries, archive + 14, 2);
    if (resource.entries != 30 || !(resource.flags & 0x8000))
        game_failure("pit directory", resource.entries);
    resource.data = archive + 16;
    uint8 *image = temp_acquire(32832);
    uint32 bytes;
    for (index = 0; index < 17; ++index)
    {
        descriptor = &parts_menu.symbols[index];
        if (descriptor->page >= 16)
        {
            texture_x = (uint32)(descriptor->page - 16) << 6;
            texture_y = 256;
        }
        else
        {
            texture_x = (uint32)descriptor->page << 6;
            texture_y = 0;
        }
        texture_x += descriptor->u / 4;
        texture_y += (uint32)descriptor->v;
        if (descriptor->palette)
        {
            palette_row = palette_count;
            clut = palette_count << 6 | 32;
            ++palette_count;
        }
        else
        {
            palette_row = 23;
            clut = 32;
        }
        descriptor->uv = descriptor->u | (uint32)descriptor->v << 8 | clut << 16;
        tim_upload(image, resource_entry_decode(&resource, entry++, image, 32832), palette_row << 16 | 0x200, -1, texture_x | (uint32)texture_y << 16, -1, 0);
    }
    palette_row = palette_count;
    clut = palette_count << 6 | 32;
    ++palette_count;
    tim_upload(image, resource_entry_decode(&resource, entry++, image, 32832), palette_row << 16 | 0x200, -1, 0x214, -1, 0);
    for (index = 0; index < 11; ++index)
    {
        descriptor = &parts_menu.digits[index];
        descriptor->uv = descriptor->u | (uint32)descriptor->v << 8 | clut << 16;
    }
    tim_upload(image, resource_entry_decode(&resource, entry, image, 32832), palette_count << 16 | 0x200, 0x00070010, 0x00380218, -1, 0);
    for (index = 0; index < 5; ++index)
    {
        descriptor = &parts_menu.categories[index * 2];
        descriptor->uv = descriptor->u | (uint32)descriptor->v << 8 | ((palette_count + index) << 6 | 32) << 16;
        ++descriptor;
        descriptor->uv = descriptor->u | (uint32)descriptor->v << 8 | ((palette_count + 5) << 6 | 32) << 16;
    }
    tim_upload(image, resource_entry_decode(&resource, ++entry, image, 32832), 0x01F001C0, -1, 0x010001C0, -1, 0);
    tim_upload(image, resource_entry_decode(&resource, ++entry, image, 32832), 0x01F00200, -1, 0x01000200, -1, 0);
    tim_upload(image, resource_entry_decode(&resource, ++entry, image, 32832), 0x01000240, -1, 0x01000240, -1, 0);
    ++entry;
    for (index = 0; index < 30; ++index)
    {
        descriptor = &parts_menu.diagrams[index];
        descriptor->uv = descriptor->u | (uint32)descriptor->v << 8 | ((uint32)(511 - descriptor->palette) << 6 | 36) << 16;
    }
    tim_upload(image, resource_entry_decode(&resource, entry, image, 32832), 0x00F00240, -1, 0x240, -1, 0);
    if (race_status.language >= 2)
    {
        for (index = 0; index < 5; ++index)
        {
            descriptor = &parts_menu.symbols[index];
            descriptor->page = 9;
            level = race_status.language;
            if (level >= 6)
                game_failure("pit language", level);
            descriptor->u = localized_uv[level - 2][index][0];
            v = localized_uv[level - 2][index][1];
            previous = descriptor->uv;
            u = descriptor->u;
            descriptor->v = v;
            descriptor->uv = previous & 0xFFFF0000 | u | v << 8;
        }
    }
    level = race_status.language;
    temp_release(image);
    if (level >= 6)
        game_failure("pit language", level);
    bytes = resource_entry_decode(&resource, level + 24, &pit_strings, sizeof(pit_strings));
    if (bytes != sizeof(pit_strings))
        game_failure("pit language size", bytes);
    free(archive);
    return bytes;
}

sint32 pit_menu_run(sint32 state)
{
    sint32 result;
    FUNCTION_MARKER(0x8003A1A0, "GTMAIN.EXE");
    printf("pit menu in\n");
    parts_menu.result = state;
    race_effect_target(state == 2 ? &race_pages.settings : &race_pages.pit);
    menu_panel_special_bind(&race_pages.begin);
    pit_menu_textures_load();
    music_sector_init();
    stream_stop_wait(1);
    menu_frame_run();
    stream_stop_wait(1);
    result = (sint8)parts_menu.result;
    printf("pit out stat = %d\n", result);
    return (sint8)parts_menu.result;
}

/* GTMAIN.EXE 80044A48 */
uint32 menu_settings_rows_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity)
{
    sint32 row, offset = 48;
    for (row = 0; row < 6; ++row)
    {
        sint32 entry = row;
        if (parts_menu.result)
        {
            entry = 0;
            do
            {
                if (race_roster.cars[entry].grid_pos == (uint32)row)
                    break;
                ++entry;
            } while (entry < 6);
        }
        menu_settings_row_draw(ordering, x + 32u, y + (uint32)offset, intensity >> 1, entry, row);
        offset += 26;
    }
    return 0;
}

static void selection_centered_text(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity)
{
    parts_caption_draw(ordering, text, x, y, intensity);
}

static PIT_DROPDOWN *selection_descriptor(sint32 category)
{
    return parts_category_descriptor(category);
}

/* GTMAIN.EXE 80045128 */
uint32 pit_adjustments_draw(uint8 *ordering, sint32 x, sint32 y, sint32 selection_style, sint32 intensity)
{
    sint32 half = intensity >> 1, category, index;
    const char *name;
    PIT_DROPDOWN *descriptor;
    FUNCTION_MARKER(0x80045128, "GTMAIN.EXE");
    text_flags_set(1);
    text_font(0);
    race_text_color_set(menu_palette_color_get(7, half));
    const char *model = resource_name_get(((sint16)race_session.players[0].car_id));
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x + 24u, y + 40u, model, 0, 0);
    category = parts_menu.adjust.selected;
    race_text_color_set(menu_gray((uint8)half));
    text_flags_set(2);
    text_font(2);
    menu_category_draw(ordering, &parts_menu.adjust, x + 32u, y + 56u, selection_style, intensity, ((sint8)parts_menu.phase) == 0);
    descriptor = selection_descriptor(category);
    menu_dropdown_draw(ordering, descriptor, x + 64u, y + 56u, selection_style, intensity, ((sint8)parts_menu.phase));
    if (parts_menu.phase)
    {
        index = descriptor->selected;
        name = pit_adjustment(category, index)->current;
    }
    else
    {
        name = pit_strings.current_settings;
    }
    selection_centered_text(ordering, name, x, y, intensity);
    return 0;
}

static void machine_record_reset(PIT_CATEGORIES *record)
{
    menu_category_reset(record);
}

/* GTMAIN.EXE 800452D0 */
uint32 menu_machine_status_initialize(void)
{
    FUNCTION_MARKER(0x800452D0, "GTMAIN.EXE");
    printf("machine status init\n");
    machine_record_reset(&parts_menu.equip);
    machine_record_reset(&parts_menu.adjust);
    parts_menu.phase = 0;
    return 0;
}

/* GTMAIN.EXE 80045320 */
PIT_DROPDOWN *parts_dropdown(uint32 category)
{
    if (category >= 4)
        game_failure("parts group", category);
    return &parts_menu.equip.groups[category];
}

/* GTMAIN.EXE 80045338 */
uint32 parts_group_input(void)
{
    const PART_OPTION *option;
    PIT_DROPDOWN *item;
    sint32 selection, category;
    FUNCTION_MARKER(0x80045338, "GTMAIN.EXE");
    parts_all_names_update();
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    if (!(sint8)parts_menu.phase)
    {
        race_menu_flags_set(0);
        selection = menu_category_input(&parts_menu.equip, &race_menu_pads[0]);
        if (selection == -2)
        {
            menu_sound(2);
            return 1;
        }
        if (selection == -1)
        {
            if (race_menu_pads[0].pressed & 0x400)
                goto cancel;
            if (!(race_menu_pads[0].pressed & 0x20))
                return 0;
        }
        menu_sound(5);
        menu_dropdown_reset(parts_dropdown(parts_menu.equip.selected));
        parts_menu.phase = 1;
        return 0;
    }
    race_menu_flags_set(1);
    item = parts_dropdown(parts_menu.equip.selected);
    selection = menu_dropdown_input(item, &race_menu_pads[0]);
    if (selection == -2)
        goto back;
    if (selection == -1)
    {
        if (race_menu_pads[0].pressed & 0x400)
            goto cancel;
        if (!(race_menu_pads[0].pressed & 0x80))
            return 0;
        goto back;
    }
    category = parts_menu.equip.selected;
    if ((uint32)category >= 4 || (uint32)selection >= part_groups[category].count)
        game_failure("parts group selection", (uint32)selection);
    option = &part_groups[category].options[selection];
    race_pages.part.title = option->title;
    parts_menu.part_count = option->count;
    parts_menu.part_names = option->captions;
    parts_menu.option_mode = option->mode;
    race_selectors.parts.rows = race_selectors.parts_rows;
    memcpy(race_selectors.parts.rows, option->rows, sizeof(option->rows));
    parts_available_build(race_selectors.parts.rows, option->count, option->category);
    parts_menu.part_type = option->category;
    race_selectors.parts.count = option->count;
    race_selectors.parts.visible = option->count;
    menu_sound(4);
    menu_push(&race_pages.part);
    return 3;

cancel:
    menu_sound(1);
    menu_stack_replace(&race_pages.adjustments);
    parts_menu.phase = 0;
    return 5;

back:
    menu_sound(3);
    parts_menu.phase = 0;
    return 0;
}

uint32 parts_list_input(void)
{
    sint32 category;
    uint32 result = 0;
    sint32 pending, selected, limit;
    FUNCTION_MARKER(0x80045910, "GTMAIN.EXE");
    menu_stream_check();
    pending = parts_menu.pending;
    if (pending >= 0)
    {
        if (pending >= parts_menu.preview_count || pending >= parts_menu.item_count)
            game_failure("parts preview index", (uint32)pending);
        if (parts_menu.preview_enabled[pending])
        {
            CAR_SETUP snapshot = race_roster.setup[0];
            part_install(parts_menu.part_type, parts_menu.items[pending]);
            menu_parts_parameters_apply(parts_menu.part_type);
            player_configuration_build();
            GEAR_SUMMARY gears;
            ENGINE_SUMMARY *detail = &parts_menu.previews[pending];
            race_specification_summary(&race_roster.specs[0], &gears, detail);
            menu_selection_peak_update(&parts_menu.peaks, &gears, detail);
            race_roster.setup[0] = snapshot;
            player_configuration_build();
        }
        limit = parts_menu.preview_count;
        ++pending;
        if (pending >= limit)
            pending = -1;
        parts_menu.pending = (sint16)pending;
    }
    if (race_navigation.enabled)
    {
        race_menu_flags_set(1);
        selected = menu_selector_input(&race_selectors.parts, &race_menu_pads[0]);
        if (selected == -2)
        {
            menu_sound(2);
            result = 1;
        }
        else if (selected != -1)
        {
            category = parts_menu.part_type;
            if ((uint32)selected >= parts_menu.item_count)
                game_failure("parts selection", (uint32)selected);
            part_install(category, parts_menu.items[selected]);
            menu_parts_parameters_apply(parts_menu.part_type);
            player_configuration_build();
            menu_sound(4);
            result = 1;
        }
    }
    return result;
}

uint32 menu_settings_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, sint32 row)
{
    CAR_SPECIFICATION *descriptor;
    const char *resource;
    static const char *const drives[] = {race_strings.fr, race_strings.ff, race_strings.four_wd, race_strings.mr, race_strings.rr};
    const char *label;
    char text[56];
    uint32 kind, color;
    uint32 arguments[1], product;
    sint32 palette, length, number, alternate;
    sint16 corners[4];
    GEAR_SUMMARY gears;
    ENGINE_SUMMARY engine;
    FUNCTION_MARKER(0x800446DC, "GTMAIN.EXE");
    if ((uint32)entry >= ROSTER_CAPACITY)
        game_failure("race standings entry", (uint32)entry);
    descriptor = &race_roster.specs[entry];
    resource = resource_name_get(race_roster.cars[entry].id);
    kind = descriptor->drivetrain;
    if (kind >= 5)
        game_failure("drivetrain", kind);
    label = drives[kind];
    corners[0] = (sint16)((uint32)x + 24);
    corners[1] = (sint16)((uint32)y + 25);
    corners[2] = (sint16)((uint32)x + 343);
    corners[3] = (sint16)((uint32)y + 25);
    color = menu_palette_color_get(5, (uint32)intensity << 1);
    packet_outline_draw(ordering, corners, color | 0x02000000);
    text_flags_set(2);
    alternate = (sint8)parts_menu.result;
    text[0] = (char)((uint32)row + 49);
    text[1] = '.';
    text[2] = 0;
    palette = 6;
    if (alternate)
    {
        palette = place_colors[(row < 4 ? row : 3)][(uint32)(race_navigation.blink_frame & 3)];
    }
    race_text_color_set(menu_palette_color_get(palette, intensity));
    menu_text_cells_draw(ordering, x, (uint32)y + 4, text, 8, 1);
    race_text_color_set(menu_gray(intensity));
    if (!entry)
        race_text_color_set(menu_palette_color_get(7, intensity));
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 24, (uint32)y - 1, resource, 0, 0);
    arguments[0] = race_roster.points[entry];
    snprintf(text, sizeof(text), race_strings.pts, (sint32)arguments[0]);
    length = (sint32)strlen(text);
    menu_text_cells_draw(ordering, x - ((uint32)length * 8 - 266), (uint32)y + 4, text, 8, 2);
    text_flags_set(1);
    race_text_color_set(menu_palette_color_get(0, intensity));
    menu_text_cells_draw(ordering, (uint32)x + 32, (uint32)y + 16, label, 8, 1);
    number = race_specification_summary(descriptor, &gears, &engine);
    menu_number_scale(text, number, race_strings.hp);
    menu_text_cells_draw(ordering, (uint32)x + 88, (uint32)y + 16, text, 8, 1);
    number = descriptor->mass;
    if (!race_status.language)
    {
        product = (uint32)number * 22046;
        number = ((sint32)((uint64)((sint64)(sint32)product * 0x68DB8BAD) >> 32) >> 12) - ((sint32)product >> 31);
    }
    menu_number_scale(text, number, race_strings.lb);
    return menu_text_cells_draw(ordering, (uint32)x + 152, (uint32)y + 16, text, 8, 1);
}

/* GTMAIN.EXE 800440F4 */
uint32 pit_actions_input(void)
{
    sint32 choice, mode;
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    race_menu_flags_set(1);
    mode = (sint8)parts_menu.phase;
    switch (mode)
    {
        case 1:
            choice = race_choice_input(&race_choices.start, &race_menu_pads[0]);
            if (choice == -2)
                goto back;
            if (choice == -1)
                return 0;
            if (choice)
                goto dismiss;
            menu_sound(5);
            choice_enter_left(&race_choices.transmission);
            parts_menu.phase = 2;
            return 0;
        case 2:
        case 3:
            choice = race_choice_input(&race_choices.transmission, &race_menu_pads[0]);
            if (choice == -2)
                goto back;
            if (choice == -1)
                return 0;
            menu_sound(4);
            pit_transmission_select(choice);
            if (((sint8)parts_menu.phase) == 2)
            {
                parts_menu.result = 1;
                menu_push(&race_pages.exit_delay);
                return 3;
            }
            parts_menu.result = 0;
            return 1;
        case 4:
            choice = race_choice_input(&race_choices.leave, &race_menu_pads[0]);
            if (choice == -2)
                goto back;
            if (choice == -1)
                return 0;
            if (choice)
                goto dismiss;
            parts_menu.result = 255;
            menu_sound(4);
            menu_push(&race_pages.exit_delay);
            return 3;
        default:
            choice = menu_selector_input(&race_selectors.pit, &race_menu_pads[0]);
            switch (choice)
            {
                case -2:
                case 4:
                    parts_menu.phase = 4;
                    menu_sound(5);
                    choice_enter_right(&race_choices.leave);
                    return 0;
                case 0:
                    parts_menu.phase = 1;
                    menu_sound(5);
                    choice_enter_right(&race_choices.start);
                    return 0;
                case 1:
                    menu_sound(5);
                    parts_menu.phase = 3;
                    choice_enter_left(&race_choices.transmission);
                    return 0;
                case 2:
                    menu_sound(4);
                    menu_push(&race_pages.settings);
                    return 3;
                case 3:
                    menu_sound(4);
                    menu_push(&race_pages.entrants);
                    return 3;
                default:
                    return 0;
            }
    }

back:
    menu_sound(3);
    parts_menu.phase = 0;
    return 0;

dismiss:
    parts_menu.phase = 0;
    menu_sound(5);
    return 0;
}

static void menu_selection_centered_text(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity)
{
    parts_caption_draw(ordering, text, x, y, intensity);
}

/* GTMAIN.EXE 80044394 */
uint32 pit_actions_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    sint32 mode;
    MENU_CHOICE *descriptor;
    menu_descriptor_draw(ordering, &race_selectors.pit, x + 74u, y + 80u, intensity, NULL);
    mode = (sint8)parts_menu.phase;
    if (mode >= 1 && mode <= 4)
    {
        descriptor = mode == 1 ? &race_choices.start : mode == 4 ? &race_choices.leave : &race_choices.transmission;
        menu_choice_transition_draw(ordering, descriptor, x + 160u, y + 192u, intensity, (mode == 4 ? 0 : 1), 0, 0);
    }
    else
    {
        sint32 choice = race_selectors.pit.selected;
        const char *const help[] = {parts_menu.result ? pit_strings.race_action : pit_strings.qualify_action, pit_strings.test_run, pit_strings.settings_action, parts_menu.result ? pit_strings.check_grid : pit_strings.check_entries, parts_menu.result ? pit_strings.end_race : pit_strings.end_qualify};
        if ((uint32)choice >= 5)
            game_failure("pit choice", choice);
        menu_selection_centered_text(ordering, help[choice], x, y, intensity);
    }
    menu_vehicle_course_labels_draw(ordering, x, y, intensity);
    return 0;
}

static void settings_centered_text(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity)
{
    parts_caption_draw(ordering, text, x, y, intensity);
}

static void settings_overlay(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    parts_overlay_draw(ordering, x, y, intensity);
}

/* GTMAIN.EXE 80044C90 */
uint32 pit_settings_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    sint32 selection;
    static const char *const help[] = {pit_strings.adjust_action, pit_strings.change_action, pit_strings.save_action, pit_strings.load_action, pit_strings.exit_settings};
    menu_descriptor_draw(ordering, &race_selectors.settings, x + 74u, y + 80u, intensity, NULL);
    selection = race_selectors.settings.selected;
    if ((uint32)selection >= 5)
        game_failure("settings choice", selection);
    settings_centered_text(ordering, help[selection], x, y, intensity);
    menu_vehicle_course_labels_draw(ordering, x, y, intensity);
    settings_overlay(ordering, x, y, intensity);
    return 0;
}

/* GTMAIN.EXE 80044D50 */
uint32 menu_settings_initialize(void)
{
    sint32 mode;
    parts_menu.rebuild_player = 0;
    parts_settings_bind();
    menu_selector_reset(&race_selectors.settings);
    mode = (sint8)parts_menu.result;
    race_selectors.settings.rows[4].text = race_strings.go_back;
    if (mode == 2)
    {
        race_selectors.settings.rows[4].text = race_strings.start;
        race_selectors.settings.selected = 4;
        menu_state_capture(&race_selectors.settings);
        menu_asset_activate(16);
        menu_settings_masks_update();
    }
    printf("setting page.\n");
    return 0;
}

static void dropdown_corners(sint16 corners[4], uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    corners[0] = (sint16)x0;
    corners[1] = (sint16)y0;
    corners[2] = (sint16)x1;
    corners[3] = (sint16)y1;
}

/* GTMAIN.EXE 8006C058 */
/* GTOS.EXE 8002F00C */
uint32 parts_record_matches_car(uint32 car, uint32 category, uint32 selection)
{
    static const uint8 offsets[39] = {0, 35, 0, 128, 64, 9, 128, 0, 0, 0, 0, 0, 0, 0, 0, 16, 4, 10, 6, 16, 16, 16, 4, 50, 16, 2, 16, 16, 16, 4, 14, 4, 4, 54, 4, 26, 0, 0, 0};
    const PART_SECTION *table = parts_table(category);
    sint16 owner;
    if (offsets[category] + 2u > table->stride)
        game_failure("part owner", category);
    memcpy(&owner, part_record(table, selection) + offsets[category], 2);
    return car == (uint32)owner;
}

/* GTMAIN.EXE 8006C12C */
/* GTOS.EXE 8002F0E0 */
const uint8 *parts_inventory_flags_get(uint32 category, const CAREER *career)
{
    static const uint16 offsets[39] = {495, 495, 330, 495, 495, 495, 165, 132, 165, 495, 495, 495, 1540, 660, 0, 0, 21, 42, 63, 125, 146, 167, 188, 250, 312, 354, 416, 478, 540, 561, 578, 599, 661, 723, 785, 978, 0, 0, 6};
    if (category >= 39 || offsets[category] >= sizeof(career->inventory) || (parts_count_get(category) + 7u) / 8u > sizeof(career->inventory) - offsets[category])
        game_failure("parts inventory", category);
    return career->inventory + offsets[category];
}

uint32 parts_available_build(VERTICAL_ROW *descriptors, sint32 count, uint32 category)
{
    FUNCTION_MARKER(0x8004AFCC, "GTMAIN.EXE");
    return parts_available_build_context(descriptors, count, category, &race_roster.setup[0]);
}

uint32 menu_category_draw(uint8 *ordering, PIT_CATEGORIES *selector, sint32 x, sint32 y, sint32 selection_style, sint32 intensity, uint32 active)
{
    sint32 selected, spacing, visible, total, row, end, timer, fade_in = -1, fade_out = -1;
    sint32 brightness, tile, width;
    uint32 color, row_y = y, page, packed;
    FUNCTION_MARKER(0x8004B2FC, "GTMAIN.EXE");
    selected = selector->selected;
    spacing = selector->spacing;
    color = menu_palette_color_get(2, intensity * (uint32)race_navigation.visible);
    if (selected && active & 1)
        packet_triangle_up(ordering, x, (uint32)y - 8, color);
    total = selector->count;
    visible = selector->count;
    if (visible < total - selected)
    {
        if (active)
            packet_triangle_down(ordering, x, y + spacing * (uint32)visible + 8, color);
    }
    else
        visible = total - selected;
    row = selected;
    packet_page_set(ordering, 544);
    end = selected + visible;
    if (selected != selector->previous)
    {
        selector->motion = (sint8)(selector->previous < selected ? 3 : 4);
        selector->timer = (sint8)8;
    }
    if (selector->motion)
    {
        timer = selector->timer - 1;
        selector->timer = (sint8)timer;
        timer = (sint8)timer;
        if (timer <= 0)
        {
            selector->motion = (sint8)0;
            selector->timer = (sint8)0;
        }
        else
        {
            if (selector->motion == 3)
            {
                row_y -= (uint32)(spacing * (8 - timer) / 8);
                --row;
                fade_in = row;
                fade_out = row + selector->count;
            }
            else if (selector->motion == 4)
            {
                row_y -= (uint32)(spacing * timer / 8);
                total = selector->count;
                ++end;
                if (total < end)
                    end = total;
                fade_out = row;
                fade_in = row + selector->count;
            }
        }
    }
    if (row < 0 || end > selector->count)
        game_failure("pit category range", row);
    while (row < end)
    {
        brightness = intensity >> 1;
        if (selector->motion)
        {
            if (row == fade_in)
                brightness = selector->timer * 16;
            else if (row == fade_out)
                brightness = 128 - selector->timer * 16;
        }
        if (row == selected)
        {
            if (active)
                brightness = menu_pulse_component(0, brightness);
            tile = selector->icons[row].active;
        }
        else
            tile = selector->icons[row].inactive;
        color = brightness & 255;
        color |= color << 8 | color << 16 | 0x01000000;
        packed = row_y << 16;
        width = selector->icons[row].width;
        ++row;
        row_y += spacing;
        const PIT_SPRITE *sprite = &parts_menu.categories[tile];
        packed |= (uint16)(x - (uint32)((sint8)width >> 1));
        packet_sprite_draw(ordering, packed, sprite->uv, sprite->dimensions, color);
        page = sprite->page;
        page = (uint16)((uint32)(sint8)(page | 0x20) | 0x200);
        packet_page_set(ordering, page);
    }
    return 0;
}

uint32 menu_dropdown_row_style(uint32 flags, sint32 intensity)
{
    uint32 color;
    FUNCTION_MARKER(0x8004B778, "GTMAIN.EXE");
    text_flags_set(1);
    color = menu_gray((flags & 0x40 ? intensity >> 2 : flags & 0x20 ? intensity >> 1 : intensity));
    return race_text_color_set(color);
}

uint32 menu_dropdown_pair_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border, sint32 intensity)
{
    sint16 corners[4];
    const char *text;
    sint32 half = intensity >> 1;
    FUNCTION_MARKER(0x8004B7E0, "GTMAIN.EXE");
    text_flags_set(1);
    text = record->title;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 3, (uint32)y + 4, text, 0, 0);
    dropdown_corners(corners, x, y, (uint32)x + 112, (uint32)y + 17);
    text_flags_set(2);
    race_text_color_set(menu_gray(half));
    menu_decimal_draw(ordering + 4, (uint32)x + 148, y, record->values[0], record->precision, record->suffix, half, 2);
    menu_decimal_draw(ordering + 4, (uint32)x + 212, y, record->values[1], record->precision, record->suffix, half, 2);
    packet_outline_draw(ordering, corners, border);
    dropdown_corners(corners, (uint32)x + 112, y, (uint32)x + 176, (uint32)y + 17);
    packet_outline_draw(ordering, corners, border);
    dropdown_corners(corners, (uint32)x + 176, y, (uint32)x + 239, (uint32)y + 17);
    packet_outline_draw(ordering, corners, border);
    return 17;
}

uint32 menu_dropdown_number_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border, sint32 intensity)
{
    sint16 corners[4];
    const char *text;
    sint32 half = intensity >> 1;
    FUNCTION_MARKER(0x8004B9B4, "GTMAIN.EXE");
    text = record->title;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 2, (uint32)y + 4, text, 0, 0);
    text_flags_set(2);
    race_text_color_set(menu_gray(half));
    menu_decimal_draw(ordering + 4, (uint32)x + 200, y, record->values[0], record->precision, record->suffix, half, 2);
    dropdown_corners(corners, x, y, (uint32)x + 112, (uint32)y + 16);
    packet_outline_draw(ordering, corners, border);
    dropdown_corners(corners, (uint32)x + 112, y, (uint32)x + 239, (uint32)y + 16);
    packet_outline_draw(ordering, corners, border);
    return 16;
}

uint32 menu_dropdown_list_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border, sint32 intensity)
{
    sint16 corners[4];
    const char *text;
    uint32 row_y = (uint32)y + 2, height;
    sint32 count, index, half = intensity >> 1;
    FUNCTION_MARKER(0x8004BAF4, "GTMAIN.EXE");
    count = record->count;
    text = record->title;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 2, (uint32)y + 4, text, 0, 0);
    race_text_color_set(menu_gray(half));
    for (index = 0; index < count; ++index)
    {
        text = record->labels[index];
        if (race_navigation.caption == 1)
            font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 120, row_y + 2, text, 0, 0);
        menu_decimal_draw(ordering, (uint32)x + 168, row_y, record->values[index], 3, 0, half, 1);
        row_y += 8;
    }
    height = (uint32)count * 8 + 4;
    dropdown_corners(corners, x, y, (uint32)x + 112, y + height);
    packet_outline_draw(ordering, corners, border);
    dropdown_corners(corners, (uint32)x + 112, y, (uint32)x + 239, y + height);
    packet_outline_draw(ordering, corners, border);
    return height;
}

uint32 menu_dropdown_text_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border)
{
    sint16 corners[4];
    const char *text;
    sint32 width;
    FUNCTION_MARKER(0x8004BC84, "GTMAIN.EXE");
    text_flags_set(1);
    text = record->title;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 2, (uint32)y + 4, text, 0, 0);
    text_flags_set(2);
    text = record->text;
    width = font_string_width_measure(2, text) - (uint32)strlen(text);
    text = record->text;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering + 4), x - (uint32)(width >> 1) + 176, y, text, 0, 0);
    dropdown_corners(corners, x, y, (uint32)x + 112, (uint32)y + 17);
    packet_outline_draw(ordering, corners, border);
    dropdown_corners(corners, (uint32)x + 112, y, (uint32)x + 239, (uint32)y + 17);
    packet_outline_draw(ordering, corners, border);
    return 17;
}

uint32 menu_dropdown_draw(uint8 *ordering, const PIT_DROPDOWN *selector, sint32 x, sint32 y, sint32 selection_style, sint32 intensity, uint32 active)
{
    sint16 corners[4];
    const PIT_ROW *payload;
    const char *text;
    uint32 background;
    uint32 color;
    uint32 width;
    uint32 offset = 8;
    uint32 height;
    sint32 row_y;
    uint32 pulse, bottom;
    sint32 count, selected, index, half = intensity >> 1, flags, left;
    FUNCTION_MARKER(0x8004BDB0, "GTMAIN.EXE");
    count = selector->count;
    selected = selector->selected;
    background = menu_gray(intensity >> 2);
    text_flags_set(1);
    text_font(0);
    race_text_color_set(menu_gray(half));
    text = selector->front;
    width = font_string_width_measure(1, text) - (uint32)strlen(text);
    left = x + (uint32)((sint32)(64 - width) >> 1) + 112;
    text = selector->front;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), left, y, text, 0, 0);
    text = selector->rear;
    width = font_string_width_measure(1, text) - (uint32)strlen(text);
    left = x + (uint32)((sint32)(64 - width) >> 1) + 176;
    text = selector->rear;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), left, y, text, 0, 0);
    dropdown_corners(corners, (uint32)x + 112, y, (uint32)x + 239, (uint32)y + 7);
    packet_rectangle_draw(ordering, corners, background);
    for (index = 0; index < count; ++index)
    {
        flags = (sint8)selector->rows[index].flags;
        menu_dropdown_row_style(flags, half);
        row_y = y + (uint32)(sint16)offset;
        height = 0;
        if ((flags & 31) <= 3)
        {
            payload = &selector->rows[index];
            switch (flags & 31)
            {
                case 0:
                    height = menu_dropdown_pair_row(ordering, payload, x, row_y, background, intensity);
                    break;
                case 1:
                    height = menu_dropdown_number_row(ordering, payload, x, row_y, background, intensity);
                    break;
                case 2:
                    height = menu_dropdown_list_row(ordering, payload, x, row_y, background, intensity);
                    break;
                case 3:
                    height = menu_dropdown_text_row(ordering, payload, x, row_y, background);
                    break;
            }
        }
        if (index == selected && active & 1)
        {
            pulse = menu_pulse_component(0, half);
            color = (selector->color[0] * pulse) >> 8 & 255 | selector->color[1] * pulse & 0xFF00 | ((selector->color[2] * pulse) >> 8 & 255) << 16;
            dropdown_corners(corners, x, y + offset, (uint32)x + 111, y + offset + height - 1);
            packet_rectangle_draw(ordering, corners, color);
        }
        offset += height;
    }
    race_text_color_set((selector->color[0] * (uint32)half) >> 8 & 255 | selector->color[1] * (uint32)half & 0xFF00 | ((selector->color[2] * (uint32)half) >> 8 & 255) << 16);
    text_flags_set(1);
    text = selector->title;
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x, (uint32)y - 5, text, 0, 0);
    bottom = y + offset;
    dropdown_corners(corners, (uint32)x - 3, bottom, (uint32)x + 242, bottom + 2);
    packet_rectangle_draw(ordering, corners, background);
    dropdown_corners(corners, (uint32)x - 3, (uint32)y + 5, (uint32)x - 1, bottom + 2);
    packet_rectangle_draw(ordering, corners, background);
    dropdown_corners(corners, (uint32)x + 240, (uint32)y - 3, (uint32)x + 242, bottom + 2);
    packet_rectangle_draw(ordering, corners, background);
    dropdown_corners(corners, (uint32)x - 3, (uint32)y + 5, (uint32)x + 111, (uint32)y + 7);
    packet_rectangle_draw(ordering, corners, background);
    dropdown_corners(corners, (uint32)x + 109, (uint32)y - 3, (uint32)x + 242, (uint32)y - 1);
    packet_rectangle_draw(ordering, corners, background);
    dropdown_corners(corners, (uint32)x + 109, (uint32)y - 3, (uint32)x + 111, (uint32)y + 7);
    packet_rectangle_draw(ordering, corners, background);
    dropdown_corners(corners, x, (uint32)y + 8, (uint32)x + 239, bottom - 1);
    color = intensity >> 4 & 255;
    packet_rectangle_draw(ordering + 4, corners, color | color << 8 | color << 16);
    return gpu_packet_link((uintptr)packet_page_set(ordering + 4, 512));
}

sint32 pit_settings_input(void)
{
    sint32 selected, result;
    FUNCTION_MARKER(0x80044B28, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    if (parts_menu.rebuild_player)
    {
        player_configuration_build();
        parts_menu.rebuild_player = 0;
    }
    race_menu_flags_set(1);
    selected = menu_selector_input(&race_selectors.settings, &race_menu_pads[0]);
    switch (selected)
    {
        case -2:
        case 4:
            menu_sound(4);
            return 1;
        case 0:
            menu_sound(4);
            menu_push(&race_pages.adjustments);
            return 3;
        case 1:
            menu_sound(4);
            menu_push(&race_pages.parts);
            return 3;
        case 2:
        case 3:
            if (selected == 3)
                parts_menu.rebuild_player = 1;
            menu_sound(4);
            result = race_settings_execute(selected == 2);
            menu_sound(result > 0 ? 5 : 6);
            return 0;
        default:
            return 0;
    }
}

/* GTOS.EXE 80013BA0 */
/* descriptor callbacks have no semantic arguments */
uint32 arcade_action_run(PAGE_ACTION action)
{
    FUNCTION_MARKER(0x80013BA0, "GTOS.EXE");
    if (action.run_signed)
        return action.run_signed();
    return action.run();
}
