#include <stdio.h>
#include <string.h>

#include "arcade_options.h"
#include "arcade_audio.h"
#include "arcade_calibration.h"
#include "arcade_controls.h"
#include "arcade_display.h"
#include "arcade_interface.h"
#include "arcade_program.h"
#include "arcade_scenes.h"
#include "game_services.h"
#include "game_state.h"

uint32 arcade_gradient_draw(uint8 *ordering, sint32 x, sint32 y, sint32 width, sint32 height, sint32 intensity, uint8 r0, uint8 g0, uint8 b0, uint8 r1, uint8 g1, uint8 b1)
{
    FUNCTION_MARKER(0x8001EF30, "GTOS.EXE");
    uint32 right = x + (uint32)width;
    uint32 top = (uint32)y << 16, bottom = (y + (uint32)height) << 16;
    uint32 coordinates[4] = {(uint16)x | top, (uint16)right | top, (uint16)x | bottom, (uint16)right | bottom};
    uint32 first = 0x38000000, second = 0;
    uint8 rgb[6] = {r0, g0, b0, r1, g1, b1};
    for (uint32 i = 0; i < 3; ++i)
    {
        first |= ((rgb[i] * (uint32)intensity) >> 8 & 255) << (8 * i);
        second |= ((rgb[i + 3] * (uint32)intensity) >> 8 & 255) << (8 * i);
    }
    uint32 colors[4] = {first, first, second, second};
    return arcade_gouraud_quad(ordering, coordinates, colors);
}

uint32 arcade_setup_store(SAVED_SETUP *entries, sint32 index, const char *name, const CAR_SETUP *setup)
{
    FUNCTION_MARKER(0x8001F7AC, "GTOS.EXE");
    if ((uint32)index >= 120)
        return 0;
    size_t length = strlen(name);
    if (length >= sizeof(entries[index].name))
        return 0;
    entries[index].setup = *setup;
    memcpy(entries[index].name, name, length + 1);
    entries[index].active = 1;
    return 1;
}

uint32 arcade_setup_read(const SAVED_SETUP *entries, sint32 index, CAR_SETUP *target)
{
    FUNCTION_MARKER(0x8001F8C0, "GTOS.EXE");
    if ((uint32)index >= 120)
        return 0;
    *target = entries[index].setup;
    printf("====================== setting %d loaded =========================\n", index);
    return 1;
}

uint32 arcade_setups_checksum_update(SETTINGS_FILE *data)
{
    FUNCTION_MARKER(0x8001F9B8, "GTOS.EXE");
    data->checksum = data_checksum((const uint8 *)data, 14432);
    return data->checksum;
}

sint32 arcade_setups_checksum_check(const SETTINGS_FILE *data)
{
    FUNCTION_MARKER(0x8001F9E4, "GTOS.EXE");
    return data->checksum == data_checksum((const uint8 *)data, 14432) ? 0 : -1;
}

sint32 arcade_name_edit(NAME_EDITOR *request, const PAD_STATE *controls)
{
    FUNCTION_MARKER(0x80028C8C, "GTOS.EXE");
    return name_edit(request, controls, 1);
}

uint32 arcade_name_field_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity)
{
    uint32 left, pulse;
    char prefix[sizeof(request->text)];
    uint32 cursor_x, color;
    sint32 cursor;
    sint16 corners[4];
    FUNCTION_MARKER(0x80028FA4, "GTOS.EXE");
    left = x - (uint32)(request->width >> 1);
    pulse = arcade_pulse_component(2, intensity);
    cursor = request->cursor;
    if (cursor > request->length || request->length >= sizeof(prefix))
        game_failure("name cursor", cursor);
    pulse &= 255;
    memcpy(prefix, request->text, cursor);
    prefix[cursor] = 0;
    cursor_x = left + arcade_text_width_measure(2, prefix);
    arcade_triangle_up(ordering, cursor_x, (uint32)y + 27, pulse);
    arcade_triangle_down(ordering, cursor_x, (uint32)y + 8, pulse);
    corners[0] = (sint16)left;
    corners[1] = (sint16)((uint32)y + 26);
    corners[3] = (sint16)((uint32)y + 26);
    corners[2] = (sint16)(left + request->width - 1);
    color = menu_gray(intensity >> 2);
    arcade_outline_draw(ordering, corners, color);
    arcade_font_select(2);
    return arcade_text_draw(ordering, left, (uint32)y + 8, request->text);
}

uint32 arcade_name_slots_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity)
{
    uint32 count, index, result, slot_x, line_y, reading = 1;
    uint32 color, value, width;
    sint16 corners[4];
    char glyph[2] = {0};
    FUNCTION_MARKER(0x800290E0, "GTOS.EXE");
    if (request->capacity >= sizeof(request->text))
        game_failure("name capacity", request->capacity);
    count = request->capacity;
    arcade_font_select(3);
    result = count * 16 - 4;
    slot_x = x - result;
    if (count)
    {
        line_y = (uint32)y + 26;
        for (index = 0; index < count; ++index)
        {
            corners[0] = (sint16)slot_x;
            corners[1] = (sint16)line_y;
            corners[2] = (sint16)(slot_x + 23);
            corners[3] = (sint16)line_y;
            if ((sint32)index == request->cursor)
                color = arcade_pulse_component(2, intensity) & 255;
            else
                color = menu_gray(intensity >> 2);
            arcade_outline_draw(ordering, corners, color);
            if (reading)
            {
                value = (uint8)request->text[index];
                glyph[0] = (char)value;
                if (value)
                {
                    width = arcade_text_width_measure(3, glyph);
                    arcade_text_draw(ordering, slot_x + ((sint32)(24 - width) >> 1), y, glyph);
                }
                else
                {
                    reading = 0;
                }
            }
            slot_x += 32;
        }
        result = 0;
    }
    return result;
}

uint32 arcade_name_keyboard_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity)
{
    sint32 width, row_y;
    uint32 first, second, top, color, row, column, columns, glyph_x;
    sint16 corners[4], button_x, button_y;
    FUNCTION_MARKER(0x8002926C, "GTOS.EXE");
    width = font_string_width_measure(2, race_strings.end);
    button_x = (sint16)(x - (uint32)(width >> 1) + 128);
    arcade_text_flags_set(0);
    arcade_text_color_set(menu_gray(intensity >> 1));
    button_y = (sint16)((uint32)y + 141);
    if (request->width)
        arcade_name_field_draw(ordering, request, (uint32)x + 128, y, intensity);
    else
        arcade_name_slots_draw(ordering, request, (uint32)x + 128, y, intensity);
    if (request->row < 6)
    {
        top = y + (uint32)(request->row * 17) + 36;
        corners[1] = (sint16)top;
        corners[0] = (sint16)(x + (uint32)(request->column * 16) - 4);
        corners[3] = (sint16)(top + 18);
        corners[2] = (sint16)(x + (uint32)(request->column * 16) + 14);
    }
    else
    {
        first = (uint16)button_x;
        top = (uint16)button_y;
        corners[0] = (sint16)(first - 2);
        corners[2] = (sint16)(first + width + 1);
        corners[1] = (sint16)top;
        corners[3] = (sint16)(top + 18);
    }
    color = arcade_pulse_component(2, intensity) & 255 | 0x03000000;
    arcade_fill_rect(ordering, corners, color);
    arcade_texture_page(ordering, 0x220);
    arcade_font_select(2);
    for (row = 0; row < 6; ++row)
    {
        columns = row == 5 ? 15 : 16;
        row_y = (sint16)((uint32)y + 36 + row * 17);
        for (column = 0; column < columns; ++column)
        {
            char glyph[2] = {(char)menu_glyph_index(column, row), 0};
            glyph_x = (uint32)x + 4 + column * 16 - ((sint32)arcade_text_width_measure(2, glyph) >> 1);
            arcade_text_draw(ordering, glyph_x, row_y, glyph);
        }
    }
    first = button_x;
    second = button_y;
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), first, second, race_strings.end, 0, 1);
}

sint32 arcade_option_clamp(sint32 value, sint32 minimum, sint32 maximum)
{
    FUNCTION_MARKER(0x8001C8E0, "GTOS.EXE");
    if (value < minimum)
        value = minimum;
    if (value >= maximum)
        value = (uint32)maximum - 1;
    return value;
}

uint32 arcade_sound_race_input(const PAD_STATE *input)
{
    RACE_OPTIONS *options = &arcade_status.profile.options;
    uint8 *field;
    uint32 pressed;
    sint32 limit;
    sint32 index, change = 0, value;
    FUNCTION_MARKER(0x8001C908, "GTOS.EXE");
    index = arcade_selectors.sound.selected;
    pressed = input->pressed | input->repeated;
    if (pressed & 128)
    {
        arcade_ui_effect_play(0);
        change = -1;
    }
    if (pressed & 32)
    {
        arcade_ui_effect_play(0);
        ++change;
    }
    static const uint16 limits[] = {10, 3, 3, 256, 256, 2};
    limit = (uint32)index < 6 ? limits[index] : 0;
    if (index >= 0 && index <= 2)
    {
        field = index == 0 ? &options->arcade_laps : index == 1 ? &options->arcade.assist : &options->arcade.secondary;
        value = arcade_option_clamp(*field + change, 0, limit);
        *field = (uint8)value;
        if (!index)
            options->versus_laps = (uint8)value;
        else if (index == 1)
            options->simulation.assist = (uint8)value;
        else
            options->simulation.secondary = (uint8)value;
        return value;
    }
    if (index == 3 || index == 4)
    {
        field = index == 3 ? &options->music : &options->reverb;
        value = arcade_option_clamp(*field + change * 16, 0, limit);
        *field = (uint8)value;
        return arcade_volume_apply();
    }
    if (index == 5)
    {
        value = arcade_option_clamp(options->course_effect + change, 0, limit);
        options->course_effect = (uint8)value;
        return value;
    }
    return (uint32)index << 2;
}

uint32 arcade_camera_angle(uint32 value)
{
    FUNCTION_MARKER(0x8001CAE8, "GTOS.EXE");
    if (value == 154)
        return 2;
    return value != 244;
}

uint32 arcade_view_input(const PAD_STATE *input)
{
    RACE_OPTIONS *options = &arcade_status.profile.options;
    uint8 *field;
    uint32 pressed;
    sint32 limit;
    sint32 result;
    sint32 index, change = 0, value;
    FUNCTION_MARKER(0x8001CB08, "GTOS.EXE");
    index = arcade_selectors.view.selected;
    pressed = input->pressed | input->repeated;
    if (pressed & 128)
    {
        arcade_ui_effect_play(0);
        change = -1;
    }
    if (pressed & 32)
    {
        arcade_ui_effect_play(0);
        ++change;
    }
    static const uint16 limits[] = {3, 3, 2, 3};
    limit = (uint32)index < 4 ? limits[index] : 0;
    if (index >= 0 && index <= 2)
    {
        field = index == 0 ? &options->camera : index == 1 ? &options->camera_toggle : &options->hide_minimap;
        value = arcade_option_clamp(*field + change, 0, limit);
        *field = (uint8)value;
        return value;
    }
    if (index == 3)
    {
        result = arcade_camera_angle((sint16)options->camera_scale);
        value = arcade_option_clamp(result + change, 0, limit);
        static const sint16 angles[] = {244, 214, 154};
        value = angles[value];
        options->camera_scale = (uint16)value;
        return value;
    }
    return index < 2 ? 1 : 3;
}

sint32 arcade_options_input(void)
{
    RACE_CONTROLS *settings;
    uint32 first, second, flags;
    VERTICAL_MENU *descriptor;
    sint32 active, event, selection, result;
    FUNCTION_MARKER(0x8001CC94, "GTOS.EXE");
    arcade_page_music_poll();
    arcade_device_detect(arcade_navigation.packets[0], 0);
    arcade_device_detect(arcade_navigation.packets[1], 1);
    if (!arcade_navigation.enabled)
        return 0;
    arcade_caption_enable();
    if (!arcade_options.editing)
    {
        second = arcade_selectors.view.layout;
        arcade_selectors.sound.layout |= 32;
        arcade_selectors.view.layout = second | 32;
        event = arcade_list_input(&arcade_lists.controls, &arcade_pads[0]);
        active = (sint8)arcade_lists.controls.motion;
        if (!active && event == -1)
        {
            if (arcade_pads[1].pressed & 0x6000)
            {
                active = (sint8)arcade_lists.controls.selected;
                if (active < 5 && active >= 2)
                    event = 0;
            }
        }
        if (event == -2)
        {
            arcade_ui_effect_play(2);
            return 1;
        }
        if (event == -1 || event == -3)
            return 0;
        active = (sint8)arcade_lists.controls.selected;
        if (active == 3 || active == 4)
        {
            uint32 player = active == 4;
            settings = player ? &arcade_status.profile.options.controls[1] : &arcade_status.profile.options.controls[0];
            if (!arcade_calibration_available(player, settings))
            {
                arcade_ui_effect_play(6);
                return 0;
            }
            arcade_lists.controls.layout |= 32;
            arcade_ui_effect_play(5);
            descriptor = player ? &arcade_selectors.calibration_two : &arcade_selectors.calibration_one;
            menu_selector_reset(descriptor);
            descriptor->selected = 7;
            menu_state_capture(descriptor);
        }
        else
        {
            menu_selector_reset(&arcade_selectors.sound);
            menu_selector_reset(&arcade_selectors.view);
            menu_selector_reset(&arcade_selectors.controls_one);
            menu_selector_reset(&arcade_selectors.controls_two);
            arcade_lists.controls.layout |= 32;
            arcade_ui_effect_play(5);
        }
        arcade_options.editing = 1;
        return 0;
    }
    arcade_selectors.sound.layout &= 31;
    active = (sint8)arcade_lists.controls.selected;
    arcade_selectors.view.layout &= 31;
    switch (active)
    {
        case 0:
        case 1:
            descriptor = active ? &arcade_selectors.view : &arcade_selectors.sound;
            event = arcade_selector_input(descriptor, &arcade_pads[0]);
            if (event == -2)
            {
                arcade_ui_effect_play(3);
                goto stop_editing;
            }
            if (event == -1)
            {
                if (active)
                    arcade_view_input(&arcade_pads[0]);
                else
                    arcade_sound_race_input(&arcade_pads[0]);
                return 0;
            }
            arcade_ui_effect_play(5);
            goto stop_editing;
        case 2:
            if (!(arcade_pads[0].held & 8))
                arcade_selector_input(&arcade_selectors.controls_one, &arcade_pads[0]);
            if (!arcade_selectors.controls_one.selected)
            {
                first = arcade_pads[0].pressed;
                if (first & 0x6000)
                {
                    arcade_ui_effect_play(5);
                    goto stop_editing;
                }
                if (first & 0x9000)
                {
                    arcade_ui_effect_play(3);
                    goto stop_editing;
                }
            }
            if (!(arcade_pads[1].held & 8))
                arcade_selector_input(&arcade_selectors.controls_two, &arcade_pads[1]);
            if (!arcade_selectors.controls_two.selected)
            {
                first = arcade_pads[1].pressed;
                if (first & 0x6000)
                {
                    arcade_ui_effect_play(5);
                    goto stop_editing;
                }
                if (first & 0x9000)
                {
                    arcade_ui_effect_play(3);
                    goto stop_editing;
                }
            }
            arcade_settings_input(arcade_selectors.controls_one.selected, &arcade_pads[0], 0, &arcade_status.profile.options.controls[0]);
            arcade_settings_input(arcade_selectors.controls_two.selected, &arcade_pads[1], 1, &arcade_status.profile.options.controls[1]);
            return 0;
        case 3:
        case 4:
            settings = active == 3 ? &arcade_status.profile.options.controls[0] : &arcade_status.profile.options.controls[1];
            descriptor = active == 3 ? &arcade_selectors.calibration_one : &arcade_selectors.calibration_two;
            result = arcade_binding_move(descriptor->selected, &arcade_pads[0], active == 4, settings);
            descriptor->selected = (sint8)result;
            result = arcade_binding_move((sint8)result, &arcade_pads[1], active == 4, settings);
            descriptor->selected = (sint8)result;
            menu_state_capture(descriptor);
            selection = descriptor->selected;
            result = active == 3 ? arcade_binding_input(selection, &arcade_pads[0], &arcade_pads[1], 0, settings) : arcade_binding_input(selection, &arcade_pads[1], &arcade_pads[0], 1, settings);
            if (result < 0)
                goto stop_editing;
            return 0;
        default:
            return 0;
    }
stop_editing:
    flags = arcade_lists.controls.layout;
    arcade_options.editing = 0;
    arcade_lists.controls.layout = flags & 31;
    return 0;
}

static const char *const toggle_labels[] = {race_strings.on, race_strings.off};
static const char *const assist_labels[] = {arcade_strings.none_map, arcade_strings.slow, arcade_strings.fast};
static const char *const secondary_labels[] = {arcade_strings.none_view, arcade_strings.low, arcade_strings.high};
static const char *const camera_labels[] = {arcade_strings.driver, arcade_strings.chase_one, arcade_strings.chase_two};
static const char *const chase_labels[] = {arcade_strings.normal_view, arcade_strings.loose, arcade_strings.tight};
static const char *const angle_labels[] = {arcade_strings.narrow, arcade_strings.normal_angle, arcade_strings.wide};

uint32 arcade_option_value(uint8 *ordering, sint32 x, sint32 y, const char *const *strings, uint32 count, uint32 index, sint32 intensity)
{
    const char *text;
    FUNCTION_MARKER(0x8001D250, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_color_set(menu_gray(intensity >> 1));
    if (index >= count)
        game_failure("option value", index);
    text = strings[index];
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x + 40, y, text, 0, 0);
}

uint32 arcade_volume_bar(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 value)
{
    sint16 corners[4];
    uint32 bright, dim, index, x_bits = x, y_bits = y;
    FUNCTION_MARKER(0x8001D2E4, "GTOS.EXE");
    bright = menu_gray(intensity);
    dim = menu_gray(intensity >> 2);
    for (index = 0; index < 16; ++index)
    {
        corners[0] = (sint16)x_bits;
        corners[1] = (sint16)(y_bits + 2);
        corners[2] = (sint16)(x_bits + 3);
        corners[3] = (sint16)(y_bits + 13);
        arcade_fill_rect(ordering, corners, (sint32)index < (sint32)((uint32)value + 8) >> 4 ? bright : dim);
        x_bits += 5;
    }
    return 0;
}

uint32 arcade_sound_race_draw(uint8 *ordering, sint32 x, sint32 intensity, const MENU_LAYOUT_ROWS *output)
{
    const RACE_OPTIONS *options = &arcade_status.profile.options;
    uint32 index;
    const char *text;
    uint32 y;
    sint32 half = intensity >> 1;
    sint32 label_x = (uint32)x - 141;
    sint32 value_x = (uint32)x + 40;
    FUNCTION_MARKER(0x8001D3D0, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_color_set(arcade_palette_color_get(14, half));
    y = output->y[0];
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), label_x, y - 16, race_strings.battle, 0, 0);
    index = options->arcade_laps;
    arcade_text_color_set(menu_gray(half));
    y = output->y[0];
    static const char *const laps[] = {arcade_strings.lap_one, arcade_strings.lap_two, arcade_strings.lap_three, arcade_strings.lap_five, arcade_strings.lap_seven, arcade_strings.lap_ten, arcade_strings.lap_fifteen, arcade_strings.lap_twenty, arcade_strings.lap_thirty, arcade_strings.free_laps};
    if (index >= 10)
        game_failure("lap setting", index);
    text = laps[index];
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), value_x, y, text, 0, 0);
    arcade_option_value(ordering, x, output->y[1], assist_labels, 3, options->arcade.assist, intensity);
    arcade_option_value(ordering, x, output->y[2], secondary_labels, 3, options->arcade.secondary, intensity);
    arcade_font_select(2);
    arcade_text_color_set(arcade_palette_color_get(4, half));
    y = output->y[3];
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), label_x, y - 16, arcade_strings.music_effects, 0, 0);
    arcade_volume_bar(ordering, value_x, output->y[3], intensity, options->music);
    arcade_volume_bar(ordering, value_x, output->y[4], intensity, options->reverb);
    arcade_font_select(2);
    arcade_text_color_set(arcade_palette_color_get(5, half));
    y = output->y[5];
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), label_x, y - 16, arcade_strings.dual_shock, 0, 0);
    return arcade_option_value(ordering, x, output->y[5], toggle_labels, 2, options->course_effect, intensity);
}

uint32 arcade_view_draw(uint8 *ordering, sint32 x, sint32 intensity, const MENU_LAYOUT_ROWS *output)
{
    const RACE_OPTIONS *options = &arcade_status.profile.options;
    uint32 index;
    uint32 y;
    FUNCTION_MARKER(0x8001D648, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_color_set(arcade_palette_color_get(2, intensity >> 1));
    y = output->y[0];
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x - 141, y - 16, arcade_strings.view_status, 0, 0);
    arcade_option_value(ordering, x, output->y[0], camera_labels, 3, options->camera, intensity);
    arcade_option_value(ordering, x, output->y[1], chase_labels, 3, options->camera_toggle, intensity);
    arcade_option_value(ordering, x, output->y[2], toggle_labels, 2, options->hide_minimap, intensity);
    index = arcade_camera_angle((sint16)options->camera_scale);
    return arcade_option_value(ordering, x, output->y[3], angle_labels, 3, index, intensity);
}

uint32 arcade_option_title(sint32 index, uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    uint32 color;
    sint32 width;
    const char *text;
    FUNCTION_MARKER(0x8001D7D8, "GTOS.EXE");
    arcade_font_select(3);
    if (!arcade_options.editing)
        color = arcade_pulse_color_calculate(intensity >> 1);
    else if (index == 0 || index == 1 || index == 3 || index == 4)
        color = menu_gray(intensity >> 2);
    else
        color = menu_gray(intensity >> 3);
    arcade_text_color_set(color);
    static const char *const titles[] = {arcade_strings.config_one, arcade_strings.config_two, arcade_strings.config_three, arcade_strings.analog_one, arcade_strings.analog_two};
    if ((uint32)index >= 5)
        game_failure("option title", index);
    text = titles[index];
    width = font_string_width_measure(3, text) - (uint32)strlen(text);
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering + 4), x - (uint32)(width >> 1), (uint32)y + 48, text, 0, 0);
}

uint32 arcade_option_panel(sint32 index, uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity)
{
    MENU_LAYOUT_ROWS layout;
    VERTICAL_MENU *selector;
    uint32 width;
    uint32 x_bits = x, y_bits = y;
    sint32 selection, enabled;
    FUNCTION_MARKER(0x8001D8E4, "GTOS.EXE");
    if (index < 0)
        return 1;
    if (index > 4)
        return 4;
    if (index == 3 || index == 4)
    {
        arcade_option_title(index, ordering, x, y, intensity);
        selection = index == 3 ? arcade_selectors.calibration_one.selected : arcade_selectors.calibration_two.selected;
        enabled = arcade_options.editing;
        return arcade_calibration_draw(ordering, x, y_bits + 64, intensity, selection, index == 3 ? &arcade_status.profile.options.controls[0] : &arcade_status.profile.options.controls[1], index == 4, enabled);
    }
    selector = index == 0 ? &arcade_selectors.sound : index == 1 ? &arcade_selectors.view : &arcade_selectors.controls_one;
    arcade_option_title(index, ordering, x, y, intensity);
    if (index == 0 || index == 1)
    {
        arcade_selector_draw(ordering + 4, selector, x_bits - 130, y_bits + 94, framebuffer, intensity, &layout);
        return index == 0 ? arcade_sound_race_draw(ordering, x, intensity, &layout) : arcade_view_draw(ordering, x, intensity, &layout);
    }
    arcade_font_select(2);
    arcade_text_color_set(arcade_palette_color_get(7, intensity >> 1));
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x_bits - 140, y_bits + 208, arcade_strings.player_one, 0, 0);
    width = font_string_width_measure(2, arcade_strings.player_two) - (uint32)strlen(arcade_strings.player_two);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x_bits - (width - 140), y_bits + 208, arcade_strings.player_two, 0, 0);
    arcade_font_select(1);
    if (arcade_options.editing == 1)
    {
        arcade_text_color_set(arcade_palette_color_get(2, intensity >> 1));
        width = font_string_width_measure(1, arcade_strings.hold_start) - (uint32)strlen(arcade_strings.hold_start);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x_bits - ((sint32)width >> 1), y_bits + 44, arcade_strings.hold_start, 0, 0);
    }
    arcade_selector_draw(ordering + 4, selector, x_bits, y_bits + 45, framebuffer, intensity, &layout);
    arcade_buttons_draw(ordering, x_bits - 102, y_bits, intensity, &layout, &arcade_status.profile.options.controls[0], 0, selector->selected, x_bits - 128, arcade_options.editing);
    return arcade_buttons_draw(ordering, x_bits + 86, y_bits, intensity, &layout, &arcade_status.profile.options.controls[1], 1, arcade_selectors.controls_two.selected, x_bits + 128, arcade_options.editing);
}

uint32 arcade_controls_open(void)
{
    FUNCTION_MARKER(0x8001DD9C, "GTOS.EXE");
    arcade_options.editing = 0;
    menu_parameter_selector_reset(&arcade_lists.controls);
    arcade_page_music_select(7);
    return 0;
}

uint32 arcade_controls_background(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    uint32 half = intensity >> 1;
    FUNCTION_MARKER(0x8001DDE4, "GTOS.EXE");
    arcade_background_draw(ordering + 8000, x, y, half, half, half);
    return arcade_page_music_poll();
}

uint32 arcade_controls_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    LIST_TRANSITION output;
    sint32 selection;
    FUNCTION_MARKER(0x8001DCA8, "GTOS.EXE");
    arcade_text_flags_set(0);
    arcade_list_draw(&output, ordering + 8, &arcade_lists.controls, (uint32)x + 160, (uint32)y + 61, intensity, 1);
    arcade_option_panel(output.selected, ordering, output.x, y, framebuffer, output.intensity);
    selection = output.previous;
    if (selection >= 0)
    {
        arcade_option_panel(selection, ordering, output.previous_x, y, framebuffer, output.previous_intensity);
    }
    arcade_background_draw(ordering + 16000, x, y, background_color, background_color, background_color);
    return 0;
}
