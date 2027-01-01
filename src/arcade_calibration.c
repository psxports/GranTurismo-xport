#include <string.h>

#include "arcade_calibration.h"
#include "arcade_display.h"
#include "arcade_interface.h"
#include "arcade_models.h"
#include "arcade_scenes.h"
#include "game_services.h"
#include "game_state.h"

sint32 calibration_clamp(sint32 value, sint32 lower, sint32 upper)
{
    FUNCTION_MARKER(0x80026290, "GTOS.EXE");
    if (value < lower)
        return lower;
    if (upper < value)
        return upper;
    return value;
}

sint32 calibration_min(sint32 first, sint32 second)
{
    FUNCTION_MARKER(0x800262B8, "GTOS.EXE");
    return first < second ? first : second;
}

sint32 calibration_max(sint32 first, sint32 second)
{
    FUNCTION_MARKER(0x800262D4, "GTOS.EXE");
    return second < first ? first : second;
}

sint32 steering_limits_apply(uint8 steering[3], sint32 lower, sint32 upper)
{
    FUNCTION_MARKER(0x800262F0, "GTOS.EXE");
    sint32 center = steering[0];
    if (center < lower)
        center = lower;
    if (upper < center)
        center = upper;
    steering[0] = (uint8)center;
    sint32 extent = calibration_min(center - lower, upper - center);
    if (extent < steering[1])
        steering[1] = (uint8)extent;
    sint32 changed = extent < steering[2];
    if (changed)
        steering[2] = (uint8)extent;
    return changed;
}

sint32 calibration_adjust(sint32 value, sint32 lower, sint32 upper, uint32 decrement, uint32 increment)
{
    FUNCTION_MARKER(0x8002638C, "GTOS.EXE");
    if (decrement)
    {
        arcade_ui_effect_play(0);
        value = (uint32)value - 1;
        if (value < lower)
            value = lower;
    }
    if (increment)
    {
        arcade_ui_effect_play(0);
        value = (uint32)value + 1;
        if (upper < value)
            value = upper;
    }
    return value;
}

sint32 arcade_calibration_available(uint32 player, RACE_CONTROLS *settings)
{
    FUNCTION_MARKER(0x80026418, "GTOS.EXE");
    if (arcade_options.variant[player] != 2 || (uint32)settings->twist[2] < 16 && (uint32)settings->twist[3] < 16 && (uint32)settings->twist[4] < 16)
        return 0;
    arcade_options.calibration = (uint32)settings->twist[2] < 16 ? 2 : 0;
    return 1;
}

sint32 arcade_calibration_ratio(sint32 value, sint32 divisor)
{
    sint32 scaled = (uint32)value << 8;
    FUNCTION_MARKER(0x80026B1C, "GTOS.EXE");
    if (!divisor)
        arithmetic_failure(7);
    if (divisor == -1 && scaled == -2147483647 - 1)
        arithmetic_failure(6);
    return scaled / divisor;
}

uint32 calibration_format(sint32 value, char *output)
{
    uint32 quotient;
    sint32 hundreds = 0;
    uint32 result;
    FUNCTION_MARKER(0x80026B54, "GTOS.EXE");
    if (value < 0)
    {
        value = 0 - (uint32)value;
        *output++ = (char)45;
    }
    if (value >= 100)
    {
        quotient = value / 100;
        *output++ = (char)(quotient + 48);
        value -= quotient * 100;
        hundreds = 1;
    }
    if (value >= 10 || hundreds)
    {
        quotient = value / 10;
        *output++ = (char)(quotient + 48);
        value -= quotient * 10;
    }
    result = (uint32)value + 48;
    output[0] = (char)result;
    output[1] = 0;
    return result;
}

sint32 arcade_calibration_number(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 number, sint32 intensity, uint32 pulse)
{
    sint32 component;
    uint32 width;
    char digits[8];
    FUNCTION_MARKER(0x80026C14, "GTOS.EXE");
    component = intensity >> 1;
    if (pulse)
        component = arcade_pulse_component(0, component);
    arcade_text_color_set(arcade_palette_color_get(6, component));
    width = font_string_width_measure(1, text) - (uint32)strlen(text);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (uint32)((sint32)width >> 1) - 12, y, text, 0, 0);
    arcade_text_color_set(menu_gray(intensity >> 1));
    calibration_format(number, digits);
    width = menu_fixed_text_width_measure(1, digits);
    return arcade_fixed_text_draw(ordering, x - width + 54, y, digits, 1);
}

uint32 arcade_calibration_range_draw(uint8 *ordering, sint32 first, sint32 second, sint32 lower, sint32 upper, sint32 x, sint32 divisor, sint32 y, uint32 palette, sint32 intensity)
{
    sint32 first_value, second_value;
    uint32 first_x, second_x, span, color, result;
    sint16 corners[4];
    FUNCTION_MARKER(0x80026D14, "GTOS.EXE");
    first_value = calibration_clamp(first, lower, upper);
    second_value = calibration_clamp(second, lower, upper);
    first_x = x + (uint32)arcade_calibration_ratio(first_value - (uint32)lower, divisor);
    second_x = x + (uint32)arcade_calibration_ratio(second_value - (uint32)lower, divisor);
    span = second_x - first_x;
    result = (uint32)y + 1;
    if ((sint32)(span + 1) <= 0)
        return result;
    corners[0] = (sint16)first_x;
    corners[1] = (sint16)result;
    corners[2] = (sint16)(first_x + span);
    corners[3] = (sint16)((uint32)y + 6);
    color = arcade_palette_color_get(palette, intensity);
    arcade_fill_rect(ordering, corners, color);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x200));
}

uint32 arcade_calibration_value_draw(sint32 value, sint32 lower, sint32 upper, uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 alternate)
{
    sint32 half = intensity >> 1;
    uint32 range, offset, position, color;
    sint16 corners[4];
    FUNCTION_MARKER(0x80026E30, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_flags_set(0);
    arcade_text_color_set(arcade_palette_color_get(7, half));
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x, (uint32)y + 14, arcade_strings.steering, 0, 0);
    if (value < 0)
    {
        arcade_text_color_set(menu_gray(half));
        return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x + 128, (uint32)y + 14, arcade_strings.unavailable, 0, 0);
    }
    range = upper - (uint32)lower;
    offset = calibration_clamp(value, lower, upper) - (uint32)lower;
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[0] = (sint16)position;
    corners[1] = (sint16)((uint32)y + 1);
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[2] = (sint16)position;
    corners[3] = (sint16)((uint32)y + 6);
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    arcade_sprite_draw(&arcade_icons.buttons[33], ordering, position - 3, (uint32)y + 1, half);
    if (alternate >= 0)
    {
        offset = calibration_clamp(alternate, lower, upper) - (uint32)lower;
        position = x + (uint32)arcade_calibration_ratio(offset, range);
        corners[0] = (sint16)position;
        corners[1] = (sint16)((uint32)y + 1);
        position = x + (uint32)arcade_calibration_ratio(offset, range);
        corners[2] = (sint16)position;
        corners[3] = (sint16)((uint32)y + 6);
        color = arcade_palette_color_get(19, intensity);
        arcade_fill_rect(ordering, corners, color);
    }
    corners[0] = (sint16)((uint32)x - 1);
    corners[2] = (sint16)((uint32)x + 257);
    corners[3] = (sint16)((uint32)y + 7);
    corners[1] = (sint16)y;
    color = menu_gray(intensity);
    arcade_outline_draw(ordering, corners, color);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x200));
}

uint32 arcade_calibration_center_draw(sint32 value, sint32 lower, sint32 upper, sint32 center, sint32 inner, sint32 outer, uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 selection, sint32 left_limit, sint32 right_limit)
{
    sint32 half = intensity >> 1, brightness, clamped;
    uint32 range, offset, position, fraction, connector_x, center_x;
    uint32 left_inner, right_inner, color;
    sint16 corners[4];
    FUNCTION_MARKER(0x800270AC, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_flags_set(0);
    arcade_text_color_set(arcade_palette_color_get(7, half));
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x, (uint32)y + 14, arcade_strings.steering, 0, 0);
    if (value < 0)
    {
        arcade_text_color_set(menu_gray(half));
        return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x + 128, (uint32)y + 14, arcade_strings.unavailable, 0, 0);
    }
    range = upper - (uint32)lower;
    offset = calibration_clamp(value, lower, upper) - (uint32)lower;
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[0] = (sint16)position;
    corners[1] = (sint16)((uint32)y + 1);
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[2] = (sint16)position;
    corners[3] = (sint16)((uint32)y + 6);
    brightness = selection < 3 ? arcade_pulse_component(0, half) : half;
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    arcade_sprite_draw(&arcade_icons.buttons[33], ordering, position - 3, (uint32)y + 1, brightness);
    if (left_limit > 0)
    {
        offset = calibration_clamp(left_limit, lower, upper) - (uint32)lower;
        corners[1] = (sint16)((uint32)y + 1);
        corners[0] = (sint16)x;
        position = x + (uint32)arcade_calibration_ratio(offset, range);
        corners[2] = (sint16)(position - 1);
        corners[3] = (sint16)((uint32)y + 6);
        color = arcade_palette_color_get(19, intensity);
        arcade_fill_rect(ordering, corners, color);
    }
    if (right_limit > 0)
    {
        clamped = calibration_clamp(right_limit, lower, upper);
        fraction = arcade_calibration_ratio(clamped - (uint32)lower, range);
        if ((sint32)(256 - fraction) > 0)
        {
            corners[1] = (sint16)((uint32)y + 1);
            position = x + fraction;
            corners[0] = (sint16)(position + 1);
            corners[2] = (sint16)(position - (fraction - 257) - 1);
            corners[3] = (sint16)((uint32)y + 6);
            color = arcade_palette_color_get(19, intensity);
            arcade_fill_rect(ordering, corners, color);
        }
    }
    arcade_font_select(1);
    arcade_text_flags_set(0);
    offset = center - (uint32)lower;
    fraction = arcade_calibration_ratio(offset, range);
    connector_x = (uint32)x + 180;
    center_x = x + fraction;
    corners[0] = (sint16)connector_x;
    corners[2] = (sint16)connector_x;
    corners[1] = (sint16)((uint32)y + 14);
    corners[3] = (sint16)((uint32)y + 12);
    color = arcade_palette_color_get(6, half);
    arcade_line_draw(ordering, corners, color);
    corners[0] = (sint16)connector_x;
    corners[1] = (sint16)((uint32)y + 12);
    corners[2] = (sint16)center_x;
    corners[3] = (sint16)((uint32)y + 12);
    color = arcade_palette_color_get(6, half);
    arcade_line_draw(ordering, corners, color);
    corners[0] = (sint16)center_x;
    corners[1] = (sint16)((uint32)y + 12);
    corners[2] = (sint16)center_x;
    corners[3] = (sint16)((uint32)y + 8);
    color = arcade_palette_color_get(6, half);
    arcade_line_draw(ordering, corners, color);
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[0] = (sint16)position;
    corners[1] = (sint16)((uint32)y + 1);
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[2] = (sint16)position;
    corners[3] = (sint16)((uint32)y + 2);
    color = arcade_palette_color_get(6, intensity);
    arcade_fill_rect(ordering, corners, color);
    arcade_calibration_number(ordering, arcade_strings.center, (uint32)x + 192, (uint32)y + 14, (uint32)center - 128, intensity, selection == 0);
    left_inner = center - (uint32)inner;
    right_inner = center + (uint32)inner;
    arcade_calibration_range_draw(ordering, left_inner, right_inner, lower, upper, x, range, y, 5, intensity);
    arcade_calibration_number(ordering, arcade_strings.idle, (uint32)x + 192, (uint32)y + 30, inner, intensity, selection == 2);
    arcade_calibration_range_draw(ordering, right_inner, center + (uint32)outer, lower, upper, x, range, y, 4, intensity);
    arcade_calibration_range_draw(ordering, center - (uint32)outer, left_inner, lower, upper, x, range, y, 4, intensity);
    arcade_calibration_number(ordering, arcade_strings.maximum, (uint32)x + 192, (uint32)y + 22, outer, intensity, selection == 1);
    corners[0] = (sint16)((uint32)x - 1);
    corners[2] = (sint16)((uint32)x + 257);
    corners[3] = (sint16)((uint32)y + 7);
    corners[1] = (sint16)y;
    color = menu_gray(intensity);
    arcade_outline_draw(ordering, corners, color);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x200));
}

uint32 arcade_pedal_draw(sint32 value, sint32 lower, sint32 upper, sint32 inner, sint32 outer, uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 selection, const char *label)
{
    sint32 half = intensity >> 1, brightness;
    uint32 range, offset, position, color;
    sint16 corners[4];
    FUNCTION_MARKER(0x80027704, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_flags_set(0);
    arcade_text_color_set(arcade_palette_color_get(7, half));
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x, (uint32)y + 9, label, 0, 0);
    if (value < 0)
    {
        arcade_text_color_set(menu_gray(half));
        return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x + 128, (uint32)y + 9, arcade_strings.unavailable, 0, 0);
    }
    range = upper - (uint32)lower;
    offset = calibration_clamp(value, lower, upper) - (uint32)lower;
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[0] = (sint16)position;
    corners[1] = (sint16)((uint32)y + 1);
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    corners[2] = (sint16)position;
    corners[3] = (sint16)((uint32)y + 6);
    brightness = selection < 2 ? arcade_pulse_component(0, half) : half;
    position = x + (uint32)arcade_calibration_ratio(offset, range);
    arcade_sprite_draw(&arcade_icons.buttons[33], ordering, position - 3, (uint32)y + 1, brightness);
    arcade_font_select(1);
    arcade_text_flags_set(0);
    arcade_calibration_range_draw(ordering, 0, inner, lower, upper, x, range, y, 5, intensity);
    arcade_calibration_number(ordering, arcade_strings.idle, (uint32)x + 192, (uint32)y + 17, inner, intensity, selection == 1);
    arcade_calibration_range_draw(ordering, inner, outer, lower, upper, x, range, y, 4, intensity);
    arcade_calibration_number(ordering, arcade_strings.maximum, (uint32)x + 192, (uint32)y + 9, outer, intensity, selection == 0);
    corners[0] = (sint16)x;
    corners[1] = (sint16)((uint32)y + 1);
    corners[2] = (sint16)((uint32)x + 255);
    corners[3] = (sint16)((uint32)y + 6);
    arcade_outline_draw(ordering, corners, 0x02000000);
    corners[0] = (sint16)((uint32)x - 1);
    corners[1] = (sint16)y;
    corners[2] = (sint16)((uint32)x + 257);
    corners[3] = (sint16)((uint32)y + 7);
    color = menu_gray(intensity);
    arcade_outline_draw(ordering, corners, color);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x200));
}

uint32 arcade_calibration_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, RACE_CONTROLS *settings, uint32 player, uint32 enabled)
{
    uint8 *mapping = settings->twist;
    uint32 variant;
    uint32 axis;
    sint32 width;
    const char *text;
    sint32 mode, active, first = -1, second = -1, third = -1;
    sint32 left_limit = -1, right_limit = -1, inner = 0, outer = 1;
    sint32 brightness;
    sint32 difference;
    sint32 distance;
    sint32 numerator;
    sint32 denominator;
    uint32 quotient;
    uint32 result = 7, angle;
    FUNCTION_MARKER(0x80027A3C, "GTOS.EXE");
    arcade_options.enabled = enabled;
    const uint8 *device = arcade_options.device[player];
    mode = arcade_options.calibration;
    variant = arcade_options.variant[player];
    if (mode == 0 || mode == 1)
    {
        first = device[4];
        if (mode == 1)
            left_limit = arcade_options.lower;
        arcade_calibration_value_draw(first, 0, 255, ordering, (uint32)x - 128, (uint32)y + 35, intensity, left_limit);
        arcade_text_color_set(menu_gray(intensity >> 1));
        arcade_font_select(2);
        arcade_text_flags_set(2);
        text = mode == 0 ? arcade_strings.right : arcade_strings.left;
        width = font_string_width_measure(2, text) - (uint32)strlen(text);
        return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (uint32)(width >> 1), (uint32)y + 140, text, 0, 0);
    }
    if (mode == 2)
    {
        left_limit = arcade_options.lower;
        right_limit = arcade_options.upper;
    }
    active = arcade_options.enabled ? selection : -1;
    if (variant == 2)
    {
        if ((uint32)mapping[2] >= 16)
        {
            outer = settings->steering[2];
            first = device[4];
            inner = settings->steering[1];
        }
        axis = mapping[3];
        if (axis > 19)
            game_failure("pedal axis", axis);
        if (axis >= 16)
            second = device[axis - 12];
        axis = mapping[4];
        if (axis > 19)
            game_failure("pedal axis", axis);
        if (axis >= 16)
            third = device[axis - 12];
    }
    arcade_calibration_center_draw(first, 0, 255, settings->steering[0], settings->steering[1], settings->steering[2], ordering, (uint32)x - 128, (uint32)y + 35, intensity, active, left_limit, right_limit);
    arcade_pedal_draw(second, 0, 255, settings->twist_throttle[0], settings->twist_throttle[1], ordering, (uint32)x - 128, (uint32)y + 78, intensity, (uint32)active - 3, arcade_strings.acceleration);
    arcade_pedal_draw(third, 0, 255, settings->twist_brake[0], settings->twist_brake[1], ordering, (uint32)x - 128, (uint32)y + 108, intensity, (uint32)active - 5, race_strings.brakes);
    if (arcade_options.enabled)
    {
        arcade_font_select(1);
        arcade_text_flags_set(0);
        brightness = intensity >> 1;
        if (selection == 7)
            brightness = arcade_pulse_component(0, brightness);
        arcade_text_color_set(arcade_palette_color_get(6, brightness));
        width = font_string_width_measure(1, race_strings.exit_race) - (uint32)strlen(race_strings.exit_race);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (uint32)(width >> 1) + 64, (uint32)y + 24, race_strings.exit_race, 0, 0);
    }
    if (active >= 0)
    {
        arcade_font_select(1);
        arcade_text_color_set(menu_gray(intensity >> 1));
        static const char *const instructions[] = {arcade_strings.steering_center, arcade_strings.steering_max, arcade_strings.steering_idle, arcade_strings.throttle_max, arcade_strings.throttle_idle, arcade_strings.brake_max, arcade_strings.brake_idle, arcade_strings.exit_menu};
        if (active >= 8)
            game_failure("calibration step", active);
        text = instructions[active];
        width = font_string_width_measure(1, text) - (uint32)strlen(text);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (uint32)(width >> 1), (uint32)y + 146, text, 0, 0);
    }
    if (!arcade_options.enabled)
        return 7;
    if (active != 7)
    {
        arcade_text_color_set(arcade_palette_color_get(7, intensity >> 1));
        arcade_font_select(1);
        arcade_text_flags_set(0);
        width = font_string_width_measure(1, arcade_strings.set_position) - (uint32)strlen(arcade_strings.set_position);
        result = font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (uint32)(width >> 1), (uint32)y + 8, arcade_strings.set_position, 0, 0);
    }
    if (first < 0)
        return result;
    difference = first - (uint32)settings->steering[0];
    angle = 0x800;
    if (outer != inner)
    {
        distance = difference < 0 ? 0 - (uint32)difference : difference;
        distance = calibration_clamp(distance, inner, outer);
        numerator = (distance - (uint32)inner) << 10;
        denominator = outer - (uint32)inner;
        if (!denominator)
            arithmetic_failure(7);
        if (denominator == -1 && numerator == -2147483647 - 1)
            arithmetic_failure(6);
        quotient = numerator / denominator;
        angle = difference < 0 ? quotient + 0x800 : 0x800 - quotient;
    }
    return arcade_scene_model_draw(ordering, x, (uint32)y + 32, 0xE00, 0, 0, 0, 0x800 - angle, 0, 0, 0, 0x8000, 0x8000, &car_models[0], 0x15, 0x4018, 0x1D, 0x7C38, 0x1C2, 0x40, 0x40);
}
