#include <stdio.h>
#include <string.h>

#include "arcade_controls.h"
#include "arcade_calibration.h"
#include "arcade_display.h"
#include "arcade_interface.h"
#include "arcade_scenes.h"
#include "game_state.h"

sint32 twist_action_expand(sint32 mode)
{
    FUNCTION_MARKER(0x8002460C, "GTOS.EXE");
    if (mode == 14)
        return 17;
    if (mode == 15)
        return 18;
    if (mode == 10)
        return 19;
    return mode;
}

sint32 twist_action_fold(sint32 mode)
{
    FUNCTION_MARKER(0x80024660, "GTOS.EXE");
    if (mode == 18)
        return 15;
    if (mode == 17)
        return 14;
    if (mode == 19)
        return 10;
    return mode;
}

uint32 arcade_buttons_reset(RACE_CONTROLS *settings, sint32 kind)
{
    FUNCTION_MARKER(0x800246B4, "GTOS.EXE");
    RACE_CONTROLS defaults = {0};
    const uint8 *source;
    uint32 first;
    frame_defaults(&defaults);
    if (!kind)
    {
        source = defaults.digital;
        memcpy(settings->digital, source, sizeof(defaults.digital));
    }
    else if (kind == 1)
    {
        source = defaults.analog;
        memcpy(settings->analog, source, sizeof(defaults.analog));
    }
    else if (kind == 2)
    {
        source = defaults.twist;
        memcpy(settings->twist, source, sizeof(defaults.twist));
    }
    else
        return kind < 2 ? 1 : 2;
    memcpy(&first, source, sizeof(first));
    return first;
}

uint32 digital_binding_replace(uint32 original, uint32 replacement, uint8 *mapping)
{
    uint32 result;
    FUNCTION_MARKER(0x80024790, "GTOS.EXE");
    result = mapping[3];
    if (result == original)
    {
        mapping[3] = (uint8)replacement;
        return result;
    }
    result = mapping[4];
    if (result == original)
    {
        mapping[4] = (uint8)replacement;
        return result;
    }
    result = mapping[5];
    if (result == original)
    {
        mapping[5] = (uint8)replacement;
        return result;
    }
    result = mapping[8];
    if (result == original)
    {
        mapping[8] = (uint8)replacement;
        return result;
    }
    result = mapping[6];
    if (result == original)
    {
        mapping[6] = (uint8)replacement;
        return result;
    }
    result = mapping[7];
    if (result == original)
    {
        mapping[7] = (uint8)replacement;
        return result;
    }
    result = mapping[0];
    if (result == original)
    {
        mapping[0] = (uint8)replacement;
        return result;
    }
    result = mapping[1];
    if (result == original)
        mapping[1] = (uint8)replacement;
    return result;
}

sint32 digital_binding_assign(sint32 button, sint32 action, uint8 *mapping)
{
    uint32 offset;
    sint32 result = 1;
    FUNCTION_MARKER(0x80024854, "GTOS.EXE");
    switch (button)
    {
        case 3:
            offset = 3;
            break;
        case 4:
            offset = 4;
            break;
        case 5:
            offset = 5;
            break;
        case 6:
            offset = 8;
            break;
        case 7:
            offset = 6;
            break;
        case 8:
            offset = 7;
            break;
        case 9:
            offset = 0;
            break;
        case 10:
            offset = 1;
            break;
        default:
            result = 0;
            break;
    }
    if (result)
    {
        digital_binding_replace(action, mapping[offset], mapping);
        mapping[offset] = (uint8)action;
    }
    printf("push %d::%d\n", button, action);
    return result;
}

sint32 analog_preset_change(sint32 kind, sint32 direction, RACE_CONTROLS *settings)
{
    static const uint8 axes[9] = {254, 17, 16, 19, 18, 17, 16, 19, 18};
    static const uint8 throttle[9][2] = {
        {0,   0  },
        {8,   91 },
        {8,   91 },
        {8,   91 },
        {8,   91 },
        {165, 247},
        {165, 247},
        {165, 247},
        {165, 247},
    };
    static const uint8 brake[9][2] = {
        {0,   0  },
        {165, 247},
        {165, 247},
        {165, 247},
        {165, 247},
        {8,   91 },
        {8,   91 },
        {8,   91 },
        {8,   91 },
    };
    uint32 mode, index;
    uint8 updated;
    FUNCTION_MARKER(0x8002499C, "GTOS.EXE");
    if (kind == 2)
    {
        mode = settings->analog[2];
        if (mode == 7)
        {
            if (direction == -2)
                settings->analog[2] = (uint8)18;
            else if (direction == -1)
                settings->analog[2] = (uint8)16;
        }
        else if (mode == 16)
        {
            if (direction == -2)
                settings->analog[2] = (uint8)7;
            else if (direction == -1)
                settings->analog[2] = (uint8)18;
        }
        else if (mode == 18)
        {
            if (direction == -2)
                settings->analog[2] = (uint8)16;
            else if (direction == -1)
                settings->analog[2] = (uint8)7;
        }
        else
            settings->analog[2] = (uint8)18;
        return 1;
    }
    if (kind < 3 || kind > 4)
        return 0;
    mode = settings->analog[3];
    if (mode < 16)
    {
        settings->saved_buttons = (uint8)(mode << 4 | settings->analog[4]);
        if (direction == -2)
            settings->preset = (uint8)1;
        else if (direction == -1)
            settings->preset = (uint8)8;
        index = settings->preset;
    }
    else
    {
        if (direction == -2)
        {
            updated = settings->preset + 1;
            settings->preset = updated;
            if (updated >= 9)
                settings->preset = (uint8)0;
        }
        else if (direction == -1)
            settings->preset = (uint8)(settings->preset - 1);
        index = settings->preset;
        if (!index)
        {
            settings->analog[4] = (uint8)(settings->saved_buttons & 15);
            settings->analog[3] = (uint8)(settings->saved_buttons >> 4);
            return 1;
        }
    }
    if (index >= 9)
        game_failure("analog preset", index);
    settings->analog[3] = settings->analog[4] = axes[index];
    for (uint32 i = 0; i < 2; ++i)
    {
        settings->analog_throttle[i] = throttle[index][i];
        settings->analog_brake[i] = brake[index][i];
    }
    return 1;
}

uint32 analog_binding_replace(uint32 original, uint32 replacement, RACE_CONTROLS *settings)
{
    uint32 upper, lower, result;
    FUNCTION_MARKER(0x80024C20, "GTOS.EXE");
    if ((uint32)settings->analog[3] >= 16)
    {
        upper = (uint32)settings->saved_buttons >> 4;
        lower = settings->saved_buttons & 15;
        if (upper == original)
        {
            result = lower | replacement << 4;
            settings->saved_buttons = (uint8)result;
            return result;
        }
        if (lower == original)
        {
            result = upper << 4 | replacement;
            settings->saved_buttons = (uint8)result;
            return result;
        }
    }
    else
    {
        if ((uint32)settings->analog[3] == original)
        {
            settings->analog[3] = (uint8)replacement;
            return 1;
        }
        result = settings->analog[4];
        if (result == original)
        {
            settings->analog[4] = (uint8)replacement;
            return result;
        }
    }
    result = settings->analog[5];
    if (result == original)
    {
        settings->analog[5] = (uint8)replacement;
        return result;
    }
    result = settings->analog[8];
    if (result == original)
    {
        settings->analog[8] = (uint8)replacement;
        return result;
    }
    result = settings->analog[6];
    if (result == original)
    {
        settings->analog[6] = (uint8)replacement;
        return result;
    }
    result = settings->analog[7];
    if (result == original)
    {
        settings->analog[7] = (uint8)replacement;
        return result;
    }
    result = settings->analog[0];
    if (result == original)
    {
        settings->analog[0] = (uint8)replacement;
        return result;
    }
    result = settings->analog[1];
    if (result == original)
        settings->analog[1] = (uint8)replacement;
    return result;
}

sint32 analog_binding_assign(sint32 button, sint32 action, RACE_CONTROLS *settings)
{
    uint32 offset, upper, lower;
    sint32 result = 1;
    FUNCTION_MARKER(0x80024D30, "GTOS.EXE");
    switch (button)
    {
        case 3:
            offset = 3;
            break;
        case 4:
            offset = 4;
            break;
        case 5:
            offset = 5;
            break;
        case 6:
            offset = 8;
            break;
        case 7:
            offset = 6;
            break;
        case 8:
            offset = 7;
            break;
        case 9:
            offset = 0;
            break;
        case 10:
            offset = 1;
            break;
        default:
            result = 0;
            break;
    }
    if (result)
    {
        if ((button == 3 || button == 4) && settings->analog[3] >= 16)
        {
            upper = settings->saved_buttons >> 4;
            lower = settings->saved_buttons & 15;
            settings->preset = (uint8)0;
            settings->analog[3] = (uint8)upper;
            settings->analog[4] = (uint8)lower;
        }
        analog_binding_replace(action, settings->analog[offset], settings);
        settings->analog[offset] = (uint8)action;
    }
    printf("push %d::%d\n", button, action);
    return result;
}

sint32 twist_steering_change(sint32 kind, sint32 direction, uint8 *mapping)
{
    FUNCTION_MARKER(0x80024EB8, "GTOS.EXE");
    if (kind != 2)
        return 0;
    mapping[2] = (uint8)((uint32)mapping[2] == 16 ? 7 : 16);
    return 1;
}

uint32 twist_binding_replace(sint32 original, sint32 replacement, uint8 *mapping)
{
    uint32 previous, result;
    FUNCTION_MARKER(0x80024F00, "GTOS.EXE");
    previous = mapping[3];
    if (previous == twist_action_expand(original))
    {
        result = twist_action_expand(replacement);
        mapping[3] = (uint8)result;
        return result;
    }
    previous = mapping[4];
    if (previous == twist_action_expand(original))
    {
        result = twist_action_expand(replacement);
        mapping[4] = (uint8)result;
        return result;
    }
    result = mapping[5];
    if (result == original)
    {
        mapping[5] = (uint8)replacement;
        return result;
    }
    result = mapping[8];
    if (result == original)
    {
        mapping[8] = (uint8)replacement;
        return result;
    }
    result = mapping[6];
    if (result == original)
    {
        mapping[6] = (uint8)replacement;
        return result;
    }
    result = mapping[7];
    if (result == original)
    {
        mapping[7] = (uint8)replacement;
        return result;
    }
    result = mapping[0];
    if (result == original)
    {
        mapping[0] = (uint8)replacement;
        return result;
    }
    result = mapping[1];
    if (result == original)
        mapping[1] = (uint8)replacement;
    return result;
}

sint32 twist_binding_assign(sint32 button, sint32 action, uint8 *mapping)
{
    uint32 offset;
    sint32 previous, result = 1;
    FUNCTION_MARKER(0x80025010, "GTOS.EXE");
    switch (button)
    {
        case 3:
            offset = 3;
            break;
        case 4:
            offset = 4;
            break;
        case 5:
            offset = 5;
            break;
        case 6:
            offset = 8;
            break;
        case 7:
            offset = 6;
            break;
        case 8:
            offset = 7;
            break;
        case 9:
            offset = 0;
            break;
        case 10:
            offset = 1;
            break;
        default:
            result = 0;
            break;
    }
    if (result)
    {
        previous = mapping[offset];
        if (button == 3 || button == 4)
            previous = twist_action_fold(previous);
        twist_binding_replace(action, previous, mapping);
        if (button == 3 || button == 4)
            mapping[offset] = (uint8)twist_action_expand(action);
        else
            mapping[offset] = (uint8)action;
    }
    printf("push %d::%d\n", button, action);
    return result;
}

sint32 arcade_button_action(const PAD_STATE *input)
{
    sint32 action = 0;
    FUNCTION_MARKER(0x80025180, "GTOS.EXE");
    if (input->held & 8)
    {
        action = (uint32)input->pressed >> 2 & 4;
        if (input->pressed & 0x40)
            action = 6;
        if (input->pressed & 0x80)
            action = 7;
        if (input->pressed & 0x20)
            action = 5;
    }
    else
    {
        if (input->pressed & 0x80)
            action = -1;
        if (input->pressed & 0x20)
            action = -2;
        if (input->pressed & 0x1000)
            action = 12;
        if (input->pressed & 0x8000)
            action = 15;
        if (input->pressed & 0x4000)
            action = 14;
        if (input->pressed & 0x2000)
            action = 13;
        if (input->pressed & 0x400)
            action = 10;
        if (input->pressed & 0x100)
            action = 8;
        if (input->pressed & 0x800)
            action = 11;
        if (input->pressed & 0x200)
            action = 9;
    }
    return action;
}

void arcade_settings_input(sint32 row, const PAD_STATE *input, uint32 player, RACE_CONTROLS *settings)
{
    uint32 variant;
    sint32 action, result;
    FUNCTION_MARKER(0x8002524C, "GTOS.EXE");
    variant = arcade_options.variant[player];
    if (!row)
        return;
    action = arcade_button_action(input);
    if (row == 1)
    {
        if ((uint32)action - 13 < 2)
        {
            arcade_buttons_reset(settings, variant);
            arcade_ui_effect_play(5);
        }
        return;
    }
    if (!variant)
    {
        if (action <= 0)
            return;
        result = digital_binding_assign(row, action, settings->digital);
    }
    else if (variant == 1)
    {
        if (!action)
            return;
        if (action < 0)
        {
            if (analog_preset_change(row, action, settings))
                arcade_ui_effect_play(5);
            return;
        }
        result = analog_binding_assign(row, action, settings);
    }
    else if (variant == 2)
    {
        if (!action)
            return;
        if (action < 0)
        {
            if (twist_steering_change(row, action, settings->twist))
                arcade_ui_effect_play(5);
            return;
        }
        result = twist_binding_assign(row, action, settings->twist);
    }
    else
        return;
    arcade_ui_effect_play(result ? 5 : 6);
}

uint32 arcade_device_detect(const uint8 *device, uint32 player)
{
    uint32 type, result = 3;
    FUNCTION_MARKER(0x800253A4, "GTOS.EXE");
    arcade_options.device[player] = device;
    if (!device[0])
    {
        type = device[1] & 0xF0;
        if (type == 0x40)
        {
            arcade_options.variant[player] = 0;
            return 3;
        }
        if (type == 0x20)
            result = 2;
        else if (type == 0x50 || type == 0x70)
            result = 1;
    }
    arcade_options.variant[player] = result;
    return result;
}

uint32 arcade_binding_marker_draw(sint32 mode, uint8 *ordering, uint32 x, uint32 base_y, uint32 row_y, sint32 intensity, sint32 variant, sint32 line_intensity, uint32 side)
{
    sint16 corners[4];
    const MENU_SPRITE *sprite;
    uint32 color;
    sint32 width;
    uint32 pulse;
    uint32 start_x;
    uint32 end_x;
    uint32 half_width;
    sint32 span;
    FUNCTION_MARKER(0x80025444, "GTOS.EXE");
    if (!variant)
    {
        if (mode != 7)
            return 7;
        goto text_mode;
    }
    if (variant == 1)
    {
        if (mode == 7)
            goto text_hints;
        if (mode != 16 && mode != 18)
            return mode < 17 ? 7 : 18;
        if (arcade_navigation.visible && arcade_options.enabled)
        {
            arcade_triangle_left(ordering, x - 16, row_y + 7, arcade_palette_color_get(0, 255));
            arcade_triangle_right(ordering, x + 32, row_y + 7, arcade_palette_color_get(0, 255));
        }
        sprite = mode == 16 ? &arcade_icons.buttons[17] : &arcade_icons.buttons[11];
        arcade_sprite_draw(sprite, ordering, x - 8, row_y, intensity >> 1);
        pulse = arcade_pulse_component(0, intensity >> 2);
        if (side)
        {
            arcade_sprite_draw(&arcade_icons.buttons[32], ordering, x + (mode == 16 ? 44 : 27), base_y + 182, pulse);
            corners[0] = (sint16)(x + 32);
            corners[1] = (sint16)(row_y + 7);
            start_x = x + 56;
            corners[2] = (sint16)start_x;
            corners[3] = (sint16)(row_y + 7);
            color = arcade_palette_color_get(6, line_intensity);
            arcade_line_draw(ordering, corners, color);
            end_x = x + (mode == 16 ? 48 : 31);
        }
        else
        {
            arcade_sprite_draw(&arcade_icons.buttons[32], ordering, (mode == 16 ? x - 16 : x - 33), base_y + 182, pulse);
            corners[0] = (sint16)(x - 16);
            corners[1] = (sint16)(row_y + 7);
            start_x = x - 40;
            corners[2] = (sint16)start_x;
            corners[3] = (sint16)(row_y + 7);
            color = arcade_palette_color_get(6, line_intensity);
            arcade_line_draw(ordering, corners, color);
            end_x = mode == 16 ? x - 12 : x - 29;
        }
        corners[0] = (sint16)start_x;
        corners[1] = (sint16)(row_y + 7);
        corners[2] = (sint16)end_x;
        corners[3] = (sint16)(base_y + 186);
        color = arcade_palette_color_get(6, line_intensity);
        return arcade_line_draw(ordering, corners, color);
    }
    if (variant != 2)
        return 7;
    if (mode == 7)
        goto text_hints;
    if (mode != 16)
        return 16;
    if (arcade_navigation.visible && arcade_options.enabled)
    {
        arcade_triangle_left(ordering, x - 16, row_y + 7, arcade_palette_color_get(0, 255));
        arcade_triangle_right(ordering, x + 32, row_y + 7, arcade_palette_color_get(0, 255));
    }
    return arcade_sprite_draw(&arcade_icons.buttons[24], ordering, x - 8, row_y, intensity >> 1);

text_hints:;
    if (arcade_navigation.visible && arcade_options.enabled)
    {
        width = font_string_width_measure(2, arcade_strings.digital) - (uint32)strlen(arcade_strings.digital);
        color = arcade_palette_color_get(0, 255);
        span = (width >> 1) + 12;
        arcade_triangle_left(ordering, x - span, row_y + 7, color);
        arcade_triangle_right(ordering, x + span + 16, row_y + 7, arcade_palette_color_get(0, 255));
    }
text_mode:
    arcade_font_select(2);
    arcade_text_color_set(menu_gray(intensity >> 1));
    width = font_string_width_measure(2, arcade_strings.digital) - (uint32)strlen(arcade_strings.digital);
    half_width = width >> 1;
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - half_width + 12, row_y, arcade_strings.digital, 0, 1);
    return arcade_sprite_draw(&arcade_icons.buttons[23], ordering, x - half_width - 4, row_y, intensity >> 1);
}

uint32 arcade_binding_axis_draw(sint32 mode, uint8 *ordering, uint32 x, uint32 base_y, uint32 row_y, sint32 intensity, sint32 variant, uint32 side)
{
    sint16 corners[4];
    uint32 start_x, end_x, color, pulse;
    FUNCTION_MARKER(0x80025A04, "GTOS.EXE");
    if (variant != 1)
        return variant;
    if (mode < 16)
        return 1;
    if (mode >= 20)
        return 0;
    start_x = side ? x + 40 : x - 24;
    if (mode < 18)
        end_x = side ? x + 48 : x - 12;
    else
        end_x = side ? x + 31 : x - 29;
    corners[0] = (sint16)start_x;
    corners[1] = (sint16)(row_y + 16);
    corners[2] = (sint16)end_x;
    corners[3] = (sint16)(base_y + 186);
    pulse = arcade_pulse_component(0, intensity >> 1);
    arcade_sprite_draw(&arcade_icons.buttons[32], ordering, end_x - 4, base_y + 182, pulse);
    color = arcade_palette_color_get(6, intensity);
    arcade_line_draw(ordering, corners, color);
    corners[0] = (sint16)(side ? x + 32 : x - 16);
    corners[1] = (sint16)(row_y + 16);
    corners[2] = (sint16)start_x;
    corners[3] = (sint16)(row_y + 16);
    color = arcade_palette_color_get(6, intensity);
    return arcade_line_draw(ordering, corners, color);
}

uint32 arcade_button_symbol_draw(sint32 action, uint8 *ordering, uint32 x, uint32 y, sint32 intensity, sint32 variant, sint32 preset, uint32 side)
{
    const MENU_SPRITE *sprite;
    uint32 index, palette = 3, draw_x = x;
    const char *text;
    FUNCTION_MARKER(0x80025B90, "GTOS.EXE");
    if (variant != 2)
    {
        if ((uint32)action - 4 >= 16)
            return ((uint32)action - 4) << 2;
        switch (action)
        {
            case 4:
                index = 18;
                break;
            case 5:
                index = 21;
                break;
            case 6:
                index = 19;
                break;
            case 7:
                index = 20;
                break;
            case 8:
                index = 29;
                draw_x -= 8;
                break;
            case 9:
                index = 31;
                draw_x -= 8;
                break;
            case 10:
                index = 28;
                draw_x -= 8;
                break;
            case 11:
                index = 30;
                draw_x -= 8;
                break;
            case 12:
                index = 2;
                break;
            case 13:
                index = 3;
                break;
            case 14:
                index = 0;
                break;
            case 15:
                index = 1;
                break;
            case 16:
                index = preset < 5 ? side + 14 : 15 - side;
                draw_x -= 8;
                break;
            case 17:
                index = preset < 5 ? side + 12 : 13 - side;
                draw_x -= 8;
                break;
            case 18:
                index = preset < 5 ? side + 8 : 9 - side;
                draw_x -= 8;
                break;
            case 19:
                index = preset < 5 ? side + 6 : 7 - side;
                draw_x -= 8;
                break;
        }
        sprite = &arcade_icons.buttons[index];
        return arcade_sprite_draw(sprite, ordering, draw_x, y, intensity >> 1);
    }
    if ((uint32)action - 4 >= 16)
        return 0;
    switch (action)
    {
        case 4:
            index = 18;
            break;
        case 5:
            index = 21;
            break;
        case 6:
            index = 19;
            break;
        case 7:
            index = 20;
            break;
        case 14:
        case 17:
            index = 4;
            break;
        case 15:
        case 18:
            index = 5;
            break;
        case 8:
            text = "L2";
            goto text_symbol;
        case 9:
            text = "R2";
            goto text_symbol;
        case 10:
        case 19:
            text = "L";
            goto text_symbol;
        case 11:
            text = "R";
            goto text_symbol;
        case 12:
            text = "B";
            palette = 5;
            goto text_symbol;
        case 13:
            text = "A";
            palette = 5;
            goto text_symbol;
        case 16:
            return 0x80025E24;
    }
    sprite = &arcade_icons.buttons[index];
    return arcade_sprite_draw(sprite, ordering, x, y, intensity >> 1);
text_symbol:
    arcade_font_select(2);
    arcade_text_color_set(arcade_palette_color_get(palette, intensity >> 1));
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x + 4, y, text, 0, 1);
}

uint32 arcade_buttons_draw(uint8 *ordering, uint32 x, uint32 base_y, sint32 intensity, const MENU_LAYOUT_ROWS *rows, RACE_CONTROLS *settings, uint32 player, sint32 selected, uint32 reserved, uint32 enabled)
{
    sint32 levels[11];
    uint32 offsets[8] = {3, 4, 5, 8, 6, 7, 0, 1};
    uint8 *mapping;
    uint32 variant;
    uint32 preset = 0;
    uint32 index;
    sint32 width;
    sint32 active, row_y, arrow_y, text_x;
    FUNCTION_MARKER(0x80025E48, "GTOS.EXE");
    variant = arcade_options.variant[player];
    arcade_options.enabled = enabled;
    for (index = 0; index < 11; ++index)
    {
        active = arcade_options.enabled;
        levels[index] = intensity;
        if (index == selected && active)
            levels[index] = arcade_pulse_component(0, intensity);
    }
    if (!variant)
        levels[2] >>= 1;
    if (variant == 1)
    {
        mapping = settings->analog;
        preset = settings->preset;
        if (arcade_navigation.visible && arcade_options.enabled)
        {
            arrow_y = rows->y[3] + 16;
            arcade_triangle_left(ordering, x - 16, arrow_y, arcade_palette_color_get(0, intensity));
            arcade_triangle_right(ordering, x + 32, arrow_y, arcade_palette_color_get(0, intensity));
        }
    }
    else if (!variant)
        mapping = settings->digital;
    else if (variant == 2)
        mapping = settings->twist;
    else
        goto banner;
    if (arcade_options.enabled)
    {
        arcade_font_select(1);
        arcade_text_color_set(menu_gray(levels[0] >> 1));
        width = font_string_width_measure(1, race_strings.exit_race) - (uint32)strlen(race_strings.exit_race);
        text_x = x - (width >> 1) + 4;
        row_y = rows->y[2] - 20;
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), text_x, row_y, race_strings.exit_race, 0, 1);
        arcade_text_color_set(menu_gray(levels[1] >> 1));
        width = font_string_width_measure(1, arcade_strings.defaults) - (uint32)strlen(arcade_strings.defaults);
        text_x = x - (width >> 1) + 4;
        row_y = rows->y[2] - 12;
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), text_x, row_y, arcade_strings.defaults, 0, 1);
    }
    arcade_binding_marker_draw(mapping[2], ordering, x, base_y, rows->y[2], levels[2], variant, intensity >> 1, player);
    for (index = 0; index < 8; ++index)
    {
        arcade_button_symbol_draw(mapping[offsets[index]], ordering, x, rows->y[3 + index], levels[index + 3], variant, preset, index == 1);
    }
    arcade_binding_axis_draw(mapping[3], ordering, x, base_y, rows->y[3], intensity >> 1, variant, player);
banner:
    if (variant < 3)
        return arcade_sprite_draw(&arcade_icons.buttons[25 + variant], ordering, player ? x + 8 : x - 52, base_y + 162, intensity >> 2);
    return intensity >> 2;
}

sint32 arcade_binding_move_mode(sint32 selection, const PAD_STATE *input, uint32 reserved, RACE_CONTROLS *settings, sint32 mode)
{
    uint32 first, second, third, buttons;
    FUNCTION_MARKER(0x8002648C, "GTOS.EXE");
    first = settings->twist[2];
    second = settings->twist[3];
    third = settings->twist[4];
    if (mode >= 0 && mode < 2)
        return selection;
    buttons = input->pressed;
    buttons |= input->repeated;
    if (buttons & 16)
    {
        arcade_ui_effect_play(0);
        selection = (uint32)selection - 1;
        switch (selection)
        {
            case -1:
                return 7;
            case 7:
                selection = 5;
                goto left_third;
            case 5:
            case 6:
            left_third:
                if (third >= 16)
                    return selection;
                selection = 4;
                goto left_second;
            case 3:
            case 4:
            left_second:
                if (second >= 16)
                    return selection;
                selection = 1;
                goto left_first;
            case 0:
            case 1:
            case 2:
            left_first:
                return first < 16 ? 7 : selection;
            default:
                return selection;
        }
    }
    if (!(buttons & 64))
        return selection;
    arcade_ui_effect_play(0);
    selection = (uint32)selection + 1;
    switch (selection)
    {
        case 8:
            selection = 0;
            goto right_first;
        case 0:
        case 1:
        case 2:
        right_first:
            if (first >= 16)
                return selection;
            selection = 3;
            goto right_second;
        case 3:
        case 4:
        right_second:
            if (second >= 16)
                return selection;
            selection = 5;
            goto right_third;
        case 5:
        case 6:
        right_third:
            return third < 16 ? 7 : selection;
        default:
            return selection;
    }
}

sint32 arcade_binding_move(sint32 selection, const PAD_STATE *input, uint32 reserved, RACE_CONTROLS *settings)
{
    FUNCTION_MARKER(0x80026484, "GTOS.EXE");
    return arcade_binding_move_mode(selection, input, reserved, settings, arcade_options.calibration);
}

sint32 arcade_binding_input(sint32 selection, const PAD_STATE *input, const PAD_STATE *alternate, uint32 player, RACE_CONTROLS *settings)
{
    uint8 *mapping, *range;
    uint32 variant, mode, buttons, pressed, axis, lower_byte;
    sint32 sample, lower, upper, value, result = 0, apply = 0, reconcile = 0, difference;
    FUNCTION_MARKER(0x800265CC, "GTOS.EXE");
    variant = arcade_options.variant[player];
    const uint8 *device = arcade_options.device[player];
    mapping = settings->twist;
    if ((uint32)arcade_options.calibration < 2)
    {
        buttons = input->pressed;
        buttons |= alternate->pressed;
        if (buttons & 0x9000)
        {
            arcade_ui_effect_play(3);
            arcade_options.calibration = 3;
            return -1;
        }
    }
    pressed = input->pressed;
    if (variant != 2)
    {
        arcade_ui_effect_play(6);
        arcade_options.calibration = 3;
        return -1;
    }
    axis = mapping[2];
    mode = arcade_options.calibration;
    if (mode < 2 && (axis < 16 || axis > 19))
        game_failure("steering axis", axis);
    sample = mode < 2 ? device[axis - 12] : 0;
    if (!mode)
    {
        if (!(pressed & 0x800))
            return 0;
        arcade_ui_effect_play(5);
        arcade_options.lower = sample;
        arcade_options.calibration = 1;
        return 0;
    }
    if (mode == 1)
    {
        if (!(pressed & 0x800))
            return 0;
        arcade_ui_effect_play(5);
        lower_byte = arcade_options.lower;
        arcade_options.upper = sample;
        lower = calibration_min(lower_byte, sample);
        upper = calibration_max(arcade_options.lower, arcade_options.upper);
        arcade_options.lower = lower;
        arcade_options.upper = upper;
        arcade_options.calibration = 2;
        reconcile = 1;
    }
    else
    {
        if (selection >= 0 && selection <= 2)
            axis = mapping[2];
        else if (selection == 3 || selection == 4)
            axis = mapping[3];
        else if (selection == 5 || selection == 6)
            axis = mapping[4];
        else
            axis = 0;
        if (axis >= 16 && pressed & 0x800)
        {
            apply = 1;
            if (axis > 19)
                game_failure("calibration axis", axis);
            sample = device[axis - 12];
        }
        buttons = input->pressed;
        buttons |= input->repeated;
        pressed = alternate->pressed;
        pressed |= alternate->repeated;
        buttons |= pressed;
        switch (selection)
        {
            case 0:
                lower = calibration_max(64, arcade_options.lower);
                upper = calibration_min(192, arcade_options.upper);
                value = calibration_adjust(settings->steering[0], lower, upper, buttons & 0x80, buttons & 0x20);
                settings->steering[0] = (uint8)value;
                if (apply)
                {
                    arcade_ui_effect_play(5);
                    settings->steering[0] = (uint8)calibration_clamp(sample, lower, upper);
                }
                reconcile = 1;
                break;
            case 1:
                value = settings->steering[2];
                value = calibration_adjust(value, settings->steering[1], 127, buttons & 0x80, buttons & 0x20);
                settings->steering[2] = (uint8)value;
                if (apply)
                {
                    arcade_ui_effect_play(5);
                    difference = sample - settings->steering[0];
                    if (difference < 0)
                        difference = -difference;
                    settings->steering[2] = (uint8)calibration_clamp(difference, settings->steering[1], 127);
                }
                reconcile = 1;
                break;
            case 2:
                value = settings->steering[1];
                value = calibration_adjust(value, 0, settings->steering[2], buttons & 0x80, buttons & 0x20);
                settings->steering[1] = (uint8)value;
                if (apply)
                {
                    arcade_ui_effect_play(5);
                    difference = sample - settings->steering[0];
                    if (difference < 0)
                        difference = -difference;
                    settings->steering[1] = (uint8)calibration_clamp(difference, 0, settings->steering[2]);
                }
                reconcile = 1;
                break;
            case 3:
            case 5:
                range = selection == 3 ? settings->twist_throttle : settings->twist_brake;
                value = range[1];
                value = calibration_adjust(value, range[0] + 1, 255, buttons & 0x80, buttons & 0x20);
                range[1] = (uint8)value;
                if (apply)
                {
                    arcade_ui_effect_play(5);
                    range[1] = (uint8)calibration_clamp(sample, range[0] + 1, 255);
                }
                break;
            case 4:
            case 6:
                range = selection == 4 ? settings->twist_throttle : settings->twist_brake;
                value = range[0];
                value = calibration_adjust(value, 1, range[1] - 1, buttons & 0x80, buttons & 0x20);
                range[0] = (uint8)value;
                if (apply)
                {
                    arcade_ui_effect_play(5);
                    range[0] = (uint8)calibration_clamp(sample, 1, range[1] - 1);
                }
                break;
            case 7:
                pressed = input->pressed;
                pressed |= alternate->pressed;
                if (pressed & 0x6000)
                {
                    arcade_ui_effect_play(5);
                    result = -1;
                    arcade_options.calibration = 3;
                }
                break;
        }
    }
    if (reconcile)
    {
        steering_limits_apply(settings->steering, arcade_options.lower, arcade_options.upper);
    }
    return result;
}

sint32 arcade_controls_initialize(RACE_CONTROLS *controls)
{
    FUNCTION_MARKER(0x80029AAC, "GTOS.EXE");
    return frame_defaults(controls);
}
