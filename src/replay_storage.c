#include "arcade_program.h"
#include "arcade_scenes.h"
#include "game_services.h"
#include "game_state.h"
#include "replay.h"
#include "save.h"
#include "game_runtime.h"
#include <string.h>
#include <stddef.h>

sint32 race_replay_menu_initialize(void)
{
    menu_selector_reset(&race_selectors.theater);
    /* retain original indices and hints while omitting card-file renaming */
    race_selectors.theater.rows[1].flags = race_selectors.theater.rows[1].flags & 0x80 | 0x48;
    menu_asset_activate(6);
    return 0;
}

static void replay_menu_sound(uint32 arcade_mode, sint32 effect)
{
    if (arcade_mode)
        arcade_ui_effect_play(effect);
    else
        menu_sound(effect);
}

static sint32 replay_menu_tick(uint32 arcade_mode)
{
    const MENU_NAVIGATION *navigation = arcade_mode ? &arcade_navigation : &race_navigation;
    VERTICAL_MENU *selector = arcade_mode ? &arcade_selectors.theater : &race_selectors.theater;
    sint32 previous, selected, result;

    if (arcade_mode)
        arcade_page_music_poll();
    else
        menu_stream_check();
    if (!navigation->enabled)
        return 0;
    (arcade_mode ? arcade_caption_enable : menu_caption_enable)();
    previous = selector->selected;
    if (previous == 1)
    {
        previous = 0;
        selector->selected = (sint8)previous;
    }
    selected = arcade_mode ? arcade_selector_input(selector, &arcade_pads[0]) : menu_selector_input(selector, &race_menu_pads[0]);
    /* the shared selector blocks confirmation but does not skip hidden rows */
    if (selector->selected == 1)
        selector->selected = (sint8)(previous == 0 ? 2 : 0);
    switch (selected)
    {
        case -2:
        case 4:
            replay_menu_sound(arcade_mode, 2);
            return 1;
        case -1:
        case 1:
            return 0;
        case 0:
            replay_menu_sound(arcade_mode, 4);
            result = arcade_mode ? arcade_replay_load() : race_replay_load();
            if (result != 1)
            {
                replay_menu_sound(arcade_mode, 6);
                return 0;
            }
            replay_menu_sound(arcade_mode, 5);
            if (arcade_mode)
                arcade_menu_push(&arcade_pages.delay);
            else
                menu_push(&race_pages.record_delay);
            return 3;
        case 2:
            replay_menu_sound(arcade_mode, 4);
            result = replay_delete();
            replay_menu_sound(arcade_mode, result == 1 ? 5 : 6);
            return 0;
        case 3:
            replay_menu_sound(arcade_mode, 4);
            /* the original in-memory list initializes its own record workspace */
            if (arcade_mode)
                arcade_menu_push(&arcade_pages.demos);
            else
                menu_push(&race_pages.demos);
            return 3;
        default:
            replay_menu_sound(arcade_mode, 4);
            if (arcade_mode)
                arcade_menu_push(&arcade_pages.exit_delay);
            else
                menu_push(&race_pages.exit_delay);
            return 3;
    }
}

sint32 race_replay_menu_tick(void)
{
    return replay_menu_tick(0);
}

sint32 arcade_replay_menu_tick(void)
{
    return replay_menu_tick(1);
}

sint32 arcade_replay_menu_initialize(void)
{
    arcade_theater_open();
    /* preserve the original indices while hiding card-file renaming */
    arcade_selectors.theater.rows[1].flags = arcade_selectors.theater.rows[1].flags & 0x80 | 0x48;
    return 0;
}

sint32 replay_delete(void)
{
    return save_section_store(SAVE_REPLAY, 0, 0);
}

typedef struct
{
    uint32 magic, bytes, checksum;
} REPLAY_HEADER;

_Static_assert(sizeof(REPLAY_HEADER) == 12, "replay file header");

static sint32 replay_read(uint32 arcade_mode, uint32 ghost, uint32 exec_mode, uint32 course, uint32 run_mode)
{
    const uint32 capacity = sizeof(REPLAY_HEADER) + 2 * sizeof(RACE_REPLAY);
    uint8 *file = temp_acquire(capacity);
    sint32 result = save_section_load(SAVE_REPLAY, file, capacity);
    if (result <= 0)
    {
        temp_release(file);
        return result;
    }
    REPLAY_HEADER header;
    if ((uint32)result < sizeof(header) + 852u)
        goto invalid;
    memcpy(&header, file, sizeof(header));
    const uint8 *data = file + sizeof(header);
    if (header.magic != 0x314C5052 || header.bytes != (uint32)result - sizeof(header))
        goto invalid;
    uint32 lengths[2] = {0, 0};
    uint32 count = data[817] == 2 ? 2 : 1;
    uint32 offset = 0;
    for (uint32 slot = 0; slot < count; ++slot)
    {
        uint16 length;
        if (header.bytes - offset < 852)
            goto invalid;
        memcpy(&length, data + offset + offsetof(RACE_REPLAY, input) + offsetof(REPLAY_INPUT, length), sizeof(length));
        lengths[slot] = race_record_size(length);
        if (lengths[slot] > sizeof(RACE_REPLAY) || lengths[slot] > header.bytes - offset)
            goto invalid;
        offset += lengths[slot];
    }
    if (offset != header.bytes || data_checksum(data, header.bytes) != header.checksum)
        goto invalid;
    RACE_REPLAY *records = arcade_mode ? arcade_status.records : race_status.records;
    if (ghost)
    {
        exec_mode = (exec_mode & 0x7F) - (exec_mode & 0x80);
        if (data[816] != exec_mode || data[817] != (uint8)run_mode || data[404] != (uint8)course)
            goto invalid;
        memset(&records[1], 0, sizeof(records[1]));
        memcpy(&records[1], data, lengths[0]);
        if (arcade_mode)
            arcade_replay_import_hook();
        else
            race_cars_invalidate();
    }
    else
    {
        for (uint32 slot = 0; slot < count; ++slot)
        {
            memset(&records[slot], 0, sizeof(records[slot]));
            memcpy(&records[slot], data, lengths[slot]);
            data += lengths[slot];
        }
    }
    temp_release(file);
    return 1;

invalid:
    temp_release(file);
    return -1;
}

static sint32 replay_save(uint32 arcade_mode)
{
    const RACE_REPLAY *records = arcade_mode ? arcade_status.records : race_status.records;
    uint32 count = records[0].config.run_mode == 2 ? 2 : 1;
    uint32 lengths[2];
    for (uint32 slot = 0; slot < count; ++slot)
    {
        lengths[slot] = race_record_size(records[slot].input.length);
        if (lengths[slot] > sizeof(RACE_REPLAY))
            return -1;
    }
    REPLAY_HEADER header = {0x314C5052, arcade_mode ? arcade_replay_size() : race_records_size(), 0};
    uint8 *file = temp_acquire(sizeof(header) + header.bytes);
    uint8 *data = file + sizeof(header);
    memcpy(data, &records[0], lengths[0]);
    if (count == 2)
        memcpy(data + lengths[0], &records[1], lengths[1]);
    header.checksum = data_checksum(data, header.bytes);
    memcpy(file, &header, sizeof(header));
    sint32 result = save_section_store(SAVE_REPLAY, file, (sint32)(sizeof(header) + header.bytes));
    temp_release(file);
    return result;
}

sint32 race_replay_save(void)
{
    return replay_save(0);
}

sint32 race_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode)
{
    return replay_read(0, 1, exec_mode, course, run_mode);
}

sint32 race_replay_load(void)
{
    return replay_read(0, 0, 0, 0, 0);
}

sint32 arcade_replay_save(void)
{
    return replay_save(1);
}

sint32 arcade_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode)
{
    return replay_read(1, 1, exec_mode, course, run_mode);
}

sint32 arcade_replay_load(void)
{
    return replay_read(1, 0, 0, 0, 0);
}
