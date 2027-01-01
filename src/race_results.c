#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "game_services.h"
#include "game_state.h"
#include "xport_trace.h"
#include "game_format.h"

/* Unverified full pseudocode draft; TODO Resolve omitted carriers and adapter ABI */
/* GTMAIN.EXE 80025C18 */
uint32 arcade_best_times_load(void)
{
    uint32 track = race_session.event_index;
    if (track >= 8)
        game_failure("arcade times", track);
    race_session.timing.best_split = race_status.profile.results.best[track][1].time;
    race_session.timing.best_lap = race_status.profile.results.best[track][0].time;
    return race_session.timing.best_lap;
}

uint32 arcade_rankings_commit(uint32 alternate)
{
    uint32 total, position = 0, flags;
    sint16 inserted, laps;
    FUNCTION_MARKER(0x80026138, "GTMAIN.EXE");
    uint32 track = race_session.event_index;
    if (track >= (alternate ? 3 : 8u))
        game_failure("arcade ranking", track);
    ARCADE_RANKING *ranking = alternate ? &race_status.profile.results.hifi[track] : &race_status.profile.results.arcade[track];
    ARCADE_TIME *base = &ranking->lap, *records = ranking->totals;
    total = race_status.records[0].times.total;
    while (position < 8)
    {
        uint32 previous = records[position].time;
        if (!previous || total < previous)
            break;
        ++position;
    }
    if (position < 8)
    {
        for (uint32 row = 7; row > position; --row)
        {
            records[row] = records[row - 1];
        }
        records[position].time = total;
        records[position].car = race_roster.cars[0].id;
        inserted = position;
    }
    else
    {
        inserted = -1;
    }
    flags = (uint32)((sint8)race_session.timing.split_improved) ? 2 : 0;
    if (race_session.timing.lap_improved)
    {
        base->time = race_session.timing.best_lap;
        flags |= 1;
        base->car = race_roster.cars[0].id;
    }
    race_record_update(total);
    laps = race_session.laps;
    if (alternate)
        menu_result_mode6_run(flags, inserted, base, records, race_session.timing.lap_times, laps, total);
    else
        menu_result_mode1_run(flags, inserted, base, records, race_session.timing.lap_times, laps, total);
    return 0;
}

uint32 race_wash_level_update(void)
{
    sint32 value;
    uint32 result;
    FUNCTION_MARKER(0x80027AE8, "GTMAIN.EXE");
    value = int64_divide((sint64)(sint32)race_session.result_snapshot * 4096, 600000, 0x80027B1C);
    result = value < 4096;
    if (!result)
        value = 4096;
    race_roster.setup[0].rpm = (uint16)value;
    return result;
}

/* GTMAIN.EXE 80025C5C */
uint32 race_results_commit(void)
{
    uint32 competitor;
    ARCADE_TIME *record, *second_record;
    uint32 before_two = 0, after_two = 0;
    uint8 changed = 0, flags = 0;
    FUNCTION_MARKER(0x80025C5C, "GTMAIN.EXE");
    competitor = race_session.event_index;
    if (competitor >= 8)
        game_failure("arcade results", competitor);
    record = race_status.profile.results.best[competitor];
    second_record = record + 1;
    if (!(sint8)race_session.players[0].finish)
    {
        uint32 before_competitor, before_four, after_competitor, after_four;
        uint32 current, column, shift;
        before_competitor = event_competitor_complete(competitor);
        before_two = event_all_medals_two();
        before_four = event_all_medals_four();
        current = race_session.event_index;
        column = race_session.result_column;
        shift = race_status.launch.race;
        if (current >= 8 || column >= 4)
            game_failure("arcade result", current);
        race_status.profile.options.medals[current][column] |= (uint8)(1u << (shift & 31));
        after_competitor = event_competitor_complete(race_session.event_index);
        after_two = event_all_medals_two();
        after_four = event_all_medals_four();
        if (before_competitor != after_competitor || before_two != after_two || before_four != after_four)
            changed = 1;
    }
    if (race_session.timing.split_improved)
    {
        second_record->time = race_session.timing.best_split;
        flags = 2;
        second_record->car = race_roster.cars[0].id;
    }
    if (race_session.timing.lap_improved)
    {
        record->time = race_session.timing.best_lap;
        flags |= 1;
        record->car = race_roster.cars[0].id;
    }
    {
        menu_result_mode0_run(flags, ((sint8)race_session.players[0].finish), record, second_record, race_session.timing.lap_times, race_session.laps, race_status.records[0].times.total, changed);
    }
    if (after_two && before_two != after_two)
    {
        race_resources.next_program = PROGRAM_ENDING;
        return 1;
    }
    return 0;
}

/* GTMAIN.EXE 80030B20 */
sint32 race_choice_input_tick(void)
{
    sint32 selected = (sint16)race_session.timing.choice;
    uint32 buttons = driver_pads[0].buttons.pressed;
    race_session.timing.choice_ticks = (uint16)(race_session.timing.choice_ticks + 1);
    if (buttons & 0x80)
    {
        race_sound_effect_default(0);
        race_session.timing.choice_ticks = 0;
        --selected;
        if (selected == -1)
            selected = 1;
    }
    if (buttons & 0x20)
    {
        race_sound_effect_default(0);
        race_session.timing.choice_ticks = 0;
        if (++selected >= 2)
            selected = 0;
    }
    race_session.timing.choice = (uint16)selected;
    if (buttons & 0x6000)
        return (sint16)selected;
    return buttons & 0x9000 ? -1 : -2;
}

/* GTMAIN.EXE 80022C4C */
uint32 event_best_times_commit(uint32 alternate)
{
    DRIVER_TIME *object;
    FUNCTION_MARKER(0x80022C4C, "GTMAIN.EXE");
    object = event_result_record();
    DRIVER_TIME *second = object + (alternate ? 2 : 1);
    uint8 flags = 0;
    if (race_session.timing.split_improved)
    {
        second->time = race_session.timing.best_split;
        flags = 2;
        second->car = race_roster.cars[0].id;
    }
    if (race_session.timing.lap_improved)
    {
        object->time = race_session.timing.best_lap;
        flags |= 1;
        object->car = race_roster.cars[0].id;
    }
    return menu_result_mode5_run(flags, ((sint8)race_session.players[0].finish), 0, alternate, object, race_session.timing.lap_times, race_session.laps, race_status.records[0].times.total, 0);
}

/* GTMAIN.EXE 80025E54 */
void race_mode0_prepare(void)
{
    uint32 mode;
    race_session.phase = (uint16)7;
    mode = race_session.replay;
    race_session.result_timer = (uint16)(race_session.tick_rate << 3);
    if (!mode)
    {
        race_rank_list_sort();
        race_player_positions();
    }
}

uint32 single_race_results_tick(void)
{
    sint32 timer, state;
    uint32 result;
    FUNCTION_MARKER(0x80025EAC, "GTMAIN.EXE");
    timer = (sint16)race_session.result_timer;
    state = (sint16)race_session.phase;
    if (state == 8)
    {
        ++timer;
        result = 9;
        if (timer >= 56)
            race_session.phase = 9;
    }
    else if (state < 9)
    {
        result = state < 6;
        if (state >= 6)
        {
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
                    race_stream_start((race_session.standings[0].place ? 16 : 18), 1);
                    race_session.phase = 8;
                    race_session.demo_overlay = 0;
                    result = race_recorders_stop();
                }
            }
        }
    }
    else
    {
        result = race_session.tick_rate << 4;
        if (state == 9)
        {
            sint32 threshold = result - race_session.tick_rate + 56;
            ++timer;
            result = 2;
            if (timer >= threshold || race_choice_input_tick() >= 0)
                race_session.action = result;
        }
    }
    race_session.result_timer = (uint16)timer;
    return result;
}

uint32 arcade_rankings_load(uint32 alternate)
{
    FUNCTION_MARKER(0x800260B8, "GTMAIN.EXE");
    uint32 track = race_session.event_index;
    if (track >= (alternate ? 3 : 8u))
        game_failure("arcade ranking", track);
    const ARCADE_RANKING *ranking = alternate ? &race_status.profile.results.hifi[track] : &race_status.profile.results.arcade[track];
    race_session.timing.best_split = ranking->totals[0].time;
    race_session.timing.best_lap = ranking->lap.time;
    return race_session.timing.best_split;
}

/* GTMAIN.EXE 8002B078 */
uint32 race_result_snapshot_store(void)
{
    uint32 result = race_session.replay;
    if (!result)
    {
        race_status.records[0].times.total = race_session.standings[0].time;
        memcpy(race_status.records[0].times.laps, race_session.timing.lap_times, sizeof(race_session.timing.lap_times));
        result = race_session.vehicles[0].dynamics.wear;
        race_session.result_snapshot = result;
    }
    return result;
}

/* GTMAIN.EXE 80033CEC */
uint32 menu_result_mode0_run(uint8 flags, sint16 index, ARCADE_TIME *first, ARCADE_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra, uint8 panel)
{
    race_effect_target(&race_pages.laps);
    return menu_result_panel_run(flags, index, ((RESULT_RECORDS){.lap = first, .totals = second}), lap_times, threshold, extra, 0, 12, panel);
}

void race_settings_triplet_set(uint32 preset)
{
    FUNCTION_MARKER(0x80051F04, "GTMAIN.EXE");
    if (preset == 1)
    {
        race_tuning.settings.pair_gain = 15;
        race_tuning.settings.pair_start = 20;
        race_tuning.settings.pair_limit = 100;
        return;
    }
    if (preset == 2)
    {
        race_tuning.settings.pair_gain = 20;
        race_tuning.settings.pair_start = 10;
        race_tuning.settings.pair_limit = 20;
    }
    else
    {
        race_tuning.settings.pair_gain = 0;
        race_tuning.settings.pair_start = 0;
        race_tuning.settings.pair_limit = 0;
    }
}

void race_controls_hud_clear(VEHICLE_DYNAMICS *car)
{
    FUNCTION_MARKER(0x800521A4, "GTMAIN.EXE");
    car->pedal_display = 0;
}

sint32 race_route_fraction(sint32 time, sint32 *mode)
{
    sint32 half, numerator;
    FUNCTION_MARKER(0x80052F60, "GTMAIN.EXE");
    half = (sint32)race_session.tick_rate / 2;
    if (time >= (sint32)(race_session.tick_rate * 5 - half))
    {
        *mode = 1;
        numerator = (race_session.tick_rate * 5 - time) * 1228;
        half = (sint32)race_session.tick_rate / 2;
        if (!half)
            arithmetic_failure(7);
        if (half == -1 && numerator == -2147483647 - 1)
            arithmetic_failure(6);
        return numerator / half;
    }
    if (time < (sint32)race_session.tick_rate / 2)
    {
        *mode = 0;
        return 0;
    }
    *mode = 2;
    return 1228;
}

sint32 race_ai_mode3(uint32 mode)
{
    FUNCTION_MARKER(0x80053C68, "GTMAIN.EXE");
    return course_track.routes[3].count && mode != 3 ? 3 : -1;
}

sint32 race_ai_mode4(uint32 mode)
{
    FUNCTION_MARKER(0x80053CA0, "GTMAIN.EXE");
    return course_track.routes[4].count && mode != 4 ? 4 : -1;
}

uint32 race_ai_alternate_position(sint32 mode, sint32 unused_segment, sint32 progress, sint32 *x, sint32 *z)
{
    uint32 count, length, first = 0, second = 0, index;
    uint32 start, end, x0, z0;
    sint32 fraction = 0;
    sint64 product_x, product_z;
    FUNCTION_MARKER(0x800546BC, "GTMAIN.EXE");
    const AI_ROUTE *route = course_route(mode);
    const ROUTE_POINT *records = route->points;
    length = course_track.length;
    count = route->count;
    if (progress < 0)
        progress += length;
    else if (progress >= (sint32)length)
        progress -= length;
    if (progress < (sint32)length / 2)
        progress += length;
    if (progress < (sint32)records[0].progress || progress >= (sint32)records[count - 1].progress)
        return 0;
    if ((sint32)(count - 1) > 0)
    {
        for (index = 0; (sint32)index < (sint32)(count - 1); ++index)
        {
            first = index;
            start = records[index].progress;
            second = index + 1;
            if (progress >= (sint32)start)
            {
                end = records[second].progress;
                if (progress < (sint32)end)
                {
                    fraction = (sint32)int64_divide((sint64)((sint32)(progress - start)) * 4096, (sint32)(end - start), 0x800547B4);
                    break;
                }
            }
        }
    }
    x0 = records[first].x;
    product_x = (sint64)fraction * (sint32)(records[second].x - x0);
    z0 = records[first].z;
    product_z = (sint64)fraction * (sint32)(records[second].z - z0);
    *x = x0 + (uint32)(product_x / 4096);
    *z = z0 + (uint32)(product_z / 4096);
    return 1;
}

sint32 race_behavior_one(VEHICLE_DYNAMICS *car)
{
    FUNCTION_MARKER(0x80054F70, "GTMAIN.EXE");
    return race_behavior_set(car, 1);
}

sint32 race_behavior_zero(VEHICLE_DYNAMICS *car)
{
    FUNCTION_MARKER(0x80054F90, "GTMAIN.EXE");
    return race_behavior_set(car, 0);
}

sint32 race_behavior_toggle(VEHICLE_DYNAMICS *car)
{
    FUNCTION_MARKER(0x80054FB0, "GTMAIN.EXE");
    return race_behavior_set(car, (uint32)car->behavior != 1);
}

uint32 race_objective_initialize(sint32 mode, VEHICLE_DYNAMICS *car, uint32 first, uint32 second)
{
    sint32 progress;
    FUNCTION_MARKER(0x80056E48, "GTMAIN.EXE");
    race_objective.state = 0;
    race_objective.mode = mode;
    race_objective.target = first;
    race_objective.limit = second;
    race_objective.time = 359999999;
    if (mode == 4)
    {
        progress = race_course_progress(car->body.position);
        car->progress = progress;
        if (progress <= 4063231)
            car->lap = 1;
    }
    return 0;
}

uint32 race_objective_mode2_time(uint32 time)
{
    FUNCTION_MARKER(0x80056EBC, "GTMAIN.EXE");
    if ((uint32)race_objective.mode != 2)
        return 2;
    if (time >= race_objective.time)
        return 0;
    race_objective.time = time;
    return 1;
}

uint32 race_objective_mode3_time(uint32 time)
{
    FUNCTION_MARKER(0x80056EF8, "GTMAIN.EXE");
    if ((uint32)race_objective.mode == 2)
        return 1;
    if ((uint32)race_objective.mode != 3)
        return 3;
    if (time >= race_objective.time)
        return 0;
    race_objective.time = time;
    return 1;
}

uint32 race_objective_mode4_time(uint32 lap, uint32 time)
{
    uint32 target;
    FUNCTION_MARKER(0x80056F44, "GTMAIN.EXE");
    if ((uint32)race_objective.mode == 2)
        return 1;
    if ((uint32)race_objective.mode < 3)
        return 3;
    if ((uint32)race_objective.mode != 4)
        return 4;
    target = race_objective.target;
    if (target == lap)
        race_objective.time = time;
    return target;
}

uint32 race_wheel_class_count_get(VEHICLE_DYNAMICS *car)
{
    uint32 index, count = 0;
    FUNCTION_MARKER(0x80056F94, "GTMAIN.EXE");
    for (index = 0; index < 4; ++index)
    {
        if ((uint32)car->wheels[index].material >= 2)
            ++count;
    }
    return count;
}

sint32 race_objective_fail(VEHICLE_DYNAMICS *car)
{
    FUNCTION_MARKER(0x80057100, "GTMAIN.EXE");
    race_objective.state = 3;
    return race_behavior_set(car, 5);
}

sint32 race_objective_complete(VEHICLE_DYNAMICS *car)
{
    uint32 mode;
    FUNCTION_MARKER(0x8005712C, "GTMAIN.EXE");
    race_objective.state = 2;
    mode = race_objective.mode;
    return race_behavior_set(car, (mode == 3 ? 1 : mode == 4 ? 6 : 5));
}

sint32 race_course_progress(const uint32 position[3])
{
    sint32 delta[3];
    uint32 index, value, origin, longitudinal = 0, lateral = 0, result;
    FUNCTION_MARKER(0x8005F2D0, "GTMAIN.EXE");
    for (index = 0; index < 3; ++index)
    {
        value = position[index];
        origin = race_objective.origin[index];
        delta[index] = value - origin;
    }
    for (index = 0; index < 3; ++index)
    {
        longitudinal += (uint32)((sint64)race_objective.longitudinal[index] * delta[index] / 4096);
        lateral += (uint32)((sint64)race_objective.lateral[index] * delta[index] / 4096);
    }
    if ((sint32)longitudinal > 40959)
    {
        result = angle_atan_wide(longitudinal - 40960, lateral);
        result = result * 84 + 40960;
    }
    else if ((sint32)longitudinal <= -40960)
    {
        result = angle_atan_wide(0 - (longitudinal + 40960), 0 - lateral);
        result = (result + 2048) * 84 + 122880;
    }
    else if ((sint32)lateral > 0)
    {
        result = longitudinal;
        if ((sint32)result < 0)
            result += 507904;
    }
    else
        result = 253952 - longitudinal;
    return result * 16;
}

uint32 race_wheel_progress_range(VEHICLE_DYNAMICS *car, sint32 *minimum, sint32 *maximum)
{
    uint32 vector[3];
    uint32 index, variant;
    sint32 length, half, progress, low = 0x7FFFFFFF, high = 0x80000001;
    FUNCTION_MARKER(0x80056FDC, "GTMAIN.EXE");
    length = course_track.length;
    half = length / 2;
    for (index = 0; index < 4; ++index)
    {
        variant = car->bounds_index;
        const VEHICLE_CORNER *point = &car->bounds[variant][index];
        vector[0] = point->x * 16;
        vector[1] = car->body.position[2] * 16;
        vector[2] = point->z * 16;
        progress = course_progress(car->segment, vector);
        if (progress > half)
            progress -= (uint32)length;
        if (progress < low)
            low = progress;
        if (progress > high)
            high = progress;
    }
    *minimum = low;
    *maximum = high;
    return 0;
}

uint32 race_objective_update(VEHICLE_DYNAMICS *car)
{
    uint32 wheels, first, second, third, swap, speed, score;
    sint32 low, high;
    FUNCTION_MARKER(0x80057180, "GTMAIN.EXE");
    if ((uint32)race_objective.state == 3 || (uint32)race_objective.state == 2)
        return 0;
    wheels = race_wheel_class_count_get(car);
    if (wheels == 4)
    {
        race_objective_fail(car);
        return 4;
    }
    if ((sint16)car->impact >= 1025)
    {
        race_objective_fail(car);
        return 5;
    }
    if ((uint32)race_objective.mode == 2)
    {
        if ((uint32)race_objective.state != 1)
            race_objective.state = 1;
        if (car->sector != 1)
            return 0;
        race_objective_complete(car);
        return 1;
    }
    if ((uint32)race_objective.mode >= 3)
    {
        if ((uint32)race_objective.mode >= 5)
            return 0;
        if ((uint32)race_objective.state != 1)
            race_objective.state = 1;
        if (((sint32)race_objective.target) >= ((sint16)car->lap))
            return 0;
        race_objective_complete(car);
        return 1;
    }
    if ((uint32)race_objective.mode != 1)
        return 0;
    race_wheel_progress_range(car, &low, &high);
    if ((sint32)race_objective.limit < high)
    {
        race_objective_fail(car);
        return 3;
    }
    if ((uint32)race_objective.state != 1)
        race_objective.state = 1;
    if (low < (sint32)race_objective.target)
        return 0;
    first = car->velocity[0];
    second = car->velocity[1];
    third = car->velocity[2];
    first = (sint32)first < 0 ? 0 - first : first;
    second = (sint32)second < 0 ? 0 - second : second;
    third = (sint32)third < 0 ? 0 - third : third;
    if ((sint32)first < (sint32)second)
    {
        swap = first;
        first = second;
        second = swap;
    }
    if ((sint32)first < (sint32)third)
    {
        swap = first;
        first = third;
        third = swap;
    }
    speed = first + ((sint32)(second + third) >> 2);
    if ((sint32)speed >= 1138)
        return 0;
    if (wheels)
    {
        race_objective_fail(car);
        return 4;
    }
    score = (sint32)(speed * (race_session.frame_interval == 1 ? 50 : 100)) / 1138;
    race_objective_complete(car);
    race_objective.time = (score + race_session.elapsed_ticks) / 3 - car->lap_start;
    return 1;
}
