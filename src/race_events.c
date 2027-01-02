#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "ending.h"
#include "game_runtime.h"
#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 car_selection_copy(uint32 index, const CAR_SETUP *source)
{
    FUNCTION_MARKER(0x8001E810, "GTMAIN.EXE");
    if (index >= 2)
        game_failure("selected car settings", index);
    race_roster.setup[index] = *source;
    return car_selection_bind(index);
}

uint32 part_setting_offset_get(uint32 category)
{
    static const uint8 offsets[39] = {24, 8, 28, 24, 24, 12, 20, 12, 12, 64, 12, 48, 0, 0, 0, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 0, 0, 0};
    if (category >= 39)
        game_failure("part setting", category);
    return offsets[category];
}

const PART_SECTION *parts_table(uint32 category)
{
    FUNCTION_MARKER(0x8001EB94, "GTMAIN.EXE");
    if (category >= 39)
        game_failure("part category", category);
    return &car_info.sections[category];
}

const char *parts_car_name_get(uint32 car)
{
    sint32 index;
    FUNCTION_MARKER(0x8001EB3C, "GTMAIN.EXE");
    index = car_find(car_model_code(car));
    return resource_name_get(index);
}

uint32 parts_count_get(uint32 category)
{
    FUNCTION_MARKER(0x8001EBC4, "GTMAIN.EXE");
    if (category >= 39)
        game_failure("parts category", category);
    return parts_count_at(&car_info.sections[category]);
}

uint32 parts_count_at(const PART_SECTION *section)
{
    FUNCTION_MARKER(0x8001EBDC, "GTMAIN.EXE");
    return section->count;
}

const uint8 *parts_selected_record(uint32 category, uint32 selection)
{
    static const uint8 offsets[39] = {18, 1, 18, 19, 0, 6, 0, 6, 6, 56, 6, 43, 0, 0, 0, 24, 12, 20, 16, 0, 24, 24, 12, 60, 24, 8, 28, 24, 24, 12, 20, 12, 12, 64, 12, 48, 0, 0, 0};
    FUNCTION_MARKER(0x8006C0F4, "GTMAIN.EXE");
    if (category >= 39)
        game_failure("part label category", category);
    const PART_SECTION *section = &car_info.sections[category];
    if (offsets[category] + 8u > section->stride)
        game_failure("label offset", category);
    return part_record(section, selection) + offsets[category];
}

char *parts_label(uint32 category, uint32 selection, char *destination, uint32 capacity)
{
    FUNCTION_MARKER(0x8001EBF4, "GTMAIN.EXE");
    const uint8 *record = parts_selected_record(category, selection);
    const PART_SECTION *section = &car_info.sections[category];
    uint32 used = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        uint16 group, index, count;
        memcpy(&index, record + i * 4, 2);
        memcpy(&group, record + i * 4 + 2, 2);
        if (group >= section->label_count)
            game_failure("part label group", group);
        const uint8 *list = section->labels[group];
        memcpy(&count, list, 2);
        if (index >= count)
            game_failure("part label index", index);
        const uint8 *text = resource_records_end(list, index, section->end);
        if (text[0] >= capacity - used)
            game_failure("part label capacity", capacity);
        const char *value = (const char *)(text + 1);
        size_t length = strlen(value);
        memcpy(destination + used, value, length + 1);
        used += (uint32)length;
    }
    return destination;
}

void race_settings_reset(void)
{
    FUNCTION_MARKER(0x8001F900, "GTMAIN.EXE");
    race_tuning.saved = race_tuning.settings;
}

uint32 race_opponent_restore(void)
{
    uint32 selection, value, result;
    FUNCTION_MARKER(0x8001FAE0, "GTMAIN.EXE");
    CAR_SETUP *setup = &race_status.records[1].config.setup[0];
    race_roster.setup[1] = *setup;
    selection = setup->equipment[0];
    value = race_status.records[1].config.car_id[0];
    race_roster.cars[1].grid_pos = 0;
    result = selection >> 12;
    race_roster.cars[1].id = (uint16)value;
    race_roster.cars[1].variant = (uint8)result;
    return result;
}

uint32 race_selector_set(sint32 selector)
{
    uint32 result;
    FUNCTION_MARKER(0x800204EC, "GTMAIN.EXE");
    result = vehicle_options_apply(&race_session.vehicles[0].dynamics, -1, -1, selector);
    race_roster.setup[0].variant = (uint8)selector;
    race_status.records[0].config.setup[0].variant = (uint8)selector;
    return result;
}

static void roster_adjust_ranks(void)
{
    FUNCTION_MARKER(0x80020884, "GTMAIN.EXE");
    uint8 rank = race_roster.ranks[0];
    if (!rank)
        return;
    race_roster.ranks[0] = 0;
    for (uint32 i = 1; i < ROSTER_CAPACITY; ++i)
    {
        if (race_roster.ranks[i] < rank)
            ++race_roster.ranks[i];
    }
}

uint32 race_state_checkpoint(void)
{
    FUNCTION_MARKER(0x80021334, "GTMAIN.EXE");
    uint32 count = (uint16)race_roster.slot_count;
    race_session.points_leader = race_session.time_leader;
    if ((sint16)count <= 0)
        return count << 16;
    if (count > ROSTER_CAPACITY)
        game_failure("standings count", count);
    for (uint32 i = 0; i < count; ++i)
    {
        RACE_STANDING *entry = &race_session.standings[i];
        entry->next_points = entry->next_time;
    }
    return count * 2;
}

sint32 race_rank_print(const char *label)
{
    uint32 index;
    FUNCTION_MARKER(0x80020684, "GTMAIN.EXE");
    printf("%s - point:", label);
    for (index = 0; index < ROSTER_CAPACITY; ++index)
    {
        printf(" %d", race_roster.ranks[index]);
    }
    return printf("\n");
}

sint32 race_ranks_reset(void)
{
    uint32 index;
    FUNCTION_MARKER(0x800206E8, "GTMAIN.EXE");
    memset(race_roster.points, 0, sizeof(race_roster.points));
    for (index = 0; index < ROSTER_CAPACITY; ++index)
    {
        race_roster.ranks[index] = (uint8)index;
    }
    return race_points_print("Clear");
}

sint32 race_rank_reorder(void)
{
    CAR_SPECIFICATION configurations[ROSTER_CAPACITY];
    RACE_CAR_ENTRY cars[ROSTER_CAPACITY];
    uint16 selections[ROSTER_CAPACITY], points[ROSTER_CAPACITY];
    uint32 index;
    FUNCTION_MARKER(0x800208F8, "GTMAIN.EXE");
    race_rank_print("PrevRank");
    roster_adjust_ranks();
    race_rank_print("PostRank");
    memcpy(configurations, race_roster.specs, sizeof(configurations));
    memcpy(cars, race_roster.cars, sizeof(cars));
    memcpy(points, race_roster.points, sizeof(points));
    memcpy(selections, race_roster.selections, sizeof(selections));
    race_points_print("PrevAdj");
    for (index = 0; index < 6; ++index)
    {
        uint32 rank = race_roster.ranks[index];
        if (rank >= ROSTER_CAPACITY || index && !rank)
            game_failure("race roster rank", rank);
        race_roster.specs[rank] = configurations[index];
        race_roster.cars[rank] = cars[index];
        race_roster.points[rank] = points[index];
        if (index)
        {
            race_roster.selections[rank - 1] = selections[index - 1];
        }
    }
    return race_points_print("PostAdj");
}

uint32 vehicle_options_apply(VEHICLE_DYNAMICS *context, sint32 first, sint32 second, sint32 third)
{
    FUNCTION_MARKER(0x8004EF9C, "GTMAIN.EXE");
    if (first != -1)
        race_car_kind_set(&context->parameters, first);
    if (second != -1)
    {
        sint32 current = (sint8)context->mode;
        if (second != current && current != 4 && second != 4)
            race_car_mode_set(context, second);
    }
    if (third != -1)
        return race_vehicle_variant_set(context, third);
    return 0xFFFFFFFF;
}

static uint32 race_award(uint32 place)
{
    static const uint8 points[ROSTER_CAPACITY] = {9, 6, 4, 3, 2, 1};
    if (place >= ROSTER_CAPACITY)
        game_failure("points place", place);
    return points[place];
}

uint32 race_points_rank_update(void)
{
    FUNCTION_MARKER(0x800213B4, "GTMAIN.EXE");
    sint32 count = race_roster.active_count;
    if (count <= 0 || count > ROSTER_CAPACITY)
        game_failure("points entries", (uint32)count);
    race_session.points_leader = NULL;
    for (sint32 i = 0; i < count; ++i)
    {
        RACE_STANDING *entry = &race_session.standings[i];
        entry->points = (uint16)(entry->points + race_award(entry->place));
        RACE_STANDING **link = &race_session.points_leader;
        while (*link && entry->points < (*link)->points)
        {
            link = &(*link)->next_points;
        }
        entry->next_points = *link;
        *link = entry;
    }
    uint32 rank = 0;
    for (RACE_STANDING *entry = race_session.points_leader; entry != race_session.standings; entry = entry->next_points)
    {
        ++rank;
    }
    race_session.points_rank = rank;
    return count * 2;
}

uint32 race_record_context_check(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80022018, "GTMAIN.EXE");
    result = race_status.records[1].config.exec_mode | (uint32)race_status.records[1].config.run_mode << 8;
    if ((race_status.launch.exec_mode | (uint32)race_status.launch.run_mode << 8) != result)
        goto clear_record;
    result = race_status.records[1].config.course;
    if ((uint32)race_session.course != result)
        goto clear_record;
    {
        result = 1;
        if (((sint16)race_session.laps) != race_status.records[1].config.laps)
            goto clear_record;
    }
    if (!race_is_hifi() && race_status.records[1].config.frame_interval == race_session.frame_interval)
        return result;
clear_record:
    race_status.records[1].config.car_count = 0;
    return result;
}

sint32 race_driver_setup_if_needed(uint32 kind)
{
    sint32 state;
    FUNCTION_MARKER(0x80022120, "GTMAIN.EXE");
    state = race_resources.models_loaded;
    if (state)
        return state;
    race_driver_configurations(kind, 1, 3);
    return race_track_invalidate();
}

uint32 race_record_update(uint32 total)
{
    sint32 enabled;
    uint32 previous, result;
    uint8 count;
    FUNCTION_MARKER(0x80022090, "GTMAIN.EXE");
    enabled = (sint8)race_session.record_enabled;
    if (!enabled)
        return enabled;
    previous = race_status.records[1].times.total;
    count = race_status.records[1].config.car_count;
    result = total < previous;
    if (!result && count)
        return result;
    printf("ntotal = %08X, total = %08X, count = %d\n", total, previous, count);
    race_status.records[1] = race_status.records[0];
    race_roster.specs[1] = race_roster.specs[0];
    race_cars_invalidate();
    return result;
}

uint32 event_result_category(void)
{
    FUNCTION_MARKER(0x80022708, "GTMAIN.EXE");
    switch (race_status.launch.event)
    {
        case 0:
            return 9;
        case 1:
            return 10;
        case 2:
            return 11;
        case 3:
        case 19:
        case 20:
            return 12;
        case 4:
        case 6:
            return 6;
        case 5:
        case 21:
            return 7;
        case 7:
        case 8:
        case 9:
            return 4;
        case 15:
            return 8;
        case 16:
        case 17:
        case 18:
            return 5;
        default:
            return 3;
    }
}

DRIVER_TIME *event_result_record(void)
{
    FUNCTION_MARKER(0x8002278C, "GTMAIN.EXE");
    static const uint8 start[22] = {0, 3, 6, 10, 16, 21, 32, 26, 29, 35, 38, 39, 40, 41, 42, 43, 46, 51, 56, 61, 62, 63};
    if ((uint32)race_status.launch.event >= 22)
        return NULL;
    uint32 index = start[race_status.launch.event];
    if ((uint32)race_status.launch.event < 10 || (uint32)race_status.launch.event >= 15 && (uint32)race_status.launch.event < 19)
        index += race_status.launch.race;
    if (index >= 64)
        game_failure("event record", index);
    return race_status.profile.results.events[index];
}

uint32 event_opponents_generate(void)
{
    uint32 selected;
    FUNCTION_MARKER(0x800229D0, "GTMAIN.EXE");
    selected = race_roster.setup[0].equipment[0];
    roster_generate(current_race_event()->opponents, 5, (selected & 4095) - 1, selected >> 12);
    /* The five-entry commit exits with a false loop condition in V0 */
    return 0;
}

uint32 event_race_parameter(void)
{
    FUNCTION_MARKER(0x80022A24, "GTMAIN.EXE");
    const RACE_EVENT *event = current_race_event();
    uint32 race = race_status.launch.race;
    if (race >= event->races)
        game_failure("race parameter", race);
    return event->parameters[race];
}

uint32 event_race_has_next(void)
{
    FUNCTION_MARKER(0x80022A64, "GTMAIN.EXE");
    return race_status.launch.race + 1u < current_race_event()->races;
}

uint32 event_prize_award(uint32 mode)
{
    uint32 amount = 0, balance;
    sint32 rank;
    FUNCTION_MARKER(0x80022D34, "GTMAIN.EXE");
    const uint32 *prizes = current_race_event()->prizes;
    rank = (sint8)race_session.players[0].finish;
    if (mode)
    {
        if ((uint32)(rank + 1) >= 8)
            game_failure("prize rank", rank);
        amount = prizes[rank + 1];
    }
    else if (!rank)
    {
        amount = prizes[0];
    }
    balance = race_status.profile.career.balance + amount;
    if ((sint32)balance > 1999999999)
        balance = 2000000000;
    race_status.profile.career.balance = balance;
    return reward_panel_run(mode, rank, amount, balance, 0);
}

uint32 event_championship_award(void)
{
    uint32 amount = 0, flags = 0, event, balance, result;
    sint32 rank, best;
    FUNCTION_MARKER(0x80022DD4, "GTMAIN.EXE");
    if (race_session.single_course)
        rank = (sint8)race_session.players[0].finish;
    else
        rank = (sint8)race_session.points_rank;
    const RACE_EVENT *series = current_race_event();
    if (!rank)
    {
        amount = series->prizes[7];
        flags |= 1;
        if (series->award_count)
        {
            uint32 random = frame_random_next();
            const char *car = series->awards[random % series->award_count];
            if (garage_award_car(car))
                flags |= 2;
        }
    }
    balance = race_status.profile.career.balance + amount;
    if ((sint32)balance > 1999999999)
    {
        amount = amount + 2000000000 - balance;
        balance = 2000000000;
    }
    race_status.profile.career.balance = balance;
    if (amount)
        reward_panel_run(1, rank, amount, balance, flags);
    event = race_status.launch.event;
    if (event >= 24)
        game_failure("event place", event);
    best = race_status.profile.results.places[event];
    if (!best || rank + 1 < best)
        best = rank + 1;
    event = race_status.launch.event;
    race_status.profile.results.places[event] = (uint8)best;
    result = race_status.profile.results.places[0] | race_status.profile.results.places[1] << 8 | race_status.profile.results.places[2] << 16;
    if (result == 0x010101)
    {
        result = 3;
        if (!rank && race_status.launch.event == 3)
        {
            result = 0x8008BAF0;
            race_resources.next_program = PROGRAM_ENDING;
        }
    }
    return result;
}

sint32 event_preview_models_load(void)
{
    sint32 first, second;
    uint32 variant;
    const char *environment;
    FUNCTION_MARKER(0x800225F0, "GTMAIN.EXE");
    static const char *const preview_models[] = {"lplbn", "lplan", "lplin"};
    first = car_find("0logn");
    variant = race_status.launch.event;
    if (variant >= 3)
        game_failure("preview model", variant);
    second = car_find(preview_models[variant]);
    memset(race_roster.cars, 0, sizeof(race_roster.cars));
    race_roster.cars[1].variant = 2;
    race_roster.cars[2].variant = 1;
    race_roster.cars[0].id = (uint16)first;
    race_roster.cars[1].id = (uint16)first;
    race_roster.cars[2].id = (uint16)first;
    race_roster.cars[3].id = (uint16)second;
    environment = car_file_environment();
    car_resources_bind(environment, 1);
    course_car_filter(0);
    uint8 *directory = temp_acquire(20480);
    ARCHIVE_TABLE table = car_archive_open(directory, 20480);
    sint32 result = roster_decode_models(&table, 4, &car_models[1], 2);
    temp_release(directory);
    return result;
}

uint32 event_results_begin(void)
{
    FUNCTION_MARKER(0x80022FE8, "GTMAIN.EXE");
    if ((uint32)race_status.launch.variant == 2)
        return 2;
    if (!race_status.launch.variant)
    {
        car_start_delays(event_race_parameter());
        race_session.phase = 6;
    }
    else
    {
        race_session.phase = (uint16)((sint32)race_session.single_course ? 6 : 9);
    }
    race_session.result_timer = (uint16)(race_session.tick_rate << 3);
    race_rank_list_sort();
    race_player_positions();
    race_player_positions_latch();
    return race_state_checkpoint();
}

uint32 event_results_tick(void)
{
    sint32 timer, state;
    uint32 frame_step, ready = 0, result = 0;
    FUNCTION_MARKER(0x80023094, "GTMAIN.EXE");
    timer = (sint16)race_session.result_timer;
    frame_step = race_session.tick_rate;
    if (timer >> 3 >= 6)
        ready = race_result_confirm_pressed();
    state = (sint16)(race_session.phase - 6);
    switch (state)
    {
        case 0:
            --timer;
            result = 1;
            if (!timer)
            {
                if (race_session.replay == 1)
                {
                    result = 3;
                    race_session.action = result;
                }
                else
                {
                    race_session.phase = 7;
                    race_session.demo_overlay = 0;
                    result = race_recorders_stop();
                }
            }
            break;
        case 1:
            ++timer;
            result = 8;
            if (timer >= 48)
                race_session.phase = 8;
            break;
        case 2:
        case 7:
            result = race_choice_input_tick();
            if ((sint32)result >= 0)
            {
                result = result ? 1 : 2;
                race_session.action = result;
            }
            break;
        case 3:
            --timer;
            /* This branch retains the original dispatch target in V0 */
            result = 0x8002317C;
            if (!timer)
            {
                race_recorders_stop();
                result = 10;
                race_session.phase = (uint16)result;
                race_session.demo_overlay = 0;
            }
            break;
        case 4:
        case 5:
            ++timer;
            result = 0;
            if (!ready)
                result = timer < (sint32)(frame_step * 5);
            if (ready || !result)
            {
                if (state == 4)
                {
                    race_state_checkpoint();
                    result = 11;
                }
                else
                {
                    race_points_rank_update();
                    result = 12;
                }
                race_session.phase = (uint16)result;
                timer = 0;
            }
            break;
        case 6:
            result = 13;
            if (ready)
                race_session.phase = (uint16)result;
            else
            {
                ++timer;
                if (timer >= (sint32)(frame_step * 5))
                    race_session.phase = (uint16)result;
            }
            break;
        default:
            break;
    }
    race_session.result_timer = (uint16)timer;
    return result;
}

uint32 event_speed_summary_begin(void)
{
    uint32 frame_step, timer;
    FUNCTION_MARKER(0x80023474, "GTMAIN.EXE");
    frame_step = race_session.tick_rate;
    race_session.phase = 6;
    timer = frame_step * 3;
    race_session.result_timer = (uint16)timer;
    return timer;
}

uint32 event_speed_maximum_begin(void)
{
    uint32 frame_step, timer;
    FUNCTION_MARKER(0x800234A0, "GTMAIN.EXE");
    frame_step = race_session.tick_rate;
    race_session.phase = 7;
    timer = frame_step * 3;
    race_session.result_timer = (uint16)timer;
    return timer;
}

uint32 event_speed_maximum_select(void)
{
    FUNCTION_MARKER(0x800234CC, "GTMAIN.EXE");
    if (race_status.launch.variant == 2)
        return event_speed_maximum_begin();
    return 2;
}

uint32 event_speed_summary_tick(void)
{
    sint32 state;
    FUNCTION_MARKER(0x800234FC, "GTMAIN.EXE");
    state = (sint16)race_session.phase;
    if (state < 6 || state >= 8)
        return state < 6;
    {
        uint32 timer = race_session.result_timer - 1;
        race_session.result_timer = (uint16)timer;
        if ((sint16)timer == -1)
            race_session.action = 3;
    }
    return 3;
}

uint32 event_speed_summary_draw(void)
{
    uint8 *ordering;
    uint32 mode, result, words[1];
    char heading[64], time_text[16];
    sint32 state;
    FUNCTION_MARKER(0x80023554, "GTMAIN.EXE");
    mode = race_status.launch.variant;
    if (mode > 2)
        return 2;
    ordering = render_layers.race_hud.current;
    text_font(3);
    race_text_color_set(0x4080);
    state = (sint16)race_session.phase;
    if (state == 6)
    {
        char elapsed[16];
        time_string_format(elapsed, race_session.timing.lap_times[0]);
        snprintf(heading, sizeof(heading), "%s %s", race_messages.goal_time, elapsed);
    }
    else if (state == 7)
    {
        snprintf(heading, sizeof(heading), "Max %d%s", (sint16)race_session.timing.peak_speed, race_status.profile.options.speed_unit ? "mph" : "km/h");
    }
    if (state == 6 || state == 7)
    {
        sint32 width = font_string_width_measure(3, heading);
        font_string_draw(ordering, (sint32)(320 - (uint32)width) >> 1, 68, heading);
    }
    if (mode == 2)
        race_countdown_block_draw(ordering, 68, 12);
    else
        race_countdown_block_draw(ordering, 68, race_status.launch.variant ? 11 : 10);
    race_instruments_draw(ordering, 238, 150, race_session.vehicles);
    if (mode != 2)
        race_record_label_draw();
    race_status_draw(ordering, 68, race_session.vehicles);
    if (mode != 2)
    {
        time_string_format(time_text, race_session.timing.lap_times[0]);
        text_font(2);
        race_text_color_set(128);
        race_text_draw(ordering, 16, 200, time_text);
        result = race_best_time_draw(ordering, 224, 16);
    }
    else
    {
        FORMAT_ARGUMENTS arguments = {words, NULL, 1, 0};
        text_font(2);
        race_text_color_set(128);
        words[0] = (sint16)race_session.timing.peak_speed;
        arguments.unit = race_status.profile.options.speed_unit ? "mph" : "km/h";
        result = text_format(ordering, 16, 200, "Max %d%s", &arguments);
    }
    return result;
}

uint32 event_points_table_draw(uint8 *ordering, sint32 y, sint32 count, uint32 final_scores)
{
    FUNCTION_MARKER(0x800216A4, "GTMAIN.EXE");
    uint32 index = 0, result = text_font(2);
    for (const RACE_STANDING *entry = race_session.points_leader; entry; entry = entry->next_points)
    {
        char text[32];
        result = (sint32)index < count;
        if (!result)
            break;
        race_text_color_set(entry->player == 1 ? 0x808000 : 0x808080);
        text[0] = (char)(index + 49);
        text[1] = 0;
        font_string_draw(ordering, 16, y, text);
        font_string_draw(ordering, 32, y, resource_name_get(entry->model));
        if (!final_scores)
            snprintf(text, sizeof(text), "%d+%dpts", (int)entry->points, (int)race_award(entry->place));
        else
            snprintf(text, sizeof(text), "%dpts", (int)entry->points);
        sint32 width = font_string_width_measure(2, text);
        result = font_string_draw(ordering, 304 - (uint32)width, y, text);
        y = (uint32)y + 18;
        ++index;
    }
    return result;
}

static uint32 race_vehicle_mode_initialize(sint32 mode, VEHICLE_DYNAMICS *car, uint32 first, uint32 second)
{
    return race_objective_initialize(mode, car, first, second);
}

/* GTMAIN.EXE 80029AA8 */
uint32 race_mode_vehicle_prepare(void)
{
    const LICENSE_TEST *record;
    uint32 first = 0, second = 0;
    sint32 mode;
    race_session.phase = 0;
    driver_mode_set(&race_session.cameras[0], 2);
    race_session.paused = 0;
    record = race_mode_record();
    mode = record->mode;
    race_session.license.status = 0;
    if (mode == 3)
    {
        first = ((sint16)race_session.laps);
        second = 150;
    }
    else if (mode == 4)
        first = 5;
    else if (mode == 1)
    {
        first = course_track.checkpoints[0];
        second = course_track.checkpoints[1];
    }
    return race_vehicle_mode_initialize(mode, &race_session.vehicles[0].dynamics, first, second);
}

uint32 license_second_request_draw(void)
{
    const LICENSE_TEST *record;
    uint32 request, result;
    FUNCTION_MARKER(0x8002A0D4, "GTMAIN.EXE");
    record = race_mode_record();
    request = record->second_request;
    menu_request_draw(render_layers.race_hud.current, race_messages.automatic, race_messages.manual, request);
    result = menu_scroll_limit(request);
    race_session.license.limit = (uint8)result;
    return result;
}

/* GTMAIN.EXE 8002A124 */
uint32 license_caption_upload(void)
{
    static TEXT_SURFACE license_caption;
    if ((uint32)race_session.phase == 1 || (uint32)race_session.phase == 2)
        text_surface_upload(&license_caption);
    return 0;
}

/* GTMAIN.EXE 8002A270 */
void license_hud_draw(void)
{
    uint8 *ordering = render_layers.race_hud.current;
    race_countdown_block_draw(ordering, 68, -1);
    race_current_time_draw(ordering, 16, 16);
    race_lap_times_draw(ordering, 16, 38);
    race_record_label_draw();
    race_instruments_draw(ordering, 238, 150, race_session.vehicles);
    race_status_draw(ordering, 68, race_session.vehicles);
}

/* GTMAIN.EXE 8002A300 */
void license_screen_draw(void)
{
    sint32 mode = (sint16)race_session.phase;
    if (mode == 2)
        license_second_request_draw();
    else if (mode == 4)
        license_result_draw();
    else if (mode == 1)
        license_first_request_draw();
    else
        license_hud_draw();
}

uint8 *license_medals(void)
{
    FUNCTION_MARKER(0x8002A3AC, "GTMAIN.EXE");
    uint32 group = race_status.launch.event;
    if (group >= 3)
        game_failure("license medal group", group);
    return race_status.profile.career.medals[group];
}

uint32 license_final_unlocked(void)
{
    const uint8 *table;
    uint32 count, index;
    FUNCTION_MARKER(0x8002A474, "GTMAIN.EXE");
    table = license_medals();
    count = license_test_count_get();
    if (count <= 1)
        return 1;
    for (index = 0; index < count - 1; ++index)
    {
        if (!table[index])
            return 0;
    }
    return 1;
}

uint32 license_result_draw(void)
{
    uint8 *ordering;
    uint32 label, time;
    char elapsed[16];
    FUNCTION_MARKER(0x8002A15C, "GTMAIN.EXE");
    label = (sint8)race_session.license.status == 1 ? 19 : 20;
    ordering = render_layers.race_hud.current;
    menu_heading_draw(ordering);
    menu_status_draw(ordering);
    race_label_font2_draw(ordering, 64, 0x808080, 2);
    time = race_objective.time;
    if (time <= 0x36EE7F)
    {
        sint32 centered;
        time_string_format(elapsed, time);
        centered = (sint32)(320 - (uint32)font_string_width_measure(2, elapsed)) >> 1;
        font_string_draw(ordering, centered, 144, elapsed);
    }
    race_label_font2_draw(ordering, 209, 0x808080, 3);
    race_label_font3_draw(ordering, 96, 0x808080, label);
    return menu_result_footer_draw(ordering);
}

static const LICENSE_TEST license_tests[3][8] = {
    {
     {1, 36000, "ademn", "TC_lisence", 0, 0},
     {1, 27000, "mgntn", "TC_lisence", 1, 0},
     {2, 30000, "hdeln", "DF_lisence", 2, 0},
     {2, 26000, "ns15n", "DF_lisence", 3, 0},
     {2, 25000, "mgntn", "DF_lisence", 4, 0},
     {2, 28000, "mftnn", "HSR_lisence", 5, 0},
     {2, 27000, "ns15n", "HSR_lisence", 6, 0},
     {3, 82000, "amian", "testline", 7, 0},
     },
    {
     {2, 34000, "tspnn", "DF_lisence_2", 8, 0},
     {2, 26000, "tspnn", "autumn_license", 9, 0},
     {2, 44000, "afd7n", "gv1_license", 10, 0},
     {2, 39000, "nr34n", "TMt_lisence", 11, 0},
     {2, 32000, "hpnvn", "gv2_license", 12, 0},
     {2, 27000, "tmr2n", "DF_lisence_3", 13, 0},
     {4, 33000, "sipbn", "gv4_license", 14, 0},
     {2, 68000, "tspnn", "gv3_license", 15, 0},
     },
    {
     {3, 67000, "vgrfn", "testline", 16, 0},
     {3, 90000, "dvpgn", "highway", 17, 0},
     {3, 123000, "vgrfn", "circuit", 18, 0},
     {3, 84000, "dvpgn", "test_in2", 19, 0},
     {3, 84000, "vgrfn", "autumn", 20, 0},
     {3, 93000, "dvpgn", "mountain", 21, 0},
     {3, 134000, "vgrfn", "outbahn", 22, 0},
     {3, 119000, "dvpgn", "rev_circuit", 23, 0},
     },
};

/* GTMAIN.EXE 80029A74 */
const LICENSE_TEST *race_mode_record(void)
{
    uint32 group = race_status.launch.event;
    uint32 entry = race_status.launch.race;
    if (group >= 3 || entry >= 8)
        game_failure("license test index", group * 256 + entry);
    return &license_tests[group][entry];
}

uint32 race_results_chrome_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x80029C70, "GTMAIN.EXE");
    menu_heading_draw(ordering);
    menu_status_draw(ordering);
    return menu_result_footer_draw(ordering);
}

uint32 license_first_request_draw(void)
{
    const LICENSE_TEST *record;
    uint32 request, result;
    FUNCTION_MARKER(0x8002A084, "GTMAIN.EXE");
    record = race_mode_record();
    request = record->first_request;
    menu_request_draw(render_layers.race_hud.current, race_messages.automatic, race_messages.manual, request);
    result = menu_scroll_limit(request);
    race_session.license.limit = (uint8)result;
    return result;
}

const LICENSE_LESSON *license_names(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8002A4DC, "GTMAIN.EXE");
    index = race_status.launch.event;
    if (index >= 3)
        game_failure("license event", index);
    return &license_lessons[8 * index];
}

/* TODO Complete the independent driver configuration callee 8001E988 */
/* GTMAIN.EXE 8002A570 */
uint32 race_record_selection_prepare(void)
{
    const LICENSE_TEST *record = race_mode_record();
    const char *course_name = record->course_name;
    uint32 result;
    race_session.course = (uint8)course_name_find(course_name);
    race_status.launch.choices.arcade[0] = (DRIVER_CHOICE){.car_id = (uint16)car_find(record->car_name)};
    race_roster.configured_count = 1;
    race_track_invalidate();
    race_driver_configurations(1, 4, 3);
    course_route_caption_update();
    result = record->mode == 4 ? 5 : 1;
    race_session.laps = (uint16)result;
    return result;
}

/* Original signed countdown load precedes secondary entry */
/* GTMAIN.EXE 800380AC */
uint32 license_flash_tick(void)
{
    return menu_countdown_toggle_tail(((sint16)license_panel.flash));
}
