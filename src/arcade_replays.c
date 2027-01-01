#include <stdio.h>
#include <string.h>

#include "arcade_replays.h"
#include "arcade_display.h"
#include "arcade_interface.h"
#include "arcade_program.h"
#include "arcade_scenes.h"
#include "game_services.h"
#include "game_state.h"
#include "game_runtime.h"

sint32 arcade_setup_below_limit(sint32 index)
{
    FUNCTION_MARKER(0x8001F8B8, "GTOS.EXE");
    return index < 120;
}

sint32 arcade_replay_payload_import(const REPLAY_FILE *file, uint32 index, uint32 ghost)
{
    FUNCTION_MARKER(0x80020CC0, "GTOS.EXE");
    if (index >= 64)
        game_failure("replay entry", index);
    const REPLAY_ENTRY *entry = &file->directory.entries[index];
    uint32 bytes = (uint32)entry->blocks << 7;
    if (bytes > sizeof(file->payload))
        game_failure("replay file size", bytes);
    if (entry->checksum != data_checksum(file->payload, bytes))
    {
        printf("    edc error.\n");
        return -1;
    }
    printf("    edc <%d>\n", (sint32)entry->checksum);
    if (ghost)
    {
        printf("load replay as ------------- Ghost\n");
        arcade_ghost_import(file->payload, bytes);
    }
    else
    {
        printf("load replay as ------------- Replay\n");
        arcade_replay_import(file->payload, bytes);
    }
    return 0;
}

void arcade_replay_fit(char output[32], const char *text, sint32 width)
{
    FUNCTION_MARKER(0x80021250, "GTOS.EXE");
    catalog_title_fit(output, text, width);
}

uint32 arcade_replay_entry_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer)
{
    FUNCTION_MARKER(0x800212EC, "GTOS.EXE");
    return arcade_replay_row_draw(ordering, x, y, intensity, entry, selected, mode, footer, arcade_replays.animation, arcade_replays.directory->entries);
}

sint32 arcade_effect_tick(void)
{
    uint8 remaining;
    FUNCTION_MARKER(0x80017C5C, "GTOS.EXE");
    if ((sint8)arcade_selection.timed_transition == 0)
    {
        arcade_menu_push(arcade_selection.next_page);
        return 3;
    }
    remaining = (uint8)(arcade_selection.transition_ticks - 1);
    arcade_selection.transition_ticks = remaining;
    return (sint8)remaining <= 0 ? 7 : 0;
}

sint32 arcade_replay_delay_tick(void)
{
    uint16 remaining;
    FUNCTION_MARKER(0x800229B8, "GTOS.EXE");
    remaining = (uint16)(arcade_replays.delay - 1);
    arcade_replays.delay = remaining;
    return (sint16)remaining <= 0 ? 7 : 0;
}

sint32 arcade_replay_delay_begin(void)
{
    FUNCTION_MARKER(0x800229EC, "GTOS.EXE");
    arcade_replays.delay_started = 1;
    arcade_replays.delay = 24;
    return 0;
}

sint32 arcade_record_input(const PAD_STATE *input)
{
    sint32 previous;
    sint32 selected = -1;
    sint32 result = -1;
    uint32 buttons;
    sint32 kind;
    FUNCTION_MARKER(0x80020148, "GTOS.EXE");
    previous = arcade_selectors.setups.selected;
    buttons = input->pressed | input->repeated;
    if (buttons & 0x100)
    {
        arcade_ui_effect_play(0);
        menu_list_select(&arcade_selectors.setups, previous - 10);
    }
    else if (buttons & 0x200)
    {
        arcade_ui_effect_play(0);
        menu_list_select(&arcade_selectors.setups, previous + 10);
    }
    else
    {
        selected = arcade_selector_input(&arcade_selectors.setups, input);
    }
    if (selected == -2)
    {
        return -2;
    }
    if (selected == -1)
    {
        return result;
    }
    kind = arcade_settings_menu.flags[selected];
    if (kind == 0)
    {
        result = arcade_settings_menu.slots[selected];
    }
    else if (kind == 2)
    {
        result = 120;
    }
    else
    {
        arcade_ui_effect_play(6);
    }
    printf("select %d\n", result);
    return result;
}

uint32 arcade_replay_list_build(const REPLAY_DIRECTORY *directory, uint32 required_bytes, sint32 mode, uint32 exec_mode, uint32 course, uint32 run_mode)
{
    FUNCTION_MARKER(0x80021A44, "GTOS.EXE");
    return replay_selector_bind(&arcade_replays, directory, required_bytes, mode, exec_mode, course, run_mode, &arcade_selectors.replays);
}

sint32 arcade_replay_list_initialize(void)
{
    FUNCTION_MARKER(0x80028324, "GTOS.EXE");
    arcade_replay_list_build(&demos.directory, 0, 3, 0, 0, 0);
    return 0;
}

sint32 arcade_record_choice(const PAD_STATE *input)
{
    sint32 candidate;
    sint32 choice;
    FUNCTION_MARKER(0x8002272C, "GTOS.EXE");
    arcade_replays.caption_mode = 0;
    arcade_replays.red_border = 0;
    arcade_replays.entry_selection = 1;
    candidate = arcade_selector_input(&arcade_selectors.replays, input);
    if (candidate == -2)
    {
        return -2;
    }
    if (candidate == -1)
    {
        return -1;
    }
    if ((uint32)candidate >= 66)
        game_failure("replay choice", candidate);
    choice = 64;
    if (arcade_replays.kinds[candidate] < 2)
    {
        choice = candidate;
    }
    printf("select %d\n", choice);
    return choice;
}

sint32 arcade_replay_choice_tick(void)
{
    sint32 choice;
    FUNCTION_MARKER(0x80028088, "GTOS.EXE");
    arcade_page_music_poll();
    if (!arcade_navigation.enabled)
    {
        return 0;
    }
    arcade_caption_enable();
    choice = arcade_record_choice(&arcade_pads[0]);
    if (choice == -1)
    {
        return 0;
    }
    if (choice == -2)
    {
        arcade_ui_effect_play(2);
        return 1;
    }
    if (choice == 64)
    {
        arcade_ui_effect_play(4);
        return 1;
    }
    arcade_ui_effect_play(5);
    uint8 *payload = temp_acquire(18176);
    uint32 bytes = demo_read(choice, payload, arcade_replay_block);
    if (data_checksum(payload, bytes) != demos.directory.entries[choice].checksum)
    {
        temp_release(payload);
        printf("    edc error.\n");
        return 0;
    }
    arcade_replay_import(payload, bytes);
    temp_release(payload);
    arcade_menu_push(&arcade_pages.delay);
    return 3;
}

static sint32 arcade_progress_span(uint32 value, uint32 total)
{
    return (sint32)(value * 288) / (sint32)total;
}

static void progress_corners(sint16 corners[4], uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    corners[0] = (sint16)x0;
    corners[1] = (sint16)y0;
    corners[2] = (sint16)x1;
    corners[3] = (sint16)y1;
}

uint32 arcade_replay_progress_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, uint32 show_pending)
{
    char text[256];
    const REPLAY_DIRECTORY *state;
    uint32 current;
    uint32 total;
    uint32 color;
    sint16 corners[4];
    uint32 x_bits = x;
    uint32 y_bits = y;
    sint32 full_span;
    sint32 count;
    sint32 width;
    FUNCTION_MARKER(0x80020DB8, "GTOS.EXE");
    state = arcade_replays.directory;
    current = state->used;
    total = state->capacity;
    if (!total)
    {
        game_failure("GTOS original progress division break7", 0x80020E10);
    }
    full_span = arcade_progress_span(current, total);
    count = state->count;
    arcade_text_flags_set(0);
    arcade_text_color_set(arcade_palette_color_get(6, (intensity >> 1) - (intensity >> 3)));
    arcade_font_select(1);
    if (show_pending)
    {
        snprintf(text, sizeof(text), race_strings.need_sector, (sint16)arcade_replays.required_blocks);
        width = font_string_width_measure(1, text);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x_bits - (width - 136u), y_bits, text, 0, 1);
    }
    snprintf(text, sizeof(text), race_strings.free_sector, count, (sint32)(total - current), (sint32)total);
    width = font_string_width_measure(1, text);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x_bits - (width >> 1), y_bits + 9, text, 0, 1);
    if (show_pending)
    {
        uint32 delta = current;
        uint32 pending;
        if ((uint32)selection < (uint32)count)
        {
            delta -= state->entries[selection].blocks;
        }
        pending = delta + ((sint16)arcade_replays.required_blocks);
        if ((sint32)total >= (sint32)pending)
        {
            uint32 start = arcade_progress_span(delta, total);
            uint32 end = arcade_progress_span(pending, total);
            if (count >= selection)
            {
                progress_corners(corners, x_bits + start - 144, y_bits + 19, x_bits + end - 145, y_bits + 20);
                arcade_fill_rect(ordering, corners, (uint32)intensity << 7 & 0xFF00 | (intensity & 255u) << 16 | 0x02000000);
            }
        }
    }
    arcade_texture_page(ordering, 0x220);
    if ((uint32)selection < (uint32)count)
    {
        uint32 end = arcade_progress_span(current, total);
        uint32 start = arcade_progress_span(current - state->entries[selection].blocks, total);
        if (count >= selection)
        {
            progress_corners(corners, x_bits + start - 144, y_bits + 19, x_bits + end - 145, y_bits + 20);
            arcade_fill_rect(ordering, corners, 0x02000000);
            arcade_texture_page(ordering, 0x200);
        }
    }
    if (full_span > 0)
    {
        progress_corners(corners, x_bits - 144, y_bits + 19, x_bits + full_span - 145, y_bits + 20);
        color = arcade_palette_color_get(4, intensity);
        arcade_fill_rect(ordering, corners, color);
    }
    progress_corners(corners, x_bits - 145, y_bits + 18, x_bits + 144, y_bits + 21);
    color = menu_gray((uint8)(intensity >> 2));
    arcade_outline_draw(ordering, corners, color);
    color = menu_gray(1);
    arcade_fill_rect(ordering, corners, color);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x220));
}

uint32 arcade_replay_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 entry, uint32 column)
{
    const char *text;
    sint32 width;
    FUNCTION_MARKER(0x8002198C, "GTOS.EXE");
    if (column == 0 && (sint8)arcade_replays.caption_mode != 0)
    {
        column = 1;
    }
    if ((uint32)entry >= 66)
        game_failure("replay caption", entry);
    text = replay_caption(arcade_replays.kinds[entry], column);
    width = font_string_width_measure(2, text) - (sint32)strlen(text);
    if (arcade_navigation.caption != 1)
        return 1;
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (uint32)(width >> 1), (uint32)y + 2, text, 0, 0);
}

uint32 arcade_replay_list_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, sint32 mode, uint32 footer)
{
    MENU_LAYOUT_ROWS layout;
    uint32 index = 0;
    uint32 pending = 0;
    const char *hint = race_strings.delete_pad;
    uint32 result;
    uint32 x_bits = x;
    uint32 y_bits = y;
    FUNCTION_MARKER(0x80021DB4, "GTOS.EXE");
    arcade_selector_draw(ordering, &arcade_selectors.replays, x_bits + 160, y_bits + 62, framebuffer, intensity, &layout);
    arcade_text_flags_set(2);
    for (;;)
    {
        sint32 entry = layout.selected[index];
        uint32 selected = 0;
        sint32 row_x;
        sint32 row_y;
        uint32 row_intensity;
        if (entry < 0)
        {
            break;
        }
        if (entry == arcade_selectors.replays.selected)
        {
            selected = 1;
            arcade_text_flags_set(2);
            arcade_font_select(2);
            arcade_text_color_set(menu_gray(intensity >> 1));
            arcade_replay_caption_draw(ordering, x_bits + 160, y_bits + 210, layout.selected[index], mode);
        }
        entry = layout.selected[index];
        row_x = layout.x[index];
        row_y = layout.y[index];
        row_intensity = layout.brightness[index];
        ++index;
        arcade_replay_entry_draw(ordering + 4, row_x, row_y, row_intensity, entry, selected, mode, footer);
    }
    result = (sint8)arcade_replays.caption_mode != 1;
    if (mode == 0 && result != 0)
    {
        arcade_text_flags_set(0);
        arcade_text_color_set(menu_gray(arcade_pulse_component(0, intensity >> 1)));
        arcade_font_select(1);
        if ((arcade_navigation.packets[0][1] & 0xF0u) == 0x20)
        {
            hint = race_strings.delete_twist;
        }
        pending = 1;
        result = font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x_bits + 24, y_bits + 44, hint, 0, 0);
    }
    if (footer)
    {
        result = arcade_replay_progress_draw(ordering, x_bits + 160, y_bits + 190, intensity, arcade_selectors.replays.selected, pending);
    }
    return result;
}

static void replay_row_corners(sint16 corners[4], uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    corners[0] = (sint16)x0;
    corners[1] = (sint16)y0;
    corners[2] = (sint16)x1;
    corners[3] = (sint16)y1;
}

uint32 arcade_replay_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer, uint32 animation, const REPLAY_ENTRY *records)
{
    char formatted[32], scratch[32], count_text[16];
    const char *title = NULL, *category = NULL, *event = NULL;
    uint32 center_x = x;
    uint32 y_bits = y;
    sint32 background;
    uint32 kind;
    uint32 draw_x;
    uint32 draw_y;
    sint32 blocks = 0;
    uint32 detailed = 0;
    uint32 color;
    sint16 corners[4];
    char car[32], track[32];
    char time[16];
    FUNCTION_MARKER(0x800212FC, "GTOS.EXE");
    if (animation && selected & 1)
    {
        uint32 remaining = 16 - animation;
        center_x += remaining << 4;
        intensity -= (uint32)(((sint32)(intensity * remaining)) / 16);
    }
    if ((uint32)entry >= 66)
        game_failure("replay row", entry);
    kind = arcade_replays.kinds[entry];
    background = intensity;
    if ((sint32)((sint8)arcade_replays.entry_selection) ? kind - 2 < 2 : kind == 3 || kind == 1)
    {
        intensity = background >> 1;
        background >>= 2;
    }
    switch (kind)
    {
        case 2:
        case 3:
            title = race_strings.new_file;
            break;
        case 4:
            title = race_strings.exit_file;
            break;
        case 5:
            title = race_strings.ok_file;
            break;
        default:
            detailed = 1;
            break;
    }
    if (!detailed)
    {
        draw_x = center_x - (font_string_width_measure(2, title) >> 1);
        draw_y = y_bits + 9;
    }
    else
    {
        if ((uint32)entry >= 64)
            game_failure("replay index", entry);
        const REPLAY_ENTRY *record = &records[entry];
        const char *name = arcade_model_title(record->car);
        catalog_title_fit(car, name, 140);
        category = replay_category(record, &event, formatted);
        if (!event)
            event = arcade_course_caption(arcade_course_title(record->course));
        draw_x = center_x - 136;
        draw_y = y_bits;
        blocks = record->blocks;
        arcade_time_format(time, record->time);
        time[5] = 0;
    }
    if (arcade_replays.animation == 0 && selected & 1)
    {
        sint32 pulse = arcade_pulse_component(0, intensity);
        uint32 red;
        replay_row_corners(corners, center_x - 144, y_bits - 1, center_x + 143, y_bits + 38);
        red = ((sint32)(pulse * 63u) >> 7) + 127 & 255;
        if (arcade_replays.red_border)
        {
            color = 0x022F2F00 | red;
        }
        else
        {
            uint32 high = ((sint32)(pulse * 127u) >> 7) + 127 & 255;
            color = red | high << 8 | high << 16 | 0x02000000;
        }
        arcade_outline_draw(ordering, corners, color);
    }
    arcade_text_flags_set(0);
    arcade_text_color_set(menu_gray(intensity));
    arcade_font_select(2);
    if (detailed)
    {
        if (!memchr(records[entry].name, 0, 32))
            game_failure("replay title", entry);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x, draw_y, records[entry].name, 0, 1);
    }
    else
    {
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x, draw_y, title, 0, 1);
    }
    if (detailed)
    {
        color = arcade_palette_color_get(7, intensity);
        arcade_text_color_set(color);
        arcade_font_select(1);
        arcade_replay_fit(scratch, category, 112);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x + 16, draw_y + 18, scratch, 0, 0);
        arcade_replay_fit(track, event, 120);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x + 144, draw_y + 18, track, 0, 0);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x + 16, draw_y + 28, car, 0, 0);
        arcade_text_color_set(color);
        arcade_time_digits(ordering, draw_x + 170, draw_y + 28, time);
        if (footer)
        {
            uint32 width;
            snprintf(count_text, sizeof(count_text), "%d", blocks);
            width = font_string_width_measure(1, count_text) - (sint32)strlen(count_text);
            font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x - (width - 234), draw_y + 28, count_text, 0, 0);
            font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), draw_x + 236, draw_y + 28, race_strings.sector, 0, 0);
        }
    }
    replay_row_corners(corners, center_x - 144, y_bits, center_x + 143, y_bits + 37);
    if (mode >= 3 && mode < 5)
    {
        color = background * 126u & 0xFF00 | ((sint32)(background * 79u) >> 7 & 255u) << 16;
    }
    else
    {
        color = (sint32)(background * 63u) >> 7 & 255 | background * 62u & 0xFF00;
    }
    arcade_fill_rect(ordering, corners, color | 0x02000000);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 0x220));
}

uint32 arcade_demonstration_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity)
{
    uint32 half;
    FUNCTION_MARKER(0x800282A8, "GTOS.EXE");
    arcade_replay_list_draw(ordering, x, y, framebuffer, intensity, 3, 0);
    half = intensity >> 1;
    arcade_background_draw(ordering + 8000, x, y, half, half, half);
    return 0;
}

const char *const theater_hints[5] = {arcade_strings.watch, arcade_strings.rename, arcade_strings.erase, arcade_strings.play_demo, arcade_strings.end};

/* replay menu layout and caption from complete original MIPS */
uint32 arcade_theater_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity)
{
    sint32 height, width, half;
    const char *caption;
    FUNCTION_MARKER(0x8001DFC4, "GTOS.EXE");

    height = menu_list_extent(&arcade_selectors.theater);
    arcade_selector_draw(ordering, &arcade_selectors.theater, (uint32)x + 76, y - ((uint32)(height >> 1) - 120), framebuffer, intensity, NULL);
    caption = theater_hints[arcade_selectors.theater.selected];
    arcade_text_flags_set(0);
    arcade_font_select(2);
    half = intensity >> 1;
    arcade_text_color_set(menu_gray(half));
    width = font_string_width_measure(2, caption) - (sint32)strlen(caption);
    if (arcade_navigation.caption == 1)
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - ((uint32)(width >> 1) - 160), (uint32)y + 210, caption, 0, 0);
    arcade_background_draw(ordering + 8000, x, y, half, half, half);
    return 0;
}
