#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

typedef struct
{
    sint16 x, y;
    uint8 image, secondary;
} PIT_LAYER;

static const struct
{
    uint8 count;
    PIT_LAYER layers[6];
} adjustment_diagrams[] = {
    {4, {{8, 128, 4, 0}, {56, 128, 6, 1}, {128, 128, 8, 0}, {240, 120, 10, 1}}},
    {4, {{8, 128, 5, 0}, {56, 128, 7, 1}, {128, 128, 9, 0}, {240, 120, 11, 1}}},
    {6, {{112, 120, 24, 0}, {108, 172, 28, 0}, {132, 124, 27, 0}, {176, 120, 25, 1}, {196, 172, 29, 1}, {172, 124, 26, 1}}},
    {2, {{76, 96, 12, 0}, {192, 96, 13, 1}}},
    {0},
    {4, {{8, 144, 14, 0}, {56, 112, 15, 1}, {104, 144, 16, 0}, {264, 112, 17, 1}}},
    {0},
};

static const PIT_LAYER pit_overview[] = {
    {8,   158, 4,  0},
    {56,  158, 6,  0},
    {128, 158, 8,  0},
    {240, 150, 10, 0},
    {8,   150, 24, 0},
    {72,  150, 25, 0},
    {76,  48,  12, 0},
    {192, 48,  13, 0},
    {8,   174, 14, 0},
    {56,  142, 15, 0},
    {104, 174, 16, 0},
    {264, 142, 17, 0},
    {56,  48,  1,  0},
    {8,   142, 2,  0},
    {56,  142, 3,  0},
    {104, 142, 0,  0},
};

sint32 parts_field_input(PIT_SELECTOR *selector, const PAD_STATE *input)
{
    sint32 selection, minimum, maximum, value, decrease = 0, increase = 0;
    PIT_FIELD *field;
    uint32 pressed, held, combined, movement = 0;
    FUNCTION_MARKER(0x8004D820, "GTMAIN.EXE");
    selection = selector->selected;
    selector->previous = (sint8)selection;
    pressed = input->pressed;
    if (selection < 0 || selection >= selector->count)
        game_failure("pit selection", selection);
    field = &selector->fields[selection];
    if (pressed & 0x6000)
        return -3;
    if (pressed & 0x9000)
        return -2;
    minimum = field->minimum;
    maximum = field->maximum;
    value = field->value;
    if (maximum - minimum > 0)
    {
        race_menu_flags_set(2);
        held = input->held;
        combined = input->pressed | input->repeated;
        if (held & 0x400)
            decrease = held & 0x80 ? 10 : 1;
        else if (combined & 0x80)
            decrease = 1;
        value -= decrease;
        if (value < minimum)
            value = minimum;
        movement += decrease;
        if (held & 0x800)
            increase = held & 0x20 ? 10 : 1;
        else if (combined & 0x20)
            increase = 1;
        value += increase;
        if (maximum < value)
            value = maximum;
        movement += increase;
        field->value = (sint16)value;
    }
    if (!movement)
    {
        selection = selector->selected;
        selection = race_menu_selection(input->pressed | input->repeated, selection, selector->count, 0x10, 64, 0, 0);
        selector->selected = (sint8)selection;
    }
    return -1;
}

sint32 parts_settings_bind(void)
{
    FUNCTION_MARKER(0x80043970, "GTMAIN.EXE");
    return printf("car information address ok.\n");
}

uint32 parts_icon_draw(uint8 *ordering, uint16 x, sint32 y, uint32 icon, uint32 color)
{
    const PIT_SPRITE *record;
    FUNCTION_MARKER(0x800439C8, "GTMAIN.EXE");
    sint32 digit = icon;
    if (digit < -9 || digit > 10)
        game_failure("pit digit", icon);
    record = digit < 0 ? &parts_menu.symbols[17 + digit] : &parts_menu.digits[digit];
    return packet_sprite_draw(ordering, x | (uint32)y << 16, record->uv, record->dimensions, color);
}

uint32 parts_number_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 value, sint32 decimals, uint32 suffix)
{
    uint8 digits[16];
    uint32 color, component, position = x;
    sint32 last = 0, index, quotient;
    uint32 icon = 0, suffix_x;
    FUNCTION_MARKER(0x80043A10, "GTMAIN.EXE");
    component = intensity >> 1 & 255;
    color = component | component << 8 | component << 16 | 0x01000000;
    while (decimals < 0)
    {
        ++decimals;
        value = (uint32)value * 10;
    }
    do
    {
        quotient = value / 10;
        digits[last] = (uint8)(value - (uint32)quotient * 10);
        value = quotient;
        if (!value)
            break;
        ++last;
    } while (last < 16);
    suffix_x = position;
    switch (suffix)
    {
        case 1:
            icon = 12;
            break;
        case 2:
            icon = 13;
            suffix_x -= 2;
            break;
        case 3:
            icon = 14;
            suffix_x -= 2;
            break;
        case 4:
            icon = 15;
            break;
        case 5:
            icon = 16;
            break;
        default:
            break;
    }
    if (icon)
    {
        const PIT_SPRITE *record = &parts_menu.symbols[icon];
        position -= 10;
        packet_sprite_draw(ordering, (uint16)suffix_x | (uint32)y << 16, record->uv, record->dimensions, color);
    }
    for (index = 0; index <= last; ++index)
    {
        uint16 digit_x = (uint16)position;
        position -= 14;
        parts_icon_draw(ordering, digit_x, y, ((sint8)digits[index]), color);
        decimals = (uint32)decimals - 1;
        if (!decimals)
        {
            parts_icon_draw(ordering, (uint16)(position + 4), y, 10, color);
            position -= 6;
            if (index == last)
            {
                parts_icon_draw(ordering, (uint16)position, y, 0, color);
                position -= 14;
            }
        }
    }
    while (decimals > 0)
    {
        parts_icon_draw(ordering, (uint16)position, y, 0, color);
        --decimals;
        position -= 14;
        if (!decimals)
        {
            parts_icon_draw(ordering, (uint16)(position + 4), y, 10, color);
            position -= 6;
            parts_icon_draw(ordering, (uint16)position, y, 0, color);
            position -= 14;
        }
    }
    return gpu_packet_link((uintptr)packet_page_set(ordering, 552));
}

uint32 parts_caption_draw(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity)
{
    sint32 width;
    uint32 left, component;
    FUNCTION_MARKER(0x80043F34, "GTMAIN.EXE");
    width = font_string_width_measure(2, text) - (sint32)strlen(text);
    left = x - ((uint32)(width >> 1) - 160);
    text_flags_set(2);
    text_font(2);
    component = intensity >> 1 & 255;
    race_text_color_set(component | component << 8 | component << 16);
    return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), left, (uint32)y + 191, text, 0, 0);
}

uint32 parts_menu_initialize(void)
{
    uint32 flags, mode, category;
    FUNCTION_MARKER(0x800444EC, "GTMAIN.EXE");
    parts_menu.rebuild_player = 0;
    parts_menu.phase = 0;
    parts_settings_bind();
    menu_settings_masks_update();
    race_pages.entrants.title = pit_strings.grid;
    race_pages.pit.title = pit_strings.race;
    race_choices.start.title = race_strings.confirm_race;
    race_choices.leave.title = race_strings.exit_championship;
    race_selectors.pit.rows[0].text = race_strings.start_race;
    race_selectors.pit.rows[3].text = race_strings.starting_grid;
    if (!((sint8)parts_menu.result))
    {
        race_pages.pit.title = pit_strings.qualify;
        race_pages.entrants.title = pit_strings.entries;
        race_choices.start.title = race_strings.confirm_qualify;
        race_choices.leave.title = race_strings.skip_qualify;
        race_selectors.pit.rows[0].text = race_strings.start_qualify;
        race_selectors.pit.rows[3].text = race_strings.entry_list;
    }
    flags = race_selectors.pit.rows[2].flags;
    mode = race_status.launch.run_mode;
    category = race_status.launch.event;
    flags &= 0x3F;
    race_selectors.pit.rows[2].flags = flags;
    if (mode == 3 && category == 4)
        race_selectors.pit.rows[2].flags = flags | 0x40;
    menu_asset_activate(16);
    menu_selector_reset(&race_selectors.pit);
    return 0;
}

PIT_DROPDOWN *parts_category_descriptor(sint32 category)
{
    FUNCTION_MARKER(0x80044DEC, "GTMAIN.EXE");
    if ((uint32)category >= 3)
        game_failure("adjustment group", category);
    return &parts_menu.adjust.groups[category];
}

const PIT_ADJUSTMENT *pit_adjustment(sint32 category, sint32 selection)
{
    static const PIT_ADJUSTMENT adjustments[] = {
        {pit_strings.springs,    pit_strings.adjust_springs,    pit_strings.current_springs,    parts_menu.spring,     3,  2, {parts_spring_ranges_initialize, NULL},      {spring_values_apply, NULL}          },
        {pit_strings.height,     pit_strings.adjust_height,     pit_strings.current_height,     parts_menu.height,     3,  2, {parts_ride_height_ranges_initialize, NULL}, {height_values_apply, NULL}          },
        {pit_strings.damper,     pit_strings.adjust_damper,     pit_strings.current_damper,     parts_menu.damper,     3,  2, {parts_damper_ranges_initialize, NULL},      {damper_values_apply, NULL}          },
        {pit_strings.camber,     pit_strings.adjust_camber,     pit_strings.current_camber,     parts_menu.camber,     34, 2, {camber_ranges_initialize, NULL},            {parts_camber_apply, NULL}           },
        {pit_strings.stabilizer, pit_strings.adjust_stabilizer, pit_strings.current_stabilizer, parts_menu.stabilizer, 49, 2, {stabilizer_ranges_initialize, NULL},        {parts_stabilizer_levels_apply, NULL}},
        {pit_strings.brakes,     pit_strings.adjust_brakes,     pit_strings.current_balance,    parts_menu.brake,      19, 2, {brake_ranges_initialize, NULL},             {parts_brake_levels_apply, NULL}     },
        {pit_strings.turbo,      pit_strings.adjust_turbo,      pit_strings.current_turbo,      parts_menu.boost,      64, 1, {parts_turbo_range_initialize, NULL},        {parts_turbo_selection_apply, NULL}  },
        {pit_strings.gears,      pit_strings.adjust_gears,      pit_strings.current_gears,      parts_menu.gear,       96, 8, {parts_gear_ranges_initialize, NULL},        {parts_gear_values_apply, NULL}      },
        {pit_strings.downforce,  pit_strings.adjust_downforce,  pit_strings.current_aero,       parts_menu.downforce,  83, 2, {downforce_ranges_initialize, NULL},         {parts_clutch_values_apply, NULL}    },
    };
    static const uint8 start[] = {0, 6, 8, 9};
    if ((uint32)category >= 3 || (uint32)selection >= (uint32)(start[category + 1] - start[category]))
        game_failure("pit adjustment", selection);
    return &adjustments[start[category] + selection];
}

sint32 parts_menu_input(void)
{
    uint32 count;
    PIT_DROPDOWN *descriptor;
    sint32 selection, category;
    FUNCTION_MARKER(0x80044E04, "GTMAIN.EXE");
    parts_all_options_initialize();
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    if (!(sint8)parts_menu.phase)
    {
        race_menu_flags_set(0);
        selection = menu_category_input(&parts_menu.adjust, &race_menu_pads[0]);
        if (selection == -2)
        {
            menu_sound(2);
            return 1;
        }
        if (selection == -1)
        {
            if (race_menu_pads[0].pressed & 0x800)
                goto leave_menu;
            if (!(race_menu_pads[0].pressed & 0x20))
                return 0;
        }
        menu_sound(5);
        menu_dropdown_reset(parts_category_descriptor(parts_menu.adjust.selected));
        parts_menu.phase = 1;
        return 0;
    }
    race_menu_flags_set(1);
    descriptor = parts_category_descriptor(parts_menu.adjust.selected);
    selection = menu_dropdown_input(descriptor, &race_menu_pads[0]);
    if (selection == -2)
        goto close_dropdown;
    if (selection == -1)
    {
        if (race_menu_pads[0].pressed & 0x800)
            goto leave_menu;
        if (!(race_menu_pads[0].pressed & 0x80))
            return 0;
        goto close_dropdown;
    }
    category = parts_menu.adjust.selected;
    const PIT_ADJUSTMENT *adjustment = pit_adjustment(category, selection);
    race_pages.adjustment.title = adjustment->title;
    parts_menu.adjustment_help = adjustment->description;
    parts_menu.option_mode = adjustment->mode;
    count = adjustment->count;
    parts_menu.selector.fields = adjustment->fields;
    parts_menu.selector.count = (sint8)count;
    if (count >= 3)
        count = 2;
    category = parts_menu.adjust.selected;
    parts_menu.selector.visible = (sint8)count;
    parts_menu.selected_option = (uint8)selection;
    parts_options_select(category, selection);
    menu_sound(4);
    menu_push(&race_pages.adjustment);
    return 3;
leave_menu:
    menu_sound(1);
    menu_stack_replace(&race_pages.parts);
    parts_menu.phase = 0;
    return 6;
close_dropdown:
    menu_sound(3);
    parts_menu.phase = 0;
    return 0;
}

sint32 menu_category_input(PIT_CATEGORIES *selector, const PAD_STATE *input)
{
    uint32 selection, pressed;
    FUNCTION_MARKER(0x8004B25C, "GTMAIN.EXE");
    selection = selector->selected;
    selector->previous = (sint8)selection;
    pressed = input->pressed;
    if (pressed & 0x6000)
        return (sint8)selection;
    if (pressed & 0x9000)
        return -2;
    selector->selected = (sint8)race_menu_selection(pressed | input->repeated, (sint8)selection, selector->count, 0x10, 0x40, 0, 0);
    return -1;
}

void menu_dropdown_reset(PIT_DROPDOWN *descriptor)
{
    FUNCTION_MARKER(0x8004B6A0, "GTMAIN.EXE");
    descriptor->selected = (sint8)0;
}

sint32 menu_dropdown_input(PIT_DROPDOWN *descriptor, const PAD_STATE *input)
{
    uint32 pressed;
    sint32 selection, result = -1;
    FUNCTION_MARKER(0x8004B6A8, "GTMAIN.EXE");
    selection = descriptor->selected;
    selection = race_menu_selection(input->pressed | input->repeated, selection, descriptor->count, 0x10, 0x40, 0, 1);
    descriptor->selected = (sint8)selection;
    pressed = input->pressed;
    if (pressed & 0x6000)
    {
        selection = (sint8)selection;
        if (descriptor->rows[selection].flags & 0x20)
            menu_sound(6);
        else
            result = selection;
    }
    if (pressed & 0x9000)
        result = -2;
    return result;
}

void menu_category_reset(PIT_CATEGORIES *selector)
{
    FUNCTION_MARKER(0x8004B24C, "GTMAIN.EXE");
    selector->selected = (sint8)0;
    selector->previous = (sint8)0;
    selector->motion = (sint8)0;
}

uint32 parts_change_initialize(void)
{
    FUNCTION_MARKER(0x800458C0, "GTMAIN.EXE");
    printf("change parts init\n");
    menu_category_reset(&parts_menu.equip);
    menu_category_reset(&parts_menu.adjust);
    parts_menu.phase = 0;
    return 0;
}

uint32 parts_availability_draw(uint8 *ordering, sint32 x, sint32 y, uint32 flags)
{
    const char *argument;
    char text[48];
    uint32 result;
    sint32 width;
    FUNCTION_MARKER(0x80045BF4, "GTMAIN.EXE");
    if (flags & 4)
    {
        width = font_string_width_measure(2, race_strings.normal);
        result = font_string_draw(ordering, x - (uint32)width, y, race_strings.normal);
    }
    else
    {
        argument = flags & 1 ? race_strings.soft : race_strings.hard;
        snprintf(text, sizeof(text), race_strings.rear_value, argument);
        font_string_draw(ordering, (uint32)x - 24, y, text);
        argument = flags & 2 ? race_strings.soft : race_strings.hard;
        snprintf(text, sizeof(text), race_strings.front_value, argument);
        result = font_string_draw(ordering, (uint32)x - 120, y, text);
    }
    return result;
}

uint32 parts_preview_draw(uint8 *ordering, sint32 x, sint32 y, sint32 selection_style, sint32 intensity)
{
    CAR_SETUP snapshot;
    PIT_PEAKS peaks;
    GEAR_SUMMARY values;
    ENGINE_SUMMARY detail;
    uint32 primary;
    uint32 secondary;
    uint32 component;
    uint32 mode;
    uint32 color;
    sint32 sprite;
    sint32 category, half = intensity >> 1, sixth = intensity / 6;
    sint32 saved;
    FUNCTION_MARKER(0x800463A4, "GTMAIN.EXE");
    snapshot = race_roster.setup[0];
    category = parts_menu.adjust.selected;
    component = ((sint32)parts_menu.selector.selected ? sixth : half) & 255;
    primary = component | component << 8 | component << 16 | 0x03000000;
    component = ((sint32)parts_menu.selector.selected ? half : sixth) & 255;
    secondary = component | component << 8 | component << 16 | 0x03000000;
    mode = parts_menu.option_mode >> 4;
    if (mode == 4)
    {
        PIT_FIELD *field = parts_menu.selector.fields;
        saved = field->value;
        field->value = (sint16)(field->maximum - 1);
        parts_options_apply(category, ((sint8)parts_menu.selected_option));
        menu_selection_peak_reset(&peaks);
        race_specification_summary(&race_roster.specs[0], &values, &detail);
        menu_selection_peak_update(&peaks, &values, &detail);
        field->value = (sint16)saved;
        parts_options_apply(category, ((sint8)parts_menu.selected_option));
        race_specification_summary(&race_roster.specs[0], &values, &detail);
        parts_detail_draw(ordering, (uint32)x + 176, (uint32)y + 80, intensity, &peaks, &detail, intensity, (uint32)x + 140, (uint32)y + 100, (uint32)x + 140, (uint32)y + 132, 1, 1);
    }
    else if (mode == 6)
    {
        sprite = parts_menu.selector.selected;
        parts_options_apply(category, ((sint8)parts_menu.selected_option));
        parts_gearing_draw(ordering, (uint32)x + 176, (uint32)y + 102, intensity, sprite, (uint32)x + 32, (uint32)y + 110);
    }
    else
    {
        if (mode >= 7)
            game_failure("adjustment diagram", mode);
        for (uint32 i = 0; i < adjustment_diagrams[mode].count; ++i)
        {
            const PIT_LAYER *layer = &adjustment_diagrams[mode].layers[i];
            menu_table_sprite_draw(ordering, (uint32)x + layer->x, (uint32)y + layer->y, layer->image, (layer->secondary ? secondary : primary));
        }
        goto draw_footer;
    }
    race_roster.setup[0] = snapshot;
    ordering += 4;
    player_configuration_build();
    half >>= 2;
draw_footer:
    mode = parts_menu.option_mode & 15;
    component = half & 255;
    color = component | component << 8 | component << 16 | 0x03000000;
    switch (mode)
    {
        case 0:
            menu_table_sprite_draw(ordering, (uint32)x + 56, (uint32)y + 112, 0, color);
            break;
        case 1:
            menu_table_sprite_draw(ordering, (uint32)x + 56, (uint32)y + 96, 1, color);
            break;
        case 2:
            menu_table_sprite_draw(ordering, (uint32)x + 112, (uint32)y + 112, 2, color);
            menu_table_sprite_draw(ordering, (uint32)x + 160, (uint32)y + 112, 3, color);
            break;
        case 3:
            menu_table_sprite_draw(ordering, (uint32)x + 8, (uint32)y + 112, 2, color);
            menu_table_sprite_draw(ordering, (uint32)x + 56, (uint32)y + 112, 3, color);
            menu_table_sprite_draw(ordering, (uint32)x + 104, (uint32)y + 112, 0, color);
            break;
        default:
            break;
    }
    packet_page_set(ordering, 569);
    parts_fields_draw(ordering, &parts_menu.selector, (uint32)x + 16, (uint32)y + 48, selection_style, intensity);
    parts_caption_draw(ordering, parts_menu.adjustment_help, x, y, intensity);
    return 0;
}

void parts_field_selector_reset(PIT_SELECTOR *selector)
{
    FUNCTION_MARKER(0x8004D810, "GTMAIN.EXE");
    selector->selected = (sint8)0;
    selector->previous = (sint8)0;
    selector->phase = (sint8)0;
}

uint32 parts_preview_initialize(void)
{
    FUNCTION_MARKER(0x800469C8, "GTMAIN.EXE");
    parts_field_selector_reset(&parts_menu.selector);
    return 0;
}

uint32 parts_overlay_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    uint32 component, color;
    FUNCTION_MARKER(0x800469F0, "GTMAIN.EXE");
    menu_stream_check();
    component = intensity >> 3 & 255;
    color = component | component << 8 | component << 16 | 0x03000000;
    for (uint32 i = 0; i < sizeof(pit_overview) / sizeof(pit_overview[0]); ++i)
    {
        const PIT_LAYER *layer = &pit_overview[i];
        menu_table_sprite_draw(ordering, (uint32)x + layer->x, (uint32)y + layer->y, layer->image, color);
    }
    return gpu_packet_link((uintptr)packet_page_set(ordering, 569));
}

uint32 parts_fields_draw(uint8 *ordering, PIT_SELECTOR *selector, sint32 x, sint32 y, sint32 selection_style, sint32 intensity)
{
    sint32 visible, selected, total, first, previous, end, timer, half, row_intensity;
    sint32 fade_in = 0, fade_out = 0;
    uint32 row_y = y, color;
    PIT_FIELD *field;
    FUNCTION_MARKER(0x8004DD80, "GTMAIN.EXE");
    text_font(0);
    text_flags_set(2);
    visible = selector->visible;
    selected = selector->selected;
    half = visible / 2;
    first = selected - half;
    if (first < 0)
        first = 0;
    total = selector->count;
    if (total < first + visible)
        first = total - visible;
    previous = selector->previous - half;
    end = first + visible;
    if (previous < 0)
        previous = 0;
    if (total < previous + visible)
        previous = total - visible;
    if (first != previous)
    {
        selector->phase = (sint8)(previous < first ? 3 : 4);
        selector->timer = (sint8)8;
    }
    if (selector->phase)
    {
        timer = (uint8)selector->timer - 1;
        selector->timer = (sint8)timer;
        timer = (sint8)timer;
        if (timer <= 0)
        {
            selector->phase = (sint8)0;
            selector->timer = (sint8)0;
        }
        else
        {
            if (selector->phase == 3)
            {
                --first;
                row_y -= 3 * (uint32)(8 - timer);
                fade_in = first;
                fade_out = end - 1;
            }
            else if (selector->phase == 4)
            {
                ++end;
                row_y -= 3 * (uint32)timer;
                fade_out = first;
                fade_in = end - 1;
            }
        }
    }
    if (race_navigation.visible)
    {
        color = menu_palette_color_get(2, intensity);
        if (first)
            packet_triangle_up(ordering, (uint32)x + 36, (uint32)y - 8, color);
        total = selector->count;
        if (end != total)
            packet_triangle_down(ordering, (uint32)x + 36, y + 24 * (uint32)visible + 8, color);
        packet_page_set(ordering, 544);
    }
    if (first < 0 || end > total)
        game_failure("pit rows", end);
    field = &selector->fields[first];
    while (first < end)
    {
        row_intensity = intensity;
        if (selector->phase)
        {
            if (first == fade_in)
                row_intensity = 255 * selector->timer / 8;
            else if (first == fade_out)
                row_intensity = 255 - 255 * selector->timer / 8;
        }
        parts_field_draw(ordering, field, x, (sint16)row_y, row_intensity, first == selected);
        row_y += 24;
        ++first;
        ++field;
    }
    return 0;
}

uint32 parts_field_draw(uint8 *ordering, const PIT_FIELD *field, sint32 x, sint32 y, sint32 intensity, uint32 selected)
{
    sint16 corners[4], left[4], right[4];
    const char *name;
    uint32 color, background = 0, outline, label_color, component, page;
    sint32 value;
    sint32 width;
    uint32 marker;
    FUNCTION_MARKER(0x8004D9D0, "GTMAIN.EXE");
    name = field->label;
    left[0] = (sint16)x;
    left[1] = (sint16)((uint32)y + 17);
    left[2] = (sint16)((uint32)x + 71);
    left[3] = (sint16)((uint32)y + 22);
    right[0] = (sint16)((uint32)x + 72);
    right[1] = (sint16)y;
    right[2] = (sint16)((uint32)x + 287);
    right[3] = (sint16)((uint32)y + 22);
    value = field->value;
    width = field->maximum - field->minimum;
    if (width > 0)
    {
        marker = 79 * (value - field->minimum) / width;
        corners[0] = (sint16)(x + marker + 189);
        corners[1] = (sint16)((uint32)y + 12);
        corners[2] = (sint16)(x + marker + 191);
        corners[3] = (sint16)((uint32)y + 17);
        color = menu_palette_color_get(3, intensity);
        packet_rectangle_draw(ordering, corners, color);
        component = intensity >> 1 & 255;
        packet_sprite_draw(ordering + 4, (uint16)((uint32)x + 166) | ((uint32)y + 4) << 16, parts_menu.symbols[7].uv, parts_menu.symbols[7].dimensions, component | component << 8 | component << 16 | 0x01000000);
        page = parts_menu.symbols[7].page;
        page = (uint16)((uint32)(sint8)(page | 0x20) | 0x200);
        packet_page_set(ordering + 4, page);
    }
    if (selected)
    {
        label_color = menu_pulse_component(0, intensity) >> 1 & 255;
        if (width > 0)
        {
            color = (uint8)menu_pulse_component(0, intensity);
            corners[0] = (sint16)((uint32)x + 190);
            corners[1] = (sint16)((uint32)y + 14);
            corners[2] = (sint16)((uint32)x + 269);
            corners[3] = (sint16)((uint32)y + 15);
            packet_rectangle_draw(ordering, corners, color);
        }
        background = menu_palette_color_get(4, intensity >> 2);
        packet_rectangle_draw(ordering + 4, left, background);
        packet_rectangle_draw(ordering + 4, right, background);
        outline = menu_palette_color_get(4, intensity);
    }
    else
    {
        outline = menu_gray(intensity);
        label_color = menu_gray(intensity >> 1);
    }
    parts_number_draw(ordering, (uint32)x + 134, (uint32)y + 3, intensity, value - field->bias, field->decimals, field->suffix);
    width = font_string_width_measure(2, name) - (sint32)strlen(name);
    marker = x - ((uint32)(width >> 1) - 36);
    race_text_color_set(label_color);
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), marker, y, name, 0, 0);
    corners[0] = (sint16)((uint32)x + 1);
    corners[1] = (sint16)((uint32)y + 18);
    corners[2] = (sint16)((uint32)x + 286);
    corners[3] = (sint16)((uint32)y + 21);
    packet_rectangle_draw(ordering, corners, background);
    packet_outline_draw(ordering, left, outline);
    return packet_outline_draw(ordering, right, outline);
}

uint32 race_gearing_summary(CAR_SPECIFICATION *specification, GEAR_SUMMARY *values)
{
    ENGINE_PARAMETERS engine = {0};
    GEARBOX gearbox = {0};
    FUNCTION_MARKER(0x80058B48, "GTMAIN.EXE");
    race_engine_curve_initialize(specification, &engine, 0);
    race_transmission_initialize(specification, &gearbox, &engine);
    return race_transmission_summary(&gearbox, &engine, values);
}

uint32 parts_graph_line_draw(uint8 *ordering, sint32 x, sint32 y, sint32 first_x, sint32 first_y, sint32 second_x, sint32 second_y, const sint16 scale[4], sint32 palette, sint32 intensity)
{
    sint16 corners[4];
    sint32 inputs[4], numerator, denominator, quotient;
    uint32 index, color;
    FUNCTION_MARKER(0x8004C3D4, "GTMAIN.EXE");
    inputs[0] = first_x;
    inputs[1] = first_y;
    inputs[2] = second_x;
    inputs[3] = second_y;
    for (index = 0; index < 4; ++index)
    {
        numerator = inputs[index] * (uint32)scale[index & 1];
        denominator = scale[2 + (index & 1)];
        if (!denominator || denominator == -1 && (uint32)numerator == 0x80000000)
            game_failure("Original graph division trap", 0x8004C3D4);
        quotient = numerator / denominator;
        corners[index] = (sint16)(index & 1 ? (uint32)y - (uint32)quotient : (uint32)x + (uint32)quotient);
    }
    color = menu_palette_color_get(palette, intensity);
    return packet_line_segment(ordering, corners, color | 0x02000000);
}
