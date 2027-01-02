#include <string.h>

#include "arcade_interface.h"
#include "arcade_display.h"
#include "arcade_frame.h"
#include "arcade_scenes.h"
#include "game_state.h"
#include "hd.h"
#include "render.h"
#include "stream.h"
#include "game_runtime.h"

FONT_STATE arcade_text;

uint32 arcade_font_select(sint32 font)
{
    FUNCTION_MARKER(0x8002B460, "GTOS.EXE");
    return font_select(&arcade_text, font);
}

void arcade_text_flags_set(uint32 flags)
{
    FUNCTION_MARKER(0x8002B530, "GTOS.EXE");
    arcade_text.color = arcade_text.color & 0xFFFFFF | (flags | 0x64) << 24;
}

uint32 arcade_text_color_set(uint32 color)
{
    FUNCTION_MARKER(0x8002B544, "GTOS.EXE");
    arcade_text.color = arcade_text.color & 0xFF000000 | color & 0xFFFFFF;
    return 0x80079FFE;
}

uint32 arcade_text_width_measure(sint32 font, const char *text)
{
    FUNCTION_MARKER(0x8002B5D0, "GTOS.EXE");
    return font_string_width_measure(font, text);
}

uint32 arcade_spaced_width_measure(sint32 font, const char *text, uint32 spacing)
{
    FUNCTION_MARKER(0x8001F1B4, "GTOS.EXE");
    return font_string_width_measure(font, text) + (uint32)strlen(text) * (spacing - 1);
}

uint32 arcade_caption_width_measure(const char *text)
{
    FUNCTION_MARKER(0x800148A0, "GTOS.EXE");
    return arcade_spaced_width_measure(2, text, 0);
}

uint32 arcade_caption_style(sint32 intensity)
{
    uint32 color;
    FUNCTION_MARKER(0x80014AF4, "GTOS.EXE");
    arcade_font_select(2);
    arcade_text_flags_set(2);
    color = menu_gray(intensity >> 1);
    return arcade_text_color_set(color);
}

uint32 arcade_fixed_width_measure(sint32 font, const char *text)
{
    uint32 height;
    FUNCTION_MARKER(0x8002B558, "GTOS.EXE");
    switch (font)
    {
        case 0:
            height = 6;
            break;
        case 1:
            height = 8;
            break;
        case 2:
            height = 12;
            break;
        case 3:
            height = 24;
            break;
        default:
            return 0;
    }
    return (uint32)strlen(text) * height;
}

uint8 *arcade_text_page(uint8 *ordering)
{
    uint32 status, command;
    uint8 *primitive;
    FUNCTION_MARKER(0x8002E778, "GTOS.EXE");
    status = gpu_display_status_get();
    command = arcade_text.page | status & 0x600 | 0xE1000000;
    primitive = arcade_frame.cursor;
    ((uint32 *)primitive)[0] = 0x01000000;
    ((uint32 *)primitive)[1] = command;
    AddPrim(ordering, primitive);
    arcade_frame.cursor = primitive + 8;
    return primitive;
}

uint32 arcade_glyph_string_draw(uint8 *ordering, uint32 x, uint32 y, const char *text)
{
    FUNCTION_MARKER(0x8002FD80, "GTOS.EXE");
    uint8 *link = arcade_text_page(ordering);
    return font_render(&arcade_text, &arcade_frame.cursor, link, x, y, text, 0, 1);
}

uint32 arcade_text_draw(uint8 *ordering, uint32 x, uint32 y, const char *text)
{
    FUNCTION_MARKER(0x8002B6E0, "GTOS.EXE");
    return arcade_glyph_string_draw(ordering, x, y, text);
}

uint8 *arcade_texture_page(uint8 *ordering, uint32 mode)
{
    uint8 *primitive;
    uint32 page;
    FUNCTION_MARKER(0x8002A00C, "GTOS.EXE");
    primitive = arcade_frame.cursor;
    ((uint32 *)primitive)[0] = 0x01000000;
    page = mode & 0xFFFF | 0xE1000000;
    ((uint32 *)primitive)[1] = page;
    AddPrim(ordering, primitive);
    arcade_frame.cursor = primitive + 8;
    return primitive;
}

uint32 arcade_sprite_emit(uint8 *ordering, uint32 position, uint32 texture, uint32 size, uint32 color)
{
    uint8 *primitive;
    FUNCTION_MARKER(0x8002C26C, "GTOS.EXE");
    primitive = arcade_frame.cursor;
    ((uint32 *)primitive)[0] = 0x04000000;
    ((uint32 *)primitive)[2] = position;
    ((uint32 *)primitive)[3] = texture;
    ((uint32 *)primitive)[4] = size;
    ((uint32 *)primitive)[1] = color ^ 0x65000000;
    AddPrim(ordering, primitive);
    arcade_frame.cursor = primitive + 20;
    return gpu_packet_link((uintptr)primitive);
}

uint32 arcade_background_draw(uint8 *ordering, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue)
{
    uint32 color, high_y;
    FUNCTION_MARKER(0x80018080, "GTOS.EXE");
    uint8 *start = arcade_frame.cursor;
    high_y = y << 16;
    color = red & 255 | (green & 255) << 8 | (blue & 255) << 16 | 0x01000000;
    arcade_sprite_emit(ordering, x & 0xFFFF | high_y, 0x3FF00000, 0x00F00100, color);
    arcade_texture_page(ordering, 0x2AC);
    arcade_sprite_emit(ordering, x + 256 & 0xFFFF | high_y, 0x3FF00000, 0x00F00040, color);
    hd_background_tiles(start, arcade_frame.cursor);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x2AE));
}

uint32 arcade_overlay_tick(void)
{
    FUNCTION_MARKER(0x800146B4, "GTOS.EXE");
    if (arcade_navigation.caption)
        text_surface_upload(&arcade_caption);
    return 0;
}

uint32 arcade_caption_prepare(void)
{
    FUNCTION_MARKER(0x800146E4, "GTOS.EXE");
    return caption_prepare(&arcade_caption);
}

uint32 arcade_menu_exit_requested(void)
{
    FUNCTION_MARKER(0x8001429C, "GTOS.EXE");
    return arcade_navigation.exit_requested != 0 ? 2 : 0;
}

uint32 arcade_menu_draw(void)
{
    FUNCTION_MARKER(0x80014134, "GTOS.EXE");
    {
        if (arcade_navigation.caption)
            arcade_caption_prepare();
    }
    switch ((sint8)arcade_navigation.motion)
    {
        case 0:
            return menu_page_draw(0, 0, 0);
        case 1:
            menu_page_draw(-((sint16)arcade_navigation.horizontal), 0, 0);
            return menu_page_draw(((sint16)arcade_navigation.width) - ((sint16)arcade_navigation.horizontal), 0, 1);
        case 2:
            menu_page_draw(((sint16)arcade_navigation.horizontal) - ((sint16)arcade_navigation.width), 0, 1);
            return menu_page_draw(((sint16)arcade_navigation.horizontal), 0, 0);
        case 3:
            menu_page_draw(0, -((sint16)arcade_navigation.vertical), 0);
            return menu_page_draw(0, ((sint16)arcade_navigation.height) - ((sint16)arcade_navigation.vertical), 1);
        case 4:
            menu_page_draw(0, ((sint16)arcade_navigation.vertical) - ((sint16)arcade_navigation.height), 1);
            return menu_page_draw(0, ((sint16)arcade_navigation.vertical), 0);
        default:
            return 0;
    }
}

uint32 arcade_caption_render(uint8 *ordering, sint32 x, sint32 y, const char *text, uint32 spacing)
{
    FUNCTION_MARKER(0x8001F16C, "GTOS.EXE");
    return arcade_spaced_string_draw(ordering, x, y, text, spacing);
}

uint32 arcade_caption_plain_draw(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80014764, "GTOS.EXE");
    if (arcade_navigation.caption == 1)
        return arcade_caption_render(ordering, x, (uint32)y + 2, text, 0);
    return 1;
}

uint32 arcade_spaced_string_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, uint32 spacing)
{
    FUNCTION_MARKER(0x8001F028, "GTOS.EXE");
    uint8 *link = arcade_text_page(ordering);
    return font_render(&arcade_text, &arcade_frame.cursor, link, x, y, text, spacing, 0);
}

sint32 arcade_stream_volume_apply(uint32 shift)
{
    FUNCTION_MARKER(0x800299F0, "GTOS.EXE");
    return music_output_scale(arcade_stream.volume, shift, 0x800299F0);
}

uint32 arcade_text_character(uint8 character)
{
    FUNCTION_MARKER(0x8002B24C, "GTOS.EXE");
    font_draw_fixed(&arcade_text, &arcade_frame.cursor, character, arcade_text.advance);
    return 0;
}

void arcade_text_position_set(sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x8002B334, "GTOS.EXE");
    arcade_text.x = x;
    arcade_text.y = y;
    arcade_text.offset = 0;
}

uint32 arcade_text_begin(uint8 *ordering)
{
    FUNCTION_MARKER(0x8002B364, "GTOS.EXE");
    arcade_text.link = arcade_text_page(ordering);
    return gpu_packet_link((uintptr)arcade_text.link);
}

uint32 arcade_section_decode(const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity)
{
    FUNCTION_MARKER(0x8002BB30, "GTOS.EXE");
    ARCHIVE_SECTION section = archive_section(table, index);
    if (!section.compressed_size || section.compressed_size > 38893 || !section.size || section.size > capacity)
        game_failure("arcade section size", index);
    uint8 *input = temp_acquire(section.compressed_size + 4);
    memcpy(input, table->data - 16 + section.offset, section.compressed_size);
    memset(input + section.compressed_size, 0, 4);
    lz_decode(output, capacity, input, section.compressed_size + 4, section.size);
    temp_release(input);
    return section.size;
}

uint32 arcade_color_count_get(uint32 index)
{
    FUNCTION_MARKER(0x8002BB70, "GTOS.EXE");
    return catalog_model(index)->colors.count;
}

const char *arcade_model_title(uint32 index)
{
    FUNCTION_MARKER(0x8002BC10, "GTOS.EXE");
    return catalog_model(index)->title;
}

sint32 arcade_course_count_get(void)
{
    FUNCTION_MARKER(0x8003043C, "GTOS.EXE");
    return system_catalog.course_count;
}

const char *arcade_course_code(uint32 index)
{
    FUNCTION_MARKER(0x8003044C, "GTOS.EXE");
    return catalog_course(index)->code;
}

sint32 arcade_course_find(const char *name)
{
    sint32 count, index;
    FUNCTION_MARKER(0x8002BBA0, "GTOS.EXE");
    count = arcade_course_count_get();
    for (index = 0; index < count; ++index)
    {
        const char *candidate = arcade_course_code(index);
        if (!strcmp(name, candidate))
            return index;
    }
    return -1;
}

sint32 arcade_music_find(const char *name)
{
    sint32 count, index;
    FUNCTION_MARKER(0x800307FC, "GTOS.EXE");
    count = arcade_music_count_get();
    for (index = 0; index < count; ++index)
    {
        const char *candidate = arcade_music_code(index);
        if (!strcmp(name, candidate))
            return index;
    }
    return -1;
}

sint32 arcade_music_index(uint32 index)
{
    FUNCTION_MARKER(0x8002C0DC, "GTOS.EXE");
    return arcade_music_find(catalog_music(index)->code);
}

static void outline_line_write(uint8 *packet, uint32 command, sint32 x0, sint32 y0, sint32 x1, sint32 y1)
{
    ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + 16;
    packet[3] = (uint8)3;
    ((uint32 *)packet)[1] = command;
    ((uint16 *)packet)[4] = (uint16)x0;
    ((uint16 *)packet)[5] = (uint16)y0;
    ((uint16 *)packet)[6] = (uint16)x1;
    ((uint16 *)packet)[7] = (uint16)y1;
}

uint32 arcade_outline_draw(uint8 *ordering, const sint16 bounds[4], uint32 color)
{
    uint8 *first, *last, *cursor;
    uint32 command;
    sint32 x0, y0, x1, y1, temporary;
    FUNCTION_MARKER(0x8002CB00, "GTOS.EXE");
    x0 = bounds[0];
    y0 = bounds[1];
    x1 = bounds[2];
    y1 = bounds[3];
    if (x1 < x0)
    {
        temporary = x0;
        x0 = x1;
        x1 = temporary;
    }
    if (y1 < y0)
    {
        temporary = y0;
        y0 = y1;
        y1 = temporary;
    }
    first = arcade_frame.cursor;
    command = color ^ 0x41000000;
    last = first;
    if (x0 == x1 || y0 == y1)
    {
        ((uint32 *)first)[0] = 0x03000000;
        ((uint32 *)first)[1] = command;
        ((uint16 *)first)[4] = (uint16)x0;
        ((uint16 *)first)[5] = (uint16)y0;
        ((uint16 *)first)[6] = (uint16)x1;
        ((uint16 *)first)[7] = (uint16)y1;
        cursor = first + 16;
    }
    else
    {
        outline_line_write(first, command, x0, y0, x1, y0);
        last = first + 16;
        outline_line_write(last, command, x0, y1, x1, y1);
        cursor = last + 16;
        if (y1 - y0 >= 2)
        {
            ++y0;
            --y1;
            outline_line_write(cursor, command, x0, y0, x0, y1);
            last = cursor + 16;
            outline_line_write(last, command, x1, y0, x1, y1);
            cursor = last + 16;
        }
    }
    AddPrims(ordering, first, last);
    arcade_frame.cursor = cursor;
    return gpu_packet_link((uintptr)last);
}

uint32 arcade_draw_area_set(uint8 *ordering, uint32 offset, uint32 top_left, uint32 bottom_right)
{
    uint8 *primitive;
    FUNCTION_MARKER(0x8002E720, "GTOS.EXE");
    primitive = arcade_frame.cursor;
    ((uint32 *)primitive)[0] = 0x03000000;
    ((uint32 *)primitive)[1] = top_left | 0xE3000000;
    ((uint32 *)primitive)[2] = bottom_right | 0xE4000000;
    ((uint32 *)primitive)[3] = offset | 0xE5000000;
    AddPrim(ordering, primitive);
    arcade_frame.cursor = primitive + 16;
    return gpu_packet_link((uintptr)primitive);
}

const char *arcade_course_title(uint32 index)
{
    FUNCTION_MARKER(0x8002E7D0, "GTOS.EXE");
    return catalog_course(index)->title;
}

uint32 arcade_line_draw(uint8 *ordering, const sint16 endpoints[4], uint32 color)
{
    uint8 *primitive;
    uint32 first, second;
    FUNCTION_MARKER(0x8002E7FC, "GTOS.EXE");
    first = (uint16)endpoints[0] | (uint32)(uint16)endpoints[1] << 16;
    second = (uint16)endpoints[2] | (uint32)(uint16)endpoints[3] << 16;
    primitive = arcade_frame.cursor;
    ((uint32 *)primitive)[0] = 0x03000000;
    ((uint32 *)primitive)[1] = color ^ 0x41000000;
    ((uint32 *)primitive)[2] = first;
    ((uint32 *)primitive)[3] = second;
    AddPrim(ordering, primitive);
    arcade_frame.cursor = primitive + 16;
    return gpu_packet_link((uintptr)primitive);
}

const char *arcade_course_caption(const char *name)
{
    FUNCTION_MARKER(0x80013BC0, "GTOS.EXE");
    return menu_name_strip_prefix(name);
}

sint32 arcade_pulse_component(sint32 channel, sint32 intensity)
{
    FUNCTION_MARKER(0x80013F2C, "GTOS.EXE");
    return (sint32)((uint32)intensity * menu_pulse_colors[arcade_navigation.pulse][(uint32)(channel == 0 ? 0 : channel == 1 ? 1 : 2)]) / 255;
}

sint32 arcade_selection_move(uint16 buttons, sint32 selection, sint32 count, uint32 decrement_mask, uint32 increment_mask, sint32 sound, uint32 wrap)
{
    FUNCTION_MARKER(0x80013FCC, "GTOS.EXE");
    if (buttons & decrement_mask)
    {
        if (sound >= 0)
            arcade_ui_effect_play(sound);
        selection = (uint32)selection - 1;
        if (selection < 0)
        {
            selection = 0;
            if (wrap)
                selection = (uint32)count - 1;
        }
    }
    if (buttons & increment_mask)
    {
        if (sound >= 0)
            arcade_ui_effect_play(sound);
        selection = (uint32)selection + 1;
        if (selection >= count)
        {
            selection = 0;
            if (!wrap)
                selection = (uint32)count - 1;
        }
    }
    return selection;
}

uint32 arcade_power_digits(char *destination, sint32 value, const char *suffix, sint32 thousands)
{
    char *cursor;
    uint32 leading;
    sint32 digit;
    FUNCTION_MARKER(0x8001E1FC, "GTOS.EXE");
    cursor = destination;
    leading = 0;
    if (thousands > 0)
    {
        *cursor++ = (char)((uint32)thousands + 48);
        value -= (uint32)thousands * 1000;
        leading = 1;
    }
    digit = value / 100;
    if (digit >= 1 || leading)
    {
        *cursor++ = (char)((uint32)digit + 48);
        value -= (uint32)digit * 100;
        leading = 1;
    }
    digit = value / 10;
    if (digit >= 1 || leading)
    {
        *cursor++ = (char)((uint32)digit + 48);
        value -= (uint32)digit * 10;
    }
    *cursor++ = (char)((uint32)value + 48);
    uint32 length = (uint32)strlen(suffix);
    memcpy(cursor, suffix, length + 1);
    return (uint32)(cursor - destination) + length;
}

uint32 arcade_time_digits(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x8001E32C, "GTOS.EXE");
    return time_digits_draw(ordering, x, y, text, 0, 1);
}

uint32 arcade_time_wave(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x8001E410, "GTOS.EXE");
    return time_digits_draw(ordering, x, y, text, 1, 1);
}

uint32 packet_insert_previous(uint8 *ordering, uint8 *packet)
{
    uint32 previous = ((uint32)getaddr(ordering) << 8) | gpu_packet_link((uintptr)ordering) + 2 & 255;
    AddPrim(ordering, packet);
    return previous;
}

uint32 arcade_triangle_draw(uint8 *ordering, const uint32 coordinates[3], uint32 color)
{
    uint8 *packet;
    uint32 value, result;
    FUNCTION_MARKER(0x8001ECF8, "GTOS.EXE");
    packet = arcade_frame.cursor;
    ((uint32 *)packet)[0] = 0x04000000;
    ((uint32 *)packet)[1] = color & 0xFFFFFF | 0x20000000;
    value = coordinates[0];
    ((uint32 *)packet)[2] = value;
    value = coordinates[1];
    ((uint32 *)packet)[3] = value;
    value = coordinates[2];
    ((uint32 *)packet)[4] = value;
    result = packet_insert_previous(ordering, packet);
    arcade_frame.cursor = packet + 20;
    return result;
}

uint32 arcade_triangle_up(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8001ED64, "GTOS.EXE");
    uint32 coordinates[3] = {(uint16)x | (uint32)y << 16, (uint16)((uint32)x + 6) | ((uint32)y + 6) << 16, (uint16)((uint32)x - 6) | ((uint32)y + 6) << 16};
    return arcade_triangle_draw(ordering, coordinates, color);
}

uint32 arcade_triangle_down(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8001EDAC, "GTOS.EXE");
    uint32 coordinates[3] = {(uint16)((uint32)x - 6) | ((uint32)y - 6) << 16, (uint16)((uint32)x + 6) | ((uint32)y - 6) << 16, (uint16)x | (uint32)y << 16};
    return arcade_triangle_draw(ordering, coordinates, color);
}

uint32 arcade_triangle_right(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8001EDF4, "GTOS.EXE");
    uint32 coordinates[3] = {(uint16)((uint32)x - 6) | ((uint32)y - 6) << 16, (uint16)x | (uint32)y << 16, (uint16)((uint32)x - 6) | ((uint32)y + 6) << 16};
    return arcade_triangle_draw(ordering, coordinates, color);
}

uint32 arcade_triangle_left(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8001EE3C, "GTOS.EXE");
    uint32 coordinates[3] = {(uint16)x | (uint32)y << 16, (uint16)((uint32)x + 6) | ((uint32)y - 6) << 16, (uint16)((uint32)x + 6) | ((uint32)y + 6) << 16};
    return arcade_triangle_draw(ordering, coordinates, color);
}

uint32 arcade_gouraud_quad(uint8 *ordering, const uint32 coordinates[4], const uint32 colors[4])
{
    FUNCTION_MARKER(0x8001EE84, "GTOS.EXE");
    uint32 *packet = (uint32 *)arcade_frame.cursor;
    packet[0] = 0x08000000;
    for (uint32 vertex = 0; vertex < 4; ++vertex)
    {
        packet[2 + 2 * vertex] = coordinates[vertex];
        packet[1 + 2 * vertex] = colors[vertex];
    }
    AddPrim(ordering, packet);
    arcade_frame.cursor += 36;
    return gpu_packet_link((uintptr)packet) + 36;
}

sint32 arcade_fixed_text_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 font)
{
    uint32 digit_step, separator_step, sign_step, character, position = x;
    sint32 width;
    uint32 draw_x;
    sint32 result;
    char glyph[2] = {0};
    FUNCTION_MARKER(0x8001498C, "GTOS.EXE");
    if (font == 2)
    {
        digit_step = 8;
        separator_step = 4;
        sign_step = 8;
        result = 2;
    }
    else if (font == 1)
    {
        digit_step = 7;
        separator_step = 3;
        sign_step = 7;
        result = 1;
    }
    else
    {
        digit_step = 13;
        separator_step = 5;
        sign_step = 9;
        result = 1;
    }
    while ((character = (uint8)*text++) != 0)
    {
        glyph[0] = (char)character;
        width = font_string_width_measure(font, glyph);
        draw_x = position;
        if (character - 48 < 10 || character == 45)
        {
            position += character == 45 ? sign_step : digit_step;
            draw_x = position - ((sint32)(digit_step + width) >> 1);
        }
        else
        {
            position += separator_step;
        }
        result = font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x, y, glyph, 0, 1);
    }
    return result;
}

uint32 arcade_caption_center(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 intensity)
{
    sint32 draw_x;

    FUNCTION_MARKER(0x80014B34, "GTOS.EXE");
    arcade_caption_style(intensity);
    draw_x = x - (((sint32)arcade_caption_width_measure(text) >> 1) - 160u);
    return arcade_caption_plain_draw(ordering, draw_x, y + 114u, text);
}

uint32 arcade_caption_pair(uint8 *ordering, sint32 x, sint32 y, const char *first_text, const char *second_text, sint32 intensity)
{
    sint32 draw_x;

    FUNCTION_MARKER(0x80014BA4, "GTOS.EXE");
    arcade_caption_style(intensity);
    draw_x = x - (((sint32)arcade_caption_width_measure(first_text) >> 1) - 160u);
    arcade_caption_plain_draw(ordering, draw_x, y + 114u, first_text);
    draw_x = x - (((sint32)arcade_caption_width_measure(second_text) >> 1) - 160u);
    return arcade_caption_plain_draw(ordering, draw_x, y + 130u, second_text);
}

uint32 arcade_caption_mixed_draw(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    uint32 character, position = x, vertical = (uint32)y << 16;
    char glyph[2] = {0};
    FUNCTION_MARKER(0x80014798, "GTOS.EXE");
    if (arcade_navigation.caption != 1)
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
            caption_glyph_draw(&arcade_caption, &arcade_frame.cursor, character << 8 | low, ordering, xy, 0x000C000C);
        }
        else
        {
            glyph[0] = (char)character;
            arcade_caption_render(ordering, position, (uint32)y + 2, glyph, 0);
            position += 8;
            ++text;
        }
        character = (uint8)*text;
    } while (character);
    return 0xA0;
}
