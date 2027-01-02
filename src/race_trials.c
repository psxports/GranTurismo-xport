#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "ending.h"
#include "game_runtime.h"
#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 trial_record_values_load(uint32 alternate)
{
    uint32 result;
    FUNCTION_MARKER(0x80023870, "GTMAIN.EXE");
    uint32 track = race_session.event_index;
    if (track >= (alternate ? 6 : 21u))
        game_failure("trial record", track);
    DRIVER_TIME *pair = alternate ? race_status.profile.results.alternate[track] : race_status.profile.results.trials[track];
    result = pair[0].time;
    race_session.timing.best_split = pair[1].time;
    race_session.timing.best_lap = result;
    return result;
}

uint32 trial_records_commit(uint32 alternate)
{
    DRIVER_TIME *first, *second;
    uint32 flags = 0, total;
    sint16 laps;
    FUNCTION_MARKER(0x800238C0, "GTMAIN.EXE");
    uint32 track = race_session.event_index;
    if (track >= (alternate ? 6 : 21u))
        game_failure("trial record", track);
    DRIVER_TIME *pair = alternate ? race_status.profile.results.alternate[track] : race_status.profile.results.trials[track];
    first = pair;
    second = pair + 1;
    if (race_session.timing.split_improved)
    {
        second->time = race_session.timing.best_split;
        second->car = race_roster.cars[0].id;
        flags = 2;
    }
    if (race_session.timing.lap_improved)
    {
        first->time = race_session.timing.best_lap;
        first->car = race_roster.cars[0].id;
        flags |= 1;
    }
    total = race_status.records[0].times.total;
    race_record_update(total);
    laps = race_session.laps;
    if (alternate)
        return menu_result_mode8_run(flags, first, second, race_session.timing.lap_times, laps, total);
    return menu_result_mode7_run(flags, first, second, race_session.timing.lap_times, laps, total);
}

uint32 trial_caption_select(sint32 mode)
{
    FUNCTION_MARKER(0x800239E0, "GTMAIN.EXE");
    if (mode >= 3)
        return 0;
    if (mode < 0)
        return (uint32)mode << 2;
    return course_caption_copy(!mode ? race_messages.short_quarter : mode == 1 ? race_messages.short_km : race_messages.max_speed);
}

DRIVER_TIME *trial_ranking_table(sint32 mode)
{
    FUNCTION_MARKER(0x80023A1C, "GTMAIN.EXE");
    return race_status.profile.results.rankings[mode == 0 ? 0 : mode == 1 ? 1 : 2];
}

uint32 trial_best_value_load(sint32 mode)
{
    uint32 result;
    FUNCTION_MARKER(0x80023A64, "GTMAIN.EXE");
    if (mode == 2)
        return 2;
    result = trial_ranking_table(mode)->time;
    if (!result)
        result = 0xFFFFFFFF;
    race_session.timing.best_split = result;
    return result;
}

uint32 menu_result_speed_run(uint32 extra, sint16 index, DRIVER_TIME *first)
{
    FUNCTION_MARKER(0x800341CC, "GTMAIN.EXE");
    race_effect_target(&race_pages.results);
    return menu_result_panel_run(0, index, ((RESULT_RECORDS){.first = first}), NULL, 1, extra, 3, 22, 0);
}

uint32 trial_ranking_commit(sint32 mode)
{
    DRIVER_TIME *table;
    uint32 value, position = 0;
    sint16 inserted = -1;
    FUNCTION_MARKER(0x80023AA8, "GTMAIN.EXE");
    if (mode == 2)
        value = (sint16)race_session.timing.peak_speed;
    else
        value = race_session.standings[0].time;
    table = trial_ranking_table(mode);
    while (position < 20)
    {
        uint32 previous = table[position].time;
        if (mode == 2)
        {
            if (previous < value)
                break;
        }
        else if (!previous || value < previous)
        {
            break;
        }
        ++position;
    }
    if (position < 20)
    {
        DRIVER_TIME *entry = table + position;
        inserted = position;
        if (position != 19)
            memmove(entry + 1, entry, (19 - position) * sizeof(*entry));
        *entry = (DRIVER_TIME){.time = value, .car = race_roster.cars[0].id};
    }
    if (mode == 2)
        return menu_result_speed_run(value, inserted, table);
    if (!mode)
        return menu_result_mode4_run(value, inserted, table);
    return menu_result_mode4_alternate_run(value, inserted, table);
}

uint32 menu_result_mode6_run(uint8 flags, sint16 index, ARCADE_TIME *first, ARCADE_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra)
{
    FUNCTION_MARKER(0x80033C44, "GTMAIN.EXE");
    race_effect_target(&race_pages.laps);
    return menu_result_panel_run(flags, index, ((RESULT_RECORDS){.lap = first, .totals = second}), lap_times, threshold, extra, 6, 24, 0);
}

uint32 menu_result_mode1_run(uint8 flags, sint16 index, ARCADE_TIME *first, ARCADE_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra)
{
    FUNCTION_MARKER(0x80033D9C, "GTMAIN.EXE");
    race_effect_target(&race_pages.laps);
    return menu_result_panel_run(flags, index, ((RESULT_RECORDS){.lap = first, .totals = second}), lap_times, threshold, extra, 1, 13, 0);
}

/* GTMAIN.EXE 8002633C */
/* GTMAIN.EXE 800264D0 */
uint32 race_summary_delay_begin(void)
{
    uint32 timer = race_session.tick_rate;
    race_session.phase = 6;
    timer <<= 3;
    race_session.result_timer = (uint16)timer;
    return timer;
}

/* GTMAIN.EXE 80026364 */
/* GTMAIN.EXE 800264F8 */
uint32 race_summary_delay_tick(void)
{
    sint32 timer = (sint16)race_session.result_timer;
    uint32 result = 6;
    if (((sint16)race_session.phase) == 6)
    {
        --timer;
        result = 2;
        if (!timer)
            race_session.action = result;
    }
    race_session.result_timer = (uint16)timer;
    return result;
}

uint32 race_signed_text_if_enabled(void)
{
    sint32 enabled;
    FUNCTION_MARKER(0x8002E368, "GTMAIN.EXE");
    enabled = (sint16)race_session.timing.difference_ticks;
    if (enabled)
        return race_signed_text_draw(race_captions.difference);
    return enabled;
}

uint32 arcade_summary_draw(void)
{
    uint8 *ordering;
    FUNCTION_MARKER(0x800263A4, "GTMAIN.EXE");
    ordering = render_layers.race_hud.current;
    if (race_session.phase)
        race_label_font3_draw(ordering, 68, 0x808080, 1);
    race_countdown_block_draw(ordering, 68, race_status.launch.exec_mode == 1 ? 8 : 9);
    race_times_draw(ordering);
    race_record_label_draw();
    race_signed_text_if_enabled();
    return race_driver_hud_draw(ordering);
}

void two_player_times_reset(void)
{
    FUNCTION_MARKER(0x80026430, "GTMAIN.EXE");
    race_session.timing.finish_times[0] = 0;
    race_session.timing.finish_times[1] = 0;
}

uint32 menu_result_mode2_run(uint8 player, ARCADE_TIME *record, uint32 time)
{
    FUNCTION_MARKER(0x80033F7C, "GTMAIN.EXE");
    race_effect_target(&race_pages.duel);
    return menu_result_panel_run(player, 0, ((RESULT_RECORDS){.lap = record, .totals = record}), &time, 1, time, 2, 14, 0);
}

uint32 two_player_result_show(void)
{
    uint32 player = 0, time;
    FUNCTION_MARKER(0x80026448, "GTMAIN.EXE");
    if (race_session.timing.finish_times[1] && (!race_session.timing.finish_times[0] || race_session.timing.finish_times[1] < race_session.timing.finish_times[0]))
        player = 1;
    time = player ? race_session.timing.finish_times[1] : race_session.timing.finish_times[0];
    ARCADE_TIME record = {.time = time, .car = race_roster.cars[player].id};
    menu_result_mode2_run(player, &record, time);
    return 0;
}

sint32 arcade_car_count_setting(void)
{
    FUNCTION_MARKER(0x80026538, "GTMAIN.EXE");
    const char *text = environment_value_get("arcade.car");
    return text ? string_decimal_parse(text) : 0;
}

const char *arcade_car_name_setting(sint32 index)
{
    FUNCTION_MARKER(0x80026564, "GTMAIN.EXE");
    static char name[32];
    return environment_field_get("arcade.car.list", index, name, sizeof(name));
}

void course_segment_radial_draw(const COURSE_SEGMENT *segment)
{
    FUNCTION_MARKER(0x8002723C, "GTMAIN.EXE");
    course_segment_transform(segment);
    model_radial_draw(segment->meshes[0].primitives[9], segment->meshes[0].counts[9]);
}

void scene_resources_invalidate(void)
{
    FUNCTION_MARKER(0x80027400, "GTMAIN.EXE");
    camera_resource_reset();
    race_track_invalidate();
    race_cars_invalidate();
}

sint32 two_player_course_select(void)
{
    FUNCTION_MARKER(0x8002748C, "GTMAIN.EXE");
    char name[32] = "2p_";
    strcat(name, race_course_name_get(race_session.course));
    sint32 result = course_name_find(name);
    if (result >= 0)
        race_session.course = result;
    return result;
}

sint32 arcade_course_index(uint32 course)
{
    FUNCTION_MARKER(0x800275C0, "GTMAIN.EXE");
    return race_track_find(hifi_courses, race_course_name_get(course));
}

sint32 race_is_hifi(void)
{
    return race_status.launch.run_mode == 1 && arcade_course_index(race_session.course) >= 0;
}

sint32 championship_continue(uint8 disabled, uint8 has_next)
{
    FUNCTION_MARKER(0x80037F80, "GTMAIN.EXE");
    race_menu.has_next = has_next;
    return menu_quick_end_run(&race_pages.championship, disabled, &race_selectors.championship, 0, 6);
}

uint32 championship_run(void)
{
    uint32 race = 0, result;
    sint32 status;
    FUNCTION_MARKER(0x80027B48, "GTMAIN.EXE");
    race_status.launch.race = 0;
    race_session.results_panel = 0;
    event_opponents_generate();
    race_driver_configurations(2, 3, event_result_category());
    race_ranks_reset();
next_race:
{
    uint32 sessions = race_status.profile.career.sessions;
    race_status.launch.race = (uint8)race;
    race_session.players[0].grid_pos = 0;
    race_status.profile.career.sessions = sessions + 1;
}
    static const uint8 pause_actions_pit_qualify_skip[] = {1, 2, 4, 6, 3, 0};
    race_text_bind(pause_actions_pit_qualify_skip);
    race_session.results_panel = 0;
    if (course_selection_apply(2))
        return event_championship_award();
    race_header_update(0);
    event_best_times_load(0);
    race_session.record_enabled = 0;
    race_session.replay = 0;
    status = race_session_loop();
    result = race_wash_level_update();
    if (status == 4)
        return result;
    if (status == 7)
        goto last_start_position;
    static const uint8 pause_actions_skip[] = {1, 6, 3, 0};
    race_text_bind(pause_actions_skip);
    course_selection_apply(0);
    status = race_session_prepare();
    result = race_wash_level_update();
    if (status == 4)
        return result;
    if (status == 7)
    {
    last_start_position:
        race_session.players[0].grid_pos = 5;
    }
    else
    {
        event_best_times_commit(0);
        event_prize_award(0);
        race_session.players[0].grid_pos = race_session.players[0].finish;
    }
    race_cars_invalidate();
    race_rank_reorder();
    {
        sint32 position = (sint8)race_session.players[0].grid_pos;
        sint32 rank = (sint8)race_session.players[0].finish;
        sint32 previous = (sint8)race_session.players[0].position;
        printf("Start Position = %d, %d, %d\n", position, rank, previous);
    }
    static const uint8 pause_actions_pit_finals[] = {1, 2, 5, 3, 0};
    race_text_bind(pause_actions_pit_finals);
    race_session.results_panel = 1;
    course_selection_apply(2);
    race_header_update(1);
    event_best_times_load(1);
    race_session.record_enabled = 0;
    race_session.replay = 0;
    status = race_session_loop();
    result = race_wash_level_update();
    if (status == 4 || status == 7)
        return result;
    race_text_bind(NULL);
    course_selection_apply(1);
    race_header_update(1);
    status = race_session_prepare();
    if (status == 4 || status == 7)
        return race_wash_level_update();
    event_best_times_commit(1);
    event_prize_award(1);
    for (;;)
    {
        uint32 has_next = event_race_has_next();
        sint32 selection = championship_continue(1, has_next);
        if (selection == -1)
            return race_wash_level_update();
        if (selection)
        {
            ++race;
            race_wash_level_update();
            race_session.players[0].grid_pos = 0;
            roster_initialize();
            goto next_race;
        }
        race_session.replay = 1;
        race_session_loop();
    }
}

sint32 trial_course_options(void)
{
    FUNCTION_MARKER(0x80037F00, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.practice_license, 0, &race_selectors.practice, &practice_actions, 7);
}

sint32 trial_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80037EC0, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.trial_license, disabled, &race_selectors.trial, &time_trial_actions, 7);
}

sint32 two_player_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80037F40, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.battle, disabled, &race_selectors.battle, &duel_actions, 5);
}

sint32 trial_record_continue(uint8 disabled, uint8 style, const char *first, const char *second)
{
    FUNCTION_MARKER(0x80037FC8, "GTMAIN.EXE");
    race_pages.challenge.title = first;
    race_pages.challenge_records.title = second;
    return menu_quick_end_run(&race_pages.challenge, disabled, &race_selectors.challenge, &event_actions, style);
}

sint32 trial_mode0_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80038018, "GTMAIN.EXE");
    return trial_record_continue(disabled, 0, race_strings.challenge_quarter, race_strings.records_quarter);
}

sint32 trial_mode1_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80038044, "GTMAIN.EXE");
    return trial_record_continue(disabled, 1, race_strings.challenge_km, race_strings.records_km);
}

sint32 trial_mode2_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80038070, "GTMAIN.EXE");
    return trial_record_continue(disabled, 2, race_strings.challenge_speed, race_strings.records_speed);
}

sint32 alternate_trial_continue(uint8 disabled)
{
    FUNCTION_MARKER(0x80037D80, "GTMAIN.EXE");
    return menu_quick_end_run(&race_pages.hi_res_gt, disabled, &race_selectors.hires, &alternate_actions, 9);
}

uint32 game_mode_run(void)
{
    uint32 mode, subtype, selection_index;
    const char *name;
    sint32 status, selection;
    FUNCTION_MARKER(0x80027E18, "GTMAIN.EXE");
    mode = race_status.launch.run_mode;
    race_session.results_panel = 2;
    if (mode != 4)
        race_effects_load(0);
    switch (mode)
    {
        case 1:
            race_session.event_index = race_status.launch.variant;
            selection_index = race_session.event_index;
            if (selection_index >= 21)
                game_failure("course selection", selection_index);
            name = trial_courses[selection_index];
            race_session.course = course_name_find(name);
            race_session.laps = 2;
            race_roster.configured_count = 1;
            race_record_context_check();
            roster_reset();
            race_driver_configurations(2, 1, 3);
            race_track_invalidate();
            race_header_update(0);
            race_track_load(race_session.course);
            race_cars_load();
            race_car_palettes(race_session.course);
            selection = trial_course_options();
            if (selection == -1)
                return selection;
            race_driver_setup_if_needed(2);
            static const uint8 pause_actions_ghost_pit[] = {1, 7, 2, 3, 0};
            race_text_bind(pause_actions_ghost_pit);
        trial_race:
            race_session.players[0].grid_pos = 0;
            trial_record_values_load(0);
            if (race_session_prepare() != 4)
                trial_records_commit(0);
            for (;;)
            {
                selection = trial_continue(1);
                if (selection == -1)
                    return 0xFFFFFFFF;
                if (selection)
                {
                    race_driver_setup_if_needed(2);
                    goto trial_race;
                }
                race_session.replay = 1;
                race_session_loop();
            }
        case 2:
            race_session.event_index = race_status.launch.event;
            selection_index = race_session.event_index;
            race_session.players[0].grid_pos = 0;
            race_session.players[1].grid_pos = 1;
            if (selection_index >= 10)
                game_failure("course selection", selection_index);
            name = trial_courses[selection_index];
            {
                sint32 course = course_name_find(name);
                uint8 printed = race_session.event_index;
                race_session.course = course;
                printf("Battle course = %d\n", printed);
            }
            two_player_course_select();
            selection_index = race_status.profile.options.versus_laps;
            race_roster.configured_count = 2;
            race_session.laps = battle_laps(selection_index);
            roster_reset();
            race_driver_configurations(2, 2, 3);
            race_track_invalidate();
            race_header_update(0);
        two_player_race:
            two_player_times_reset();
            if (race_session_prepare() != 4)
                two_player_result_show();
            for (;;)
            {
                selection = two_player_continue(1);
                if (selection == -1)
                    return 0xFFFFFFFF;
                if (selection)
                    goto two_player_race;
                race_session.replay = 1;
                race_session_loop();
            }
        case 3:
            return championship_run();
        case 4:
            race_effects_load(1);
            event_preview_models_load();
            roster_reset();
            goto license_prepare;
        case 5:
            subtype = race_status.launch.variant;
            if (subtype >= 11)
                return subtype << 2;
            if (subtype == 10)
                return 0x80028580;
            if (subtype >= 3)
            {
                race_status.launch.run_mode = 3;
                race_status.launch.event = (uint8)(subtype + 12);
                return championship_run();
            }
            race_roster.configured_count = 1;
            race_session.laps = 1;
            name = subtype == 2 ? "maxspeed" : "TC_lisence";
            race_session.course = course_name_find(name);
            roster_reset();
            race_driver_configurations(2, 5, 3);
            if (subtype == 2)
            {
                race_status.launch.choices.arcade[0].car_id = race_session.players[0].car_id;
                trial_caption_select(2);
            }
            else
            {
                uint32 saved = race_session.players[0].car_id;
                uint32 current = race_status.launch.variant;
                race_status.launch.choices.arcade[0].car_id = (uint16)saved;
                trial_caption_select(current);
            }
            static const uint8 pause_actions_pit[] = {1, 2, 3, 0};
            race_text_bind(pause_actions_pit);
        record_attempt:
            race_session.players[0].grid_pos = 0;
            trial_best_value_load(subtype);
            race_session.record_enabled = 0;
            race_session.replay = 0;
            status = race_session_loop();
            race_wash_level_update();
            if (status != 4)
                trial_ranking_commit(subtype);
            for (;;)
            {
                if (subtype == 2)
                    selection = trial_mode2_continue(1);
                else if (subtype)
                    selection = trial_mode1_continue(1);
                else
                    selection = trial_mode0_continue(1);
                if (selection == -1)
                    return 0xFFFFFFFF;
                if (selection)
                    goto record_attempt;
                race_session.replay = 1;
                race_session_loop();
            }
        case 6:
            race_session.event_index = race_status.launch.variant;
            selection_index = race_session.event_index;
            race_status.launch.run_mode = 1;
            if (selection_index >= 6)
                game_failure("course selection", selection_index);
            name = hifi_courses[selection_index % 3];
            race_session.frame_interval = 1;
            race_session.course = course_name_find(name);
            race_session.laps = 2;
            race_record_context_check();
            race_roster.configured_count = 1;
            roster_reset();
            race_track_invalidate();
            race_driver_configurations(2, 1, 3);
            race_header_update(0);
        alternate_trial:
            race_session.players[0].grid_pos = 0;
            trial_record_values_load(1);
            if (race_session_prepare() != 4)
                trial_records_commit(1);
            for (;;)
            {
                selection = alternate_trial_continue(1);
                if (selection == -1)
                    return 0xFFFFFFFF;
                if (selection)
                    goto alternate_trial;
                race_session.replay = 1;
                race_session_loop();
            }
        default:
            return (mode - 1) << 2;
    }
license_prepare:
    race_record_selection_prepare();
license_attempt:
{
    sint32 index = -1, position = -1;
    uint32 flags = 0, sessions = race_status.profile.career.sessions;
    race_session.record_enabled = 0;
    race_session.replay = 0;
    race_status.profile.career.sessions = sessions + 1;
    status = race_session_loop();
    if (status != 4 && status != 6)
    {
        uint32 packed = license_results_commit();
        index = packed & 0xFFFF;
        position = (sint32)packed >> 24;
        flags = packed >> 16 & 255;
    }
    if (flags & 2)
    {
        uint32 event = race_status.launch.event;
        static const char *const awards[] = {"dcphn", "t-rdn", "n-00n"};
        if (event >= 3)
            game_failure("license award", event);
        if (garage_award_car(awards[event]))
            flags |= 4;
    }
    for (;;)
    {
        selection = license_result_menu(index, position, flags);
        if (selection == 1)
            goto license_attempt;
        if (selection >= 2)
        {
            if (selection == 2)
                goto license_prepare;
            return 2;
        }
        if (selection)
            return 1;
        race_session.replay = 1;
        index = -1;
        race_session_loop();
        flags = 0;
        position = -1;
    }
}
}

uint32 license_completion_masks(void)
{
    const uint8 *table;
    uint32 completed = 0, gold = 0, index;
    FUNCTION_MARKER(0x8002A408, "GTMAIN.EXE");
    table = license_medals();
    for (index = 0; index < 8; ++index)
    {
        uint32 value = table[index];
        uint32 bit = 1 << index;
        if (value)
        {
            if (value == 3)
                gold |= bit;
            completed |= bit;
        }
    }
    return completed | gold << 16;
}

uint32 license_results_commit(void)
{
    sint32 medal;
    uint32 rank = -1;
    uint8 *address;
    DRIVER_TIME *table;
    uint32 before, after, previous, time, position, flags = 0;
    FUNCTION_MARKER(0x8002A634, "GTMAIN.EXE");
    medal = (sint8)race_session.license.medal;
    if (((sint8)race_session.license.status) != 1)
        return 0xFF000000;
    before = license_completion_masks();
    if (race_status.launch.race >= 8)
        game_failure("license test", race_status.launch.race);
    address = &license_medals()[race_status.launch.race];
    previous = *address;
    if ((sint32)previous < medal)
        *address = (uint8)medal;
    after = license_completion_masks();
    if ((before & 0xFFFF) != (after & 0xFFFF) && (after & 0xFFFF) == 255)
        flags |= 1;
    if (before >> 16 != after >> 16 && after >> 16 == 255)
        flags |= 2;
    table = license_time_records();
    time = race_objective.time;
    for (position = 0; position < 8; ++position)
    {
        previous = table[position].time;
        if (!previous || time < previous)
            break;
    }
    if (position < 8)
    {
        uint32 row;
        for (row = 7; row > position; --row)
        {
            table[row] = table[row - 1];
        }
        table[position].time = time;
        rank = position;
    }
    return medal | flags << 16 | rank << 24;
}

sint32 license_result_menu(sint32 index, sint32 position, uint32 flags)
{
    uint32 event, race;
    FUNCTION_MARKER(0x80039ADC, "GTMAIN.EXE");
    if (!license_panel.texture_loaded)
    {
        const char *path;
        uint32 size;
        license_panel.texture_loaded = 1;
        path = environment_value_get("arcade2.file");
        uint8 directory[4096];
        ARCHIVE_TABLE table = panel_archive_open(path, directory, sizeof(directory));
        size = archive_section(&table, 5).size;
        path = environment_value_get("arcade2.file");
        uint8 *image = archive_read_section(path, &table, 5);
        tim_upload(image, size, 0x01FF0180, -1, 0x010001C0, -1, 1);
        free(image);
    }
    puts("license result menu");
    event = race_status.launch.event;
    race = race_status.launch.race;
    license_panel.medal = (uint8)index;
    license_panel.rank = (uint8)position;
    license_panel.flags = (uint8)flags;
    license_panel.group = (uint8)event;
    license_panel.test = (uint8)race;
    machine_request_bind(&menu_effects.license_request, 1, &race_pages.event, 18, 0);
    license_panel.selected = (uint8)0;
    race_effect_target(index > 0 ? &race_pages.license_result : &race_pages.event);
    menu_panel_special_bind(&race_pages.begin);
    race_music_init();
    gt_xa_stop(&race_stream);
    menu_frame_run();
    gt_xa_stop(&race_stream);
    return (sint8)license_panel.result;
}
