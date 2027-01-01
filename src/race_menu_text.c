#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "xport_trace.h"
#include "game_services.h"
#include "arcade_interface.h"
#include "arcade_scenes.h"

static sint32 status_text_center(sint32 x, sint32 width)
{
    return x - (uint32)(width >> 1) + 160;
}

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8003CD50 */
uint32 menu_status_text_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    const char *first_text = race_strings.new_car, *second_text = race_strings.check_garage;
    const MACHINE_REQUEST *context = menu_effects.machine_request;
    sint32 half_intensity, palette, width;
    if (context->mode == 1)
    {
        first_text = race_strings.bonus_item;
        second_text = "";
    }
    text_font(3);
    text_flags_set(0);
    context = menu_effects.machine_request;
    half_intensity = intensity >> 1;
    palette = (sint32)context->highlight ? 3 : 2;
    race_text_color_set(menu_palette_color_get(palette, half_intensity));
    width = font_string_width_measure(3, first_text);
    font_string_draw(ordering, status_text_center(x, width), y + 96u, first_text);
    text_font(2);
    race_text_color_set(menu_gray((uint8)half_intensity));
    width = font_string_width_measure(2, second_text);
    font_string_draw(ordering, status_text_center(x, width), y + 124u, second_text);
    context = menu_effects.machine_request;
    if ((sint8)context->phase >= 60)
    {
        text_font(2);
        race_text_color_set(menu_pulse_color_calculate(half_intensity));
        width = font_string_width_measure(2, race_strings.press_button);
        font_string_draw(ordering, status_text_center(x, width), y + 204u, race_strings.press_button);
    }
    return 0;
}

/* GTMAIN.EXE 80043CB0 */
uint32 menu_decimal_draw(uint8 *ordering, sint32 x, sint32 y, sint32 value, sint32 precision, uint32 suffix, uint8 intensity, uint32 style)
{
    char digits[132], *end = digits + 130, *cursor;
    uint32 count = 0, descriptor = 0, icon_x = x;
    uint32 color = intensity | (uint32)intensity << 8 | (uint32)intensity << 16 | 0x01000000;
    sint32 quotient;
    uint32 draw_x = x;
    const char *text;
    FUNCTION_MARKER(0x80043CB0, "GTMAIN.EXE");
    if (precision > 127)
        game_failure("decimal precision", precision);
    end[1] = 0;
    while (precision < 0)
    {
        ++precision;
        value = (uint32)value * 10;
    }
    cursor = end;
    do
    {
        quotient = value / 10;
        precision = (uint32)precision - 1;
        *cursor = (char)((uint32)value + 48 - (uint32)quotient * 10);
        value = quotient;
        if (!precision)
        {
            --cursor;
            ++count;
            *cursor = (char)46;
        }
        if (!value)
            break;
        ++count;
        --cursor;
    } while ((sint32)count < 16);
    if (precision > 0)
    {
        cursor = end - count - 1;
        do
        {
            ++count;
            --precision;
            *cursor = (char)48;
            if (!precision)
            {
                --cursor;
                ++count;
                *cursor = (char)46;
            }
            --cursor;
        } while (precision > 0);
    }
    if (!precision)
    {
        ++count;
        *(end - count) = '0';
    }
    text = end - count;
    if (style != 1)
        draw_x -= menu_fixed_text_width_measure(style, text);
    menu_fixed_text_draw(ordering, draw_x, y, text, style);
    switch (suffix)
    {
        case 1:
            icon_x -= 4;
            descriptor = 12;
            break;
        case 2:
            icon_x -= 6;
            descriptor = 13;
            break;
        case 3:
            icon_x -= 6;
            descriptor = 14;
            break;
        case 4:
            icon_x -= 4;
            descriptor = 15;
            break;
        case 5:
            icon_x -= 6;
            descriptor = 16;
            break;
        default:
            break;
    }
    if (descriptor)
    {
        const PIT_SPRITE *record = &parts_menu.symbols[descriptor];
        packet_sprite_draw(ordering, (uint16)icon_x | (uint32)y << 16, record->uv, record->dimensions, color);
    }
    return gpu_packet_link((uintptr)packet_page_set(ordering, 552));
}

/* GTMAIN.EXE 80043FE4 */
uint32 menu_vehicle_course_labels_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    const char *text, *course_name;
    sint32 width;
    sint32 center;
    FUNCTION_MARKER(0x80043FE4, "GTMAIN.EXE");
    text_flags_set(1);
    text_font(0);
    race_text_color_set(menu_palette_color_get(7, intensity >> 1));
    text = resource_name_get(((sint16)race_session.players[0].car_id));
    width = font_string_width_measure(1, text) - (sint32)strlen(text);
    center = x - ((width >> 1) - 160u);
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), center, y + 44u, text, 0, 0);
    course_name = course_resource_name_get(race_session.course);
    text = menu_name_strip_prefix(course_name);
    if (race_status.launch.run_mode == 5)
    {
        center = x - (((sint32)race_menu_text_width_measure(1, race_strings.test_course, 0) >> 1) - 160u);
        return race_menu_text_draw(ordering, center, y + 52u, race_strings.test_course, 0);
    }
    width = font_string_width_measure(1, text) - (sint32)strlen(text);
    center = x - ((width >> 1) - 160u);
    return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), center, y + 52u, text, 0, 0);
}

/* GTMAIN.EXE 8002FA74 */
uint32 course_caption_copy(const char *text)
{
    uint32 length = (uint32)strlen(text);
    if (length >= sizeof(race_captions.course))
        game_failure("race course caption", length);
    memcpy(race_captions.course, text, length + 1);
    return length;
}

/* GTMAIN.EXE 8003DBE8 */
void record_cancel_disable(void)
{
    race_choices.cancel_enabled = 0;
}

/* GTMAIN.EXE 80033154 */
uint32 menu_replay_caption_initialize(void)
{
    const char *name;
    uint32 course;
    race_pages.duel.title = race_strings.draw;
    if ((uint32)result_panel.flags == 0)
        race_pages.duel.title = race_strings.player_one_wins;
    else if ((uint32)result_panel.flags == 1)
        race_pages.duel.title = race_strings.player_two_wins;
    time_string_format(result_panel.total, result_panel.value);
    name = resource_name_get(result_panel.records.totals->car);
    course = race_session.course;
    result_panel.car_name = name;
    name = course_resource_name_get(course);
    result_panel.course_name = menu_name_strip_prefix(name);
    menu_mode_setup(2);
    return 0;
}

/* GTMAIN.EXE 800361D8 */
uint32 menu_race_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 course_line)
{
    const char *text;
    uint32 result;
    sint32 width, centered;
    text_font(1);
    text_flags_set(0);
    race_text_color_set(menu_palette_color_get(7, intensity >> 1));
    text = resource_name_get(((sint16)race_session.players[0].car_id));
    width = font_string_width_measure(1, text) - (sint32)strlen(text);
    centered = x - ((width >> 1) - 160u);
    result = font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), centered, y + 48u, text, 0, 0);
    if (course_line)
    {
        text = menu_name_strip_prefix(course_resource_name_get(race_session.course));
        width = font_string_width_measure(1, text) - (sint32)strlen(text);
        centered = x - ((width >> 1) - 160u);
        return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), centered, y + 57u, text, 0, 0);
    }
    return result;
}

static void row_format(char output[16], sint32 number)
{
    snprintf(output, 16, "%d", number);
}

static uint32 row_character(uint8 *ordering, sint32 x, sint32 y, const char text[8], sint32 spacing)
{
    return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x, y, text, spacing, 0);
}

static sint32 row_half(uint32 value)
{
    return (sint32)value >> 1;
}

/* GTMAIN.EXE 800321A0 */
uint32 menu_row_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 span, sint32 row, uint32 animated, sint32 number, uint32 alternate)
{
    static const uint8 highlight[4] = {5, 7, 5, 7}, colors[4] = {22, 0, 22, 0};
    char formatted[16], character[8];
    uint32 position = x + row * 24u, color, result, i;
    sint32 intensity = row_half(span - (uint32)(((sint32)(span * (uint32)row)) / 6));
    character[0] = 0;
    character[1] = 0;
    if (animated)
    {
        race_text_color_set(menu_palette_color_get(highlight[((sint8)result_panel.palette_frame)], intensity));
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), position + 92, y, race_strings.new_best, 0, 0);
        color = menu_palette_color_get(colors[((sint8)result_panel.palette_frame)], intensity);
    }
    else
        color = menu_gray((uint8)intensity);
    race_text_color_set(color);
    result = alternate ? font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), position + 8, y, text, 0, 0) : menu_text_wave(ordering, position + 8, y, text);
    if (number >= 0)
    {
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), position - 63, y, race_strings.lap, 0, 0);
        position += font_string_width_measure(2, race_strings.lap) - (sint32)strlen(race_strings.lap) - 60u;
        row_format(formatted, number);
        i = 0;
        result = (sint32)(sint8)formatted[0];
        while (result)
        {
            if (i >= sizeof(formatted))
                game_failure("Native menu formatted buffer extent", 0x800321A0);
            character[0] = formatted[i++];
            row_character(ordering, position, y, character, 0);
            if (i >= sizeof(formatted))
                game_failure("Native menu formatted terminator extent", 0x800321A0);
            result = (sint32)(sint8)formatted[i];
            position += 8;
        }
    }
    return result;
}

/* GTMAIN.EXE 800323A0 */
uint32 menu_row_transition(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 span, sint32 row, sint32 palette)
{
    uint32 remaining;
    sint32 position;
    sint32 intensity;
    if (row >= 7)
        row = 6;
    remaining = 6u - row;
    position = x + remaining * 24;
    intensity = row_half(span - (uint32)(((sint32)(span * remaining)) / 6));
    race_text_color_set(menu_palette_color_get(palette, intensity));
    return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), position, y, text, 0, 0);
}

/* GTMAIN.EXE 80032520 */
uint32 menu_footer_draw(uint8 *ordering, sint32 x, sint32 y, sint32 span)
{
    const char *text;
    uint32 width;
    race_text_color_set(menu_palette_color_get(7, row_half(span)));
    text = result_panel.car_name;
    width = font_string_width_measure(1, text);
    font_string_draw(ordering, x - (uint32)row_half(width), y, text);
    text = result_panel.course_name;
    width = font_string_width_measure(1, text);
    return font_string_draw(ordering, x - (uint32)row_half(width), y + 8u, text);
}

const uint8 menu_colors[25][3] = {
    {209, 79,  0  },
    {45,  45,  45 },
    {209, 209, 0  },
    {255, 255, 255},
    {255, 0,   0  },
    {40,  76,  220},
    {166, 228, 244},
    {154, 121, 184},
    {45,  45,  45 },
    {209, 79,  0  },
    {60,  56,  200},
    {40,  76,  220},
    {0,   132, 140},
    {181, 25,  25 },
    {255, 148, 0  },
    {82,  82,  156},
    {99,  99,  99 },
    {49,  49,  49 },
    {44,  22,  170},
    {216, 207, 50 },
    {172, 195, 226},
    {181, 104, 85 },
    {189, 169, 50 },
    {50,  190, 130},
    {90,  190, 50 },
};

static uint32 palette_component(uint32 product)
{
    return ((sint32)(((uint32)((uint64)(((sint32)product) * (sint64)-2139062143) >> 32)) + product) >> 7) - ((sint32)product >> 31) & 255;
}

/* GTMAIN.EXE 80035398 */
uint32 menu_palette_color_get(sint32 palette, sint32 intensity)
{
    if ((uint32)palette >= 25)
        game_failure("race menu palette", palette);
    const uint8 *color = menu_colors[palette];
    uint32 red_product = (uint32)intensity * color[0];
    uint32 green_product = (uint32)intensity * color[1];
    uint32 red = palette_component(red_product), green = palette_component(green_product);
    return red | green << 8 | palette_component((uint32)intensity * color[2]) << 16;
}

/* GTMAIN.EXE 80035458 */
/* GTOS.EXE 80013D7C */
uint32 menu_gray(uint8 intensity)
{
    return intensity | (uint32)intensity << 8 | (uint32)intensity << 16;
}

/* GTMAIN.EXE 8003A8AC */
uint32 race_menu_text_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 spacing)
{
    return font_spaced_draw(ordering, x, y, text, spacing);
}

/* GTMAIN.EXE 8003AC64 */
uint32 menu_text_wave(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    return time_digits_draw(ordering, x, y, text, 1, 0);
}

/* GTMAIN.EXE 8003A8F4 */
uint32 race_menu_text_width_measure(sint32 font, const char *text, sint32 spacing)
{
    uint32 length = (uint32)strlen(text);
    return font_string_width_measure(font, text) + length * (spacing - 1u);
}

uint32 menu_two_line_caption_draw(uint8 *ordering, sint32 x, sint32 y, const char *first_text, const char *second_text, sint32 intensity)
{
    sint32 width;
    FUNCTION_MARKER(0x8003D9D8, "GTMAIN.EXE");
    menu_caption_style(intensity);
    menu_caption_plain_draw(ordering, x - ((uint32)((sint32)menu_caption_width_measure(first_text) >> 1) - 160), (uint32)y + 114, first_text);
    width = menu_caption_width_measure(second_text);
    return menu_caption_plain_draw(ordering, x - ((uint32)(width >> 1) - 160), (uint32)y + 130, second_text);
}

static sint32 name_draw_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

uint32 menu_name_slots_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity)
{
    uint32 count, index = 0, result, slot_x, line_y, reading = 1;
    char glyph[2] = {0};
    uint32 color, value;
    sint32 offset;
    sint16 corners[4];
    FUNCTION_MARKER(0x8003C804, "GTMAIN.EXE");
    count = request->capacity;
    text_font(3);
    result = count * 16 - 4;
    slot_x = x - result;
    if (count)
    {
        line_y = (uint32)y + 26;
        do
        {
            corners[0] = (sint16)slot_x;
            corners[1] = (sint16)line_y;
            corners[2] = (sint16)(slot_x + 23);
            corners[3] = (sint16)line_y;
            if ((sint32)index == request->cursor)
                color = (uint8)menu_pulse_component(2, intensity);
            else
                color = menu_gray(intensity >> 2);
            packet_outline_draw(ordering, corners, color);
            if (reading)
            {
                value = (uint8)request->text[index];
                glyph[0] = (char)value;
                if (value)
                {
                    offset = (sint32)(24 - (uint32)font_string_width_measure(3, glyph)) >> 1;
                    font_string_draw(ordering, slot_x + offset, y, glyph);
                }
                else
                    reading = 0;
            }
            ++index;
            result = index < count;
            slot_x += 32;
        } while (index < count);
    }
    return result;
}

sint32 menu_name_keyboard_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity)
{
    sint32 width, glyph_x;
    sint16 row_y;
    uint32 first_word, second_word, top, color, row, column;
    sint16 corners[4];
    FUNCTION_MARKER(0x8003C990, "GTMAIN.EXE");
    width = font_string_width_measure(2, race_strings.end);
    uint16 label_left = (uint16)(x - ((uint32)(width >> 1) - 128));
    uint16 label_top = (uint16)((uint32)y + 141);
    text_flags_set(0);
    race_text_color_set(menu_gray(intensity >> 1));
    if (request->width)
        menu_name_field_draw(ordering, request, (uint32)x + 128, y, intensity);
    else
        menu_name_slots_draw(ordering, request, (uint32)x + 128, y, intensity);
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
        first_word = label_left;
        second_word = first_word + width + 1;
        first_word -= 2;
        corners[0] = (sint16)first_word;
        corners[2] = (sint16)second_word;
        corners[1] = label_top;
        corners[3] = (sint16)(label_top + 18);
    }
    color = (uint8)menu_pulse_component(2, intensity) | 0x03000000;
    packet_rectangle_draw(ordering, corners, color);
    packet_page_set(ordering, 544);
    text_font(2);
    for (row = 0; row < 6; ++row)
    {
        uint32 columns = row == 5 ? 15 : 16;
        row_y = (sint16)((uint32)y + 36 + row * 17);
        for (column = 0; column < columns; ++column)
        {
            char character[2] = {(char)menu_glyph_index((sint8)column, (sint8)row), 0};
            glyph_x = (uint32)x + 4 + column * 16 - (font_string_width_measure(2, character) >> 1);
            font_string_draw(ordering, glyph_x, row_y, character);
        }
    }
    return font_string_draw(ordering, ((sint16)label_left), ((sint16)label_top), race_strings.end);
}

/* GTMAIN.EXE 800339E4 */
uint32 menu_result_name_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    menu_name_keyboard_draw(ordering, &result_editor, name_draw_add(x, 32), name_draw_add(y, 56), intensity);
    return 0;
}

NAME_EDITOR license_editor, result_editor, setup_editor, replay_editor;

/* GTMAIN.EXE 8003C338 */
uint32 menu_name_text_set(NAME_EDITOR *request, const char *text)
{
    uint32 length = 0;
    while (length <= request->capacity && text[length])
    {
        ++length;
    }
    if (length > request->capacity)
        game_failure("editor input", length);
    memcpy(request->text, text, length + 1);
    request->length = request->cursor = (uint8)length;
    return length;
}

/* GTMAIN.EXE 8003C3B0 */
sint32 menu_name_edit(NAME_EDITOR *request, const PAD_STATE *controls)
{
    return name_edit(request, controls, 0);
}

sint32 name_edit(NAME_EDITOR *request, const PAD_STATE *controls, uint32 arcade)
{
    sint32 (*move)(uint16, sint32, sint32, uint32, uint32, sint32, uint32) = arcade ? arcade_selection_move : race_menu_selection;
    if (request->capacity >= sizeof(request->text) || request->length > request->capacity || request->cursor > request->length || request->text[request->length])
        game_failure("editor request", request->length);
    uint16 buttons = controls->pressed | controls->repeated;
    sint32 result = -1;
    if (request->width)
    {
        request->cursor = (uint8)move(buttons, request->cursor, request->length + 1, 0x400u, 0x800u, 0, 0u);
    }
    if (request->row != 6)
    {
        request->column = (uint8)move(buttons, request->column, (request->row == 5 ? 15 : 16), 0x80u, 0x20u, 0, 1u);
    }
    request->row = (uint8)move(buttons, request->row, 7, 0x10u, 0x40u, 0, 1u);
    if (request->row == 5 && request->column == 15)
        request->column = 14;
    uint32 length = request->length, cursor = request->cursor;
    if (cursor > length || length > request->capacity)
        game_failure("editor cursor", cursor);
    if (controls->pressed & 8)
        return 0;
    if (controls->pressed & 0x6000)
    {
        sint32 glyph = menu_glyph_index(request->column, request->row);
        if (glyph < 0)
        {
            result = 0;
        }
        else
        {
            if (length >= request->capacity)
                goto reject;
            char character[2] = {(char)glyph, 0};
            sint32 width = font_string_width_measure(2, request->text) + font_string_width_measure(2, character);
            if (request->width && width >= request->width)
                goto reject;
            memmove(request->text + cursor + 1, request->text + cursor, length + 1 - cursor);
            request->text[cursor] = (char)glyph;
            ++request->cursor;
            ++request->length;
            if (arcade)
                arcade_ui_effect_play(5);
            else
                menu_sound(5);
            if (!request->width && request->length >= request->capacity)
            {
                request->column = 7;
                request->row = 6;
            }
        }
    }
    if (controls->pressed & 0x1000 && request->width)
        result = -2;
    if ((controls->pressed | controls->repeated) & 0x8000)
    {
        if (!cursor)
            goto reject;
        memmove(request->text + cursor - 1, request->text + cursor, length + 1 - cursor);
        --request->cursor;
        --request->length;
        if (arcade)
            arcade_ui_effect_play(3);
        else
            menu_sound(3);
    }
    return result;
reject:
    if (arcade)
        arcade_ui_effect_play(6);
    else
        menu_sound(6);
    return result;
}

/* GTMAIN.EXE 80048448 */
uint32 menu_name_request_prepare(sint32 index, uint32 unchanged_result)
{
    menu_resource_request_initialize(&setup_editor, 17, 256);
    if (index >= 120)
        game_failure("saved setup", index);
    if (index >= 0)
        return menu_name_text_set(&setup_editor, race_settings_menu.file.entries[index].name);
    return unchanged_result;
}
