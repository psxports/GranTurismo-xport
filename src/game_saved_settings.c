#include <string.h>
#include <stdio.h>

#include "replay.h"
#include "vehicle_setup.h"
#include "game_state.h"
#include "game_services.h"

uint32 menu_saved_entry_commit(SAVED_SETUP *entries, sint32 index, const char *name)
{
    FUNCTION_MARKER(0x80047054, "GTMAIN.EXE");
    if ((uint32)index >= 120)
        return 0;
    size_t length = strlen(name);
    if (length >= sizeof(entries[index].name))
        return 0;
    entries[index].setup = race_roster.setup[0];
    memcpy(entries[index].name, name, length + 1);
    entries[index].active = 1;
    return 1;
}

/* GTMAIN.EXE 800479F0 */
sint32 menu_roster_item_select(const PAD_STATE *input)
{
    sint32 previous = race_selectors.setups.selected, selected = -1, result = -1;
    uint32 buttons = input->pressed | input->repeated;
    sint32 kind;
    if (buttons & 0x100)
    {
        menu_sound(0);
        menu_list_select(&race_selectors.setups, previous - 10);
    }
    else if (buttons & 0x200)
    {
        menu_sound(0);
        menu_list_select(&race_selectors.setups, previous + 10);
    }
    else
        selected = menu_selector_input(&race_selectors.setups, input);
    if (selected == -2)
        return -2;
    if (selected == -1)
        return result;
    kind = race_settings_menu.flags[selected];
    if (!kind)
    {
        result = race_settings_menu.slots[selected];
    }
    else if (kind == 2)
        result = 120;
    else
        menu_sound(6);
    printf("select %d\n", result);
    return result;
}

/* GTMAIN.EXE 80047F04 */
sint32 menu_saved_entry_input(uint32 owner, const PAD_STATE *input)
{
    return settings_saved_entry_input(owner, input, &race_settings_menu, &race_selectors.setups, menu_sound, menu_selector_input, race_setup_save_list_build);
}

sint32 settings_saved_entry_input(uint32 owner, const PAD_STATE *input, SETTINGS_MENU *menu, VERTICAL_MENU *selector, uint32 (*sound)(sint32), sint32 (*select_input)(VERTICAL_MENU *, const PAD_STATE *), uint32 (*rebuild)(uint32))
{
    sint32 countdown = menu->countdown;
    sint32 selected, current, kind;
    uint32 buttons;
    if (countdown > 0)
    {
        menu->countdown = countdown - 1;
        if (countdown == 1)
        {
            selected = selector->selected;
            printf("delete<%d>\n", selected);
            menu_saved_entry_delete(menu->file.entries, selector->selected);
            rebuild(owner);
            menu->deleting = 1;
        }
        return -3;
    }
    menu->deleting = 0;
    menu->countdown = 0;
    if ((input->held & 0x0C00) == 0x0C00)
        menu->deleting = 1;
    current = selector->selected;
    buttons = input->pressed | input->repeated;
    selected = -1;
    if (buttons & 0x0100)
    {
        sound(0);
        menu_list_select(selector, current - 10);
    }
    else if (buttons & 0x0200)
    {
        sound(0);
        menu_list_select(selector, current + 10);
    }
    else
        selected = select_input(selector, input);
    if (menu->deleting)
    {
        if (selected == -2)
            return -2;
        if (selected == -1)
            return -3;
        kind = menu->flags[selected];
        if (kind == 2)
            return 120;
        if (kind == 3)
            sound(6);
        else
        {
            menu->countdown = 16;
            sound(1);
        }
        return -3;
    }
    if (selected == -2)
        return -2;
    if (selected == -1)
        return -1;
    if (menu->flags[selected] == 2)
        selected = 120;
    else
        selected = menu->slots[selected];
    printf("select %d\n", selected);
    return selected;
}

/* Decrement the halfword counter before testing its signed low half */
/* GTMAIN.EXE 8004A964 */
uint32 record_delay_tick(void)
{
    uint32 value = replay_menu.delay - 1;
    replay_menu.delay = (uint16)value;
    return (sint32)(value << 16) < 1 ? 7 : 0;
}

/* GTMAIN.EXE 8004A148 */
uint32 menu_entry_name_request_prepare(void)
{
    sint32 index;
    menu_resource_request_initialize(&replay_editor, 31, 256);
    index = (sint16)replay_menu.name_index;
    if (index >= 0)
    {
        if (index >= 64 || !replay_menu.directory)
            game_failure("replay name index", index);
        return menu_name_text_set(&replay_editor, replay_menu.directory->entries[index].name);
    }
    return index;
}

/* GTMAIN.EXE 800336D8 */
sint32 menu_name_commit_tick(void)
{
    uint32 copy_default = 0;
    RACE_PAGE *descriptor;
    sint32 selected, index;
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    selected = menu_name_edit(&result_editor, &race_menu_pads[0]);
    if (selected != 0)
    {
        if (selected == -2)
            menu_sound(6);
        return 0;
    }
    uint32 bytes = result_editor.length + 1;
    if (bytes > (result_panel.mode >= 3 && result_panel.mode != 6 ? 12u : 4u))
        game_failure("record name", bytes);
    const char *name = result_editor.text;
    RESULT_RECORDS records = result_panel.records;
    switch ((sint8)result_panel.mode)
    {
        case 0:
        case 1:
        case 6:
            if (result_panel.flags & 1)
            {
                memcpy(records.lap->name, name, bytes);
                printf(result_panel.mode ? "lap name <%s>\n" : "new lap <%s>\n", name);
            }
            index = result_panel.mode ? (sint16)result_panel.index : (result_panel.flags & 2 ? 0 : -1);
            if (index >= 0)
            {
                if (index >= 8)
                    game_failure("arcade name", index);
                memcpy(records.totals[index].name, name, bytes);
                printf("new total <%s>\n", name);
            }
            break;
        case 3:
        case 4:
            index = (sint16)result_panel.index;
            if (index >= 0)
            {
                if (index >= 20)
                    game_failure("trial name", index);
                memcpy(records.first[index].name, name, bytes);
                printf("drug name %d <%s><%s>\n", index, name, records.first[index].name);
            }
            copy_default = 1;
            break;
        case 5:
        case 7:
        case 8:
            if (result_panel.flags & 1)
            {
                memcpy(records.first->name, name, bytes);
                printf("new lap <%s>\n", name);
            }
            if (result_panel.flags & 2)
            {
                memcpy(records.second->name, name, bytes);
                printf("new total <%s>\n", name);
            }
            copy_default = 1;
            break;
        default:
            printf("????? unknown game mode.\n");
            break;
    }
    if (copy_default)
        memcpy(race_status.driver_name, name, bytes);
    menu_sound(4);
    if (result_panel.panel)
    {
        machine_request_bind(&menu_effects.result_request, 1, &race_pages.exit_delay, 17, 1);
        descriptor = &race_pages.machine;
    }
    else
        descriptor = &race_pages.exit_delay;
    menu_push(descriptor);
    return 3;
}

/* GTMAIN.EXE 8002E208 */
void race_timing_flag_clear(void)
{
    race_session.timing.message_ticks = 0;
}

/* GTMAIN.EXE 8003B91C */
/* GTOS.EXE 80022AAC */
uint32 menu_state_capture(VERTICAL_MENU *state)
{
    uint32 value = (uint8)state->selected;
    state->previous = (sint8)value;
    return value;
}

/* GTMAIN.EXE 8003C314 */
/* GTOS.EXE 80028BF0 */
void menu_resource_request_initialize(NAME_EDITOR *request, uint16 capacity, uint16 width)
{
    if (capacity >= sizeof(request->text))
        game_failure("editor size", capacity);
    *request = (NAME_EDITOR){.width = width, .capacity = capacity};
}

/* GTMAIN.EXE 8003C37C */
/* GTOS.EXE 80028C58 */
sint32 menu_glyph_index(sint8 column, sint8 row)
{
    if (row >= 6)
        return -1;
    return row * 16 + column + 32;
}

/* GTMAIN.EXE 8002CE68 */
sint32 race_pause_menu_measure(void)
{
    if (!pause_menu.items)
        race_text_bind(NULL);
    uint32 maximum = 0, count = 0, selector, width, height;
    sint32 y;
    race_session.paused = 0;
    pause_menu.disconnected[0] = 0;
    pause_menu.disconnected[1] = 0;
    pause_menu.selected = 0;
    selector = pause_menu.items[0];
    while (selector)
    {
        uint32 length = (uint32)strlen(pause_item_text(selector));
        if ((sint32)maximum < (sint32)length)
            maximum = length - 1;
        ++count;
        selector = pause_menu.items[count];
    }
    width = maximum * 9 + 4;
    height = count * 10 + 4;
    pause_menu.width = width;
    pause_menu.height = height;
    pause_menu.x = (320 - (sint16)width) >> 1;
    y = (240 - (sint16)height) >> 1;
    pause_menu.count = count;
    pause_menu.y = y;
    return y;
}

/* GTMAIN.EXE 8002D81C */
void race_recorder_stop(REPLAY_INPUT *stream)
{
    uint32 previous;
    if (!stream)
        return;
    previous = stream->stopped;
    stream->stopped = 1;
    if (!previous && ((sint32)stream->duration) >= 0)
        race_input_record_flush(stream);
}

/* GTMAIN.EXE 80020534 */
uint32 race_recorders_stop(void)
{
    sint32 count = race_roster.active_count, index = 0;
    uint32 result;
    if (count <= 0)
        return count;
    do
    {
        RACE_VEHICLE *car = &race_session.vehicles[index];
        sint32 kind = (sint16)car->controller;
        if (kind < 4 && kind >= 2)
            race_recorder_stop(race_session.recorders[index]);
        count = race_roster.active_count;
        ++index;
        result = 2u * index;
    } while (index < count);
    return result;
}

/* GTMAIN.EXE 800207D0 */
uint32 race_points_save(void)
{
    uint32 result = (uint32)race_status.launch.run_mode << 8 | (uint32)race_status.launch.variant << 16;
    sint32 index, count;
    if (result != 0x00010300)
        return result;
    count = race_roster.slot_count;
    if (count > ROSTER_CAPACITY)
        game_failure("race points count", (uint32)count);
    for (index = 0; index < count; ++index)
    {
        race_roster.points[index] = race_session.standings[index].points;
    }
    return race_points_print("Save");
}

/* GTMAIN.EXE 800205D0 */
uint32 race_session_save(void)
{
    if (race_session.replay == 1)
        return 1;
    race_recorders_stop();
    car_configuration_export();
    return race_points_save();
}

/* GTMAIN.EXE 8002CB28 */
/* GTOS.EXE 80010D74 */
uint32 race_record_size(uint16 length)
{
    return length + 854 & 0xFFFFFFFC;
}

/* GTMAIN.EXE 8002CB98 */
void race_record_copy(RACE_REPLAY *record, const uint8 *source, uint32 size)
{
    if (size < 852 || size > 9044)
    {
        game_failure("replay record size", size);
    }
    memset(record, 0, sizeof(*record));
    memcpy(record, source, size);
}

/* GTMAIN.EXE 8002CBEC */
void race_record_publish(const uint8 *source, uint32 bytes)
{
    uint32 size = replay_payload_size(source, bytes);
    race_record_copy(&race_status.records[1], source, size);
    race_cars_invalidate();
}

/* GTMAIN.EXE 800484F8 */
sint32 menu_resource_status(const PAD_STATE *mode)
{
    sint32 result;
    result = menu_name_edit(&setup_editor, mode);
    if (result == -2)
        return -2;
    return result == 0 ? 0 : -1;
}

/* GTMAIN.EXE 8004A2A4 */
void race_replay_set_entry(REPLAY_DIRECTORY *directory, uint32 index, const REPLAY_ENTRY *entry)
{
    if (index >= 64)
        game_failure("replay entry", index);
    REPLAY_ENTRY *target = &directory->entries[index];
    target->first_block = entry->first_block;
    target->blocks = entry->blocks;
    target->car = entry->car;
    target->exec_mode = entry->exec_mode;
    target->subtype = entry->subtype;
    target->run_mode = entry->run_mode;
    target->course = entry->course;
    target->time = entry->time;
    target->checksum = entry->checksum;
    race_replay_name_set(directory, index, entry->name);
}

/* GTMAIN.EXE 80023280 */
uint32 race_results_panel_draw(uint8 *ordering, uint32 mode, uint32 show_hints)
{
    sint32 count;
    FUNCTION_MARKER(0x80023280, "GTMAIN.EXE");
    count = (sint32)((uint32)race_session.result_timer << 16) >> 19;
    if (mode)
        event_points_table_draw(ordering, 64, count, mode - 1);
    else
        race_time_roster_draw(ordering, 64, count);
    race_label_panel_draw(ordering, 15, 112);
    if (show_hints && count >= 6)
        race_result_hints_draw(ordering, race_messages.replay, race_messages.next);
    return race_screen_rectangle_draw(ordering);
}

/* GTMAIN.EXE 800484C0 */
sint32 menu_name_keyboard_panel_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    return menu_name_keyboard_draw(ordering, &setup_editor, x + 32u, y + 48u, intensity);
}

/* GTMAIN.EXE 8001D438 */
sint32 camera_saved_pose_load(RACE_CAMERA *camera)
{
    const CAMERA_INTERVAL *saved = race_session.camera_interval;
    camera_projection_set(camera, saved->fixed.projection);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera->pose.position[axis] = saved->fixed.position[axis];
    }
    const sint16 *angles = saved->fixed.angles;
    model_rotation(&camera->pose.rotation, angles[1], angles[0], angles[2]);
    sint32 segment = course_segment_find(saved->range.segment, saved->fixed.position);
    camera->segment = (sint16)segment;
    return segment;
}

/* GTMAIN.EXE 8002CC9C */
void race_records_export(uint8 *destination)
{
    uint32 count = race_status.records[0].config.run_mode == 2 ? 2 : 1;
    for (uint32 slot = 0; slot < count; ++slot)
    {
        const RACE_REPLAY *record = &race_status.records[slot];
        uint32 size = race_record_size(record->input.length);
        if (size > sizeof(*record))
            game_failure("replay export size", size);
        memcpy(destination, record, size);
        destination += size;
    }
}
