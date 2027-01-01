#include <string.h>

#include "game_state.h"
#include "game_services.h"

static sint32 direction_behavior_mode3(uint32 mode)
{
    return race_ai_mode3(mode);
}

static sint32 direction_behavior_mode4(uint32 mode)
{
    return race_ai_mode4(mode);
}

static uint32 direction_pair_cache_clear(sint32 car_index, sint32 count)
{
    return race_pair_cache_clear(car_index, count);
}

static uint32 direction_fp(uint32 a, uint32 b)
{
    return (sint32)(a * b) / 4096;
}

static sint32 direction_div(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        arithmetic_failure(7);
    if (denominator == -1 && numerator == 0x80000000)
        arithmetic_failure(6);
    return (sint32)numerator / denominator;
}

/* GTMAIN.EXE 80055C0C */
sint32 race_ai_direction(VEHICLE_DYNAMICS *car, sint32 distance, sint32 *first, sint32 *second)
{
    uint32 mode = car->route;
    sint32 segment = car->route_segment;
    uint32 attempt = 0;
    sint32 x, z, dx, dz, absolute_x, absolute_z;
    do
    {
        sint32 progress = distance + car->progress;
        if (mode == 4)
            race_ai_alternate_position(mode, segment, progress, &x, &z);
        else
            race_ai_spline_position(mode, segment, progress, &x, &z);
        x -= car->body.position[0];
        z -= car->body.position[1];
        dx = 0u - x;
        dz = 0u - z;
        absolute_x = dx < 0 ? x : dx;
        absolute_z = dz < 0 ? (sint32)(0u - dz) : dz;
        if ((sint32)(absolute_x + (uint32)absolute_z - ((absolute_x < absolute_z ? absolute_x : absolute_z) >> 1)) >= 20480)
            break;
        if (attempt < 9)
            distance += 65536u;
        ++attempt;
    } while (attempt < 10);
    *first = x;
    *second = z;
    return distance;
}

/* GTMAIN.EXE 80053050 */
sint32 race_ai_distance(const DRIVING_PROFILE *profile, sint32 speed)
{
    sint32 weight;
    if (speed <= 0)
        return profile->near_distance;
    weight = (sint32)((sint64)profile->speed_scale * speed / 4096);
    if (weight >= 4096)
        return profile->far_distance;
    return profile->near_distance + (uint32)((sint64)weight * ((sint32)(profile->far_distance - profile->near_distance)) / 4096);
}

/* GTMAIN.EXE 80055BA4 */
sint32 race_speed_control(sint32 speed, sint32 target, sint32 base, sint32 slope)
{
    sint32 difference = speed - (uint32)target, value;
    if (difference < -11380)
        difference = -11380;
    else if (difference > 11380)
        difference = 11380;
    value = base + direction_fp(slope, difference);
    if (value > 4096)
        return 4096;
    return value < 0 ? 0 : value;
}

/* GTMAIN.EXE 80053BCC */
sint32 race_ai_mode_right(sint32 mode)
{
    if (mode == 1)
    {
        if (course_track.routes[0].count)
            return 0;
    }
    else if (mode != 0 && mode != 6)
        return -1;
    return course_track.routes[2].count ? 2 : -1;
}

/* GTMAIN.EXE 80053B64 */
sint32 race_ai_mode_left(sint32 mode)
{
    if (mode == 2)
    {
        if (course_track.routes[0].count)
            return 0;
    }
    else if (mode != 0 && mode != 6)
        return -1;
    return course_track.routes[1].count ? 1 : -1;
}

/* GTMAIN.EXE 80053C34 */
sint32 race_ai_mode_neutral(sint32 mode)
{
    return mode == 6 ? -1 : race_ai_mode_select(6);
}

/* GTMAIN.EXE 80054E00 */
void race_ai_mode_set(VEHICLE_DYNAMICS *car, uint8 mode)
{
    car->route = mode;
    race_ai_segment_bind(car);
}

/* GTMAIN.EXE 80054E20 */
sint32 race_behavior_set(VEHICLE_DYNAMICS *car, sint32 behavior)
{
    sint32 mode;
    switch (behavior)
    {
        case 0:
            car->recovery = 0;
            break;
        case 2:
            car->lap_flags = (uint8)(car->lap_flags | 8);
            /* Fall through */
        case 4:
            mode = car->route;
            if (mode == 3)
                goto publish;
            mode = direction_behavior_mode3(mode);
            if (mode == -1)
                return 0;
            race_ai_mode_set(car, (uint8)mode);
            goto publish;
        case 3:
            mode = direction_behavior_mode4(car->route);
            if (mode == -1)
                return 0;
            race_ai_mode_set(car, (uint8)mode);
            direction_pair_cache_clear(car->slot, race_roster.active_count);
            goto publish;
        case 5:
            goto neutral;
        case 6:
        case 7:
            goto publish;
        default:
            break;
    }
    if (car->behavior == 2)
        goto neutral;
    if (car->behavior - 3u < 2)
    {
    neutral:;
        race_ai_mode_set(car, (uint8)race_ai_mode_select(6));
    }
    else if (!(sint8)car->mode && !car->behavior)
        race_ai_segment_bind(car);
publish:
    car->behavior = (uint8)behavior;
    return 1;
}

/* GTMAIN.EXE 80054FE4 */
uint32 race_finish_mark(VEHICLE_DYNAMICS *car)
{
    if (!car->finished)
    {
        uint32 result = car->behavior - 2u < 2;
        car->finished = 1;
        if (result)
            return result;
        if (car->behavior == 4)
            return 4;
    }
    race_behavior_set(car, 1);
    uint32 value = car->throttle_limit;
    car->throttle_limit = (uint16)((sint16)value / 2);
    return value >> 15;
}

/* GTMAIN.EXE 80054A98 */
uint32 race_ai_segment_update(VEHICLE_DYNAMICS *car)
{
    uint32 mode = car->route;
    uint32 count;
    uint32 segment;
    uint32 wheel;
    sint32 sum;
    sint32 denominator;
    uint32 factor;
    sint32 speed, target, measure, divisor, bound, result, parameter;
    if (mode == 4)
        return 4 * mode;
    const AI_ROUTE *route = course_route(mode);
    const ROUTE_POINT *rows = route->points;
    count = route->count;
    segment = car->route_segment;
    if (segment == count)
    {
        if ((sint32)car->progress < (sint32)course_track.length / 2)
        {
            car->route_segment = 0;
            race_ai_segment_speed(car);
            goto braking;
        }
        segment = car->route_segment;
    }
    if ((sint32)segment < (sint32)count && (sint32)car->progress >= (sint32)rows[segment].progress)
    {
        car->route_segment = (uint8)(car->route_segment + 1);
        race_ai_segment_speed(car);
    }
braking:
    if (car->current_speed_mode - 3u < 2)
        return 1;
    if (!car->next_speed_mode)
        return 0;
    speed = car->forward_speed;
    target = car->next_speed;
    if (target >= speed)
        return speed + (uint32)target;
    measure = (sint32)((sint64)(sint32)(speed + (uint32)target) * (sint32)(speed - (uint32)target) / 4096);
    if (tire_wear.maximum && !(car->lap_flags & 16))
    {
        sum = 0;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            sum = (uint32)sum + car->wheels[wheel].grip_scale;
        }
        denominator = direction_fp((sint32)((uint32)sum << 16) >> 18, car->parameters.grip_acceleration) << 1;
    }
    else
        denominator = car->parameters.grip_acceleration << 1;
    divisor = direction_div(0x1000000, denominator);
    bound = car->parameters.stopping_scale;
    if (bound < divisor)
        factor = direction_div((uint32)bound << 12, divisor);
    else
    {
        bound = divisor;
        factor = 4096;
    }
    car->brake_scale = (uint16)factor;
    measure = (sint32)((sint64)measure * bound / 4096);
    parameter = race_driving_profile(car->parameters.gearbox.drive)->braking;
    result = (sint32)int64_divide((sint64)measure * 4096, parameter, 0x80054D5C);
    car->brake_scale = (uint16)direction_fp(car->brake_scale, parameter);
    if (car->brake_scale >= 4097)
        car->brake_scale = 4096;
    segment = car->route_segment;
    if (segment >= count)
        game_failure("braking segment", segment);
    if (result < ((sint32)(rows[segment].progress - car->progress)) >> 4)
        return 1;
    factor = car->current_speed_mode ? 4 : 3;
    car->current_speed_mode = (uint8)factor;
    return factor;
}

/* GTMAIN.EXE 80051398 */
uint32 race_wheel_surface_reset(VEHICLE_DYNAMICS *car)
{
    uint32 wheel, enabled;
    for (wheel = 0; wheel < 4; ++wheel)
    {
        enabled = tire_wear.maximum;
        WHEEL_STATE *base = &car->wheels[wheel];
        base->slip_magnitude = 0;
        base->lateral_slip = 0;
        if (enabled)
        {
            base->wear = tire_wear.minimum;
            base->wear_meter = (uint8)((sint32)base->wear < 0 ? 193 : 0);
            base->grip_scale = (uint16)(4096 - (uint16)tire_wear.loss);
        }
        else
        {
            base->wear = 0;
            base->wear_meter = 0;
            base->grip_scale = 4096;
        }
        base->wear_delta = 0;
    }
    return 0;
}

/* GTMAIN.EXE 80051800 */
uint32 race_vehicle_reset(VEHICLE_DYNAMICS *car)
{
    uint32 initial = (uint16)race_balance.speed, i;
    sint32 divisor, parameter;
    car->slip_angle[0] = 0;
    car->slip_angle[1] = 0;
    car->slip_scale[0] = 0;
    car->slip_scale[1] = 0;
    for (i = 0; i < 2; ++i)
    {
        car->lateral_force[i] = car->lateral_drag[i] = 0;
        car->drive_force[i] = car->brake_force[i] = 0;
    }
    car->speed_scale = (uint16)initial;
    if ((uint32)race_tuning.preset.mode == 1)
        car->speed_adjustment = 4096;
    else if ((uint32)race_tuning.preset.mode == 0 || (uint32)race_tuning.preset.mode == 2)
        car->speed_adjustment = 0;
    car->steering = 0;
    car->steer_negative = 0;
    car->steer_positive = 0;
    car->yaw_velocity = 0;
    car->steering_velocity = 0;
    car->braking_distance = 0;
    car->wake = 0;
    car->wake_blend = 0;
    for (i = 0; i < 8; ++i)
    {
        car->proximity[i] = 0;
    }
    parameter = car->parameters.stopping_scale;
    car->velocity[0] = 0;
    car->velocity[1] = 0;
    car->velocity[2] = 0;
    car->throttle = 0;
    car->drive_throttle = 0;
    car->brake = 0;
    car->front_brake = 0;
    car->rear_brake = 0;
    car->pedal_display = 0;
    car->pit_approach = 0;
    car->launch_throttle = 0;
    divisor = (sint32)int64_divide(0x800000, parameter, 0x80051920);
    parameter = car->parameters.grip_acceleration;
    initial = parameter < divisor ? (uint32)int64_divide((sint64)parameter * 4096, divisor, 0x80051968) : 4096;
    car->brake_scale = (uint16)initial;
    car->boost_latch = 65535;
    car->boost_torque = 0;
    car->boost_drive = 0;
    car->turbine[1] = 0;
    car->turbine[0] = 0;
    car->boost_rpm = 0;
    car->engine_torque = 0;
    car->engine_drag = 0;
    car->rev_limit = 0;
    car->speed = 0;
    car->gear = 1;
    car->rpm = 0;
    car->contact_mask = 0;
    car->impact_ticks = 0;
    car->impact = 0;
    car->peak_impact = 0;
    car->motion_locked = 0;
    car->rumble_large = 0;
    car->rumble_small = 0;
    race_wheel_state_init(car);
    car->forward_speed = 0;
    car->lateral_speed = 0;
    car->shift_mode = 0;
    car->engine_speed = 0;
    car->axle_speed[0] = 0;
    car->axle_speed[1] = 0;
    car->axle_flags[0] = 0;
    car->axle_flags[1] = 0;
    car->tilt_velocity[0] = 0;
    car->tilt_velocity[1] = 0;
    car->ground_mask = 0;
    car->collision_flags = 0;
    car->shift_delay = 0;
    car->front_downforce = 0;
    car->rear_downforce = 0;
    car->forward_acceleration = 0;
    car->lateral_acceleration = 0;
    car->axle_lateral[0] = car->axle_lateral[1] = 0;
    car->traction[0] = car->traction[1] = car->lateral_impulse = 0;
    for (i = 0; i < 2; ++i)
    {
        car->contact_normal[i] = 0;
    }
    car->contact_flags = 0;
    car->contact_impulse = 0;
    for (i = 0; i < 2; ++i)
    {
        car->collision_impulse[i] = 0;
    }
    return 8;
}

/* GTMAIN.EXE 8002DD9C */
void race_split_record(sint32 rank, sint32 checkpoint, uint32 elapsed)
{
    uint32 finish = 0, show = 0, timer;
    if (rank)
        return;
    race_session.timing.split_times[checkpoint] = elapsed;
    if (race_status.launch.run_mode != 5)
        return;
    if (checkpoint == 3 || checkpoint == 4)
    {
        show = 1;
        finish = !race_status.launch.variant || checkpoint == 4 && (uint32)race_status.launch.variant == 1;
    }
    else if (checkpoint == 2)
        show = 1;
    if (finish)
    {
        race_session.standings[0].time = elapsed;
        race_lap_time_append(elapsed);
        race_best_time_set(elapsed);
        event_speed_summary_begin();
        race_finish_mark(&race_session.vehicles[0].dynamics);
    }
    else if (show)
    {
        time_string_format(race_captions.record, elapsed);
        timer = race_session.tick_rate;
        race_session.timing.message_style = 0;
        race_session.timing.message_ticks = (uint16)(3 * timer);
    }
}

/* GTMAIN.EXE 8002DEB8 */
void race_lap_record(sint32 rank, sint32 lap, uint32 time, uint32 elapsed)
{
    uint32 kind, timer;
    sint32 limit = (sint16)race_session.laps;
    uint32 finish;
    if (!limit)
        limit = 100;
    if (limit < lap)
        return;
    if ((uint32)rank >= ROSTER_CAPACITY)
        game_failure("lap car slot", (uint32)rank);
    finish = lap == (sint16)race_session.laps;
    if (finish)
    {
        race_finish_mark(&race_session.vehicles[rank].dynamics);
        race_session.standings[rank].time = time;
    }
    if (race_session.standings[rank].player - 1u >= 2)
        return;
    if (finish)
    {
        kind = race_session.standings[rank].player;
        if (kind == 1)
            race_session.timing.finish_times[0] = race_session.standings[rank].time;
        else if (kind == 2)
            race_session.timing.finish_times[1] = race_session.standings[rank].time;
        race_mode_prepare();
        race_time_set(time);
        race_best_time_set(time);
    }
    else
    {
        time_string_format(race_captions.record, elapsed);
        timer = race_session.tick_rate;
        race_session.timing.message_style = 0;
        race_session.timing.message_ticks = (uint16)(3 * timer);
    }
    race_lap_time_append(elapsed);
    race_best_lap_set(elapsed);
}

static uint32 ai_fp(uint32 a, uint32 b)
{
    return (sint32)(a * b) / 4096;
}

static sint32 ai_div(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        arithmetic_failure(7);
    if (denominator == -1 && numerator == 0x80000000)
        arithmetic_failure(6);
    return (sint32)numerator / denominator;
}

/* GTMAIN.EXE 8005C418 */
sint32 race_suspension_angle(uint16 *output, sint32 first, sint32 second)
{
    sint32 magnitude, scale = 4096;
    if (first + 11380u < 0x58E9 && second + 11380u < 0x58E9)
    {
        magnitude = fixed_sqrt(ai_fp(second, second) + ai_fp(first, first), 6);
        if (magnitude < 11380)
            scale = magnitude < 1139 ? 0 : (sint32)ai_fp(1638, magnitude - 1138u);
    }
    *output = (uint16)scale;
    return scale ? (sint16)angle_atan_wide(0u - second, first) : 0;
}

/* GTMAIN.EXE 800574F8 */
uint32 race_lap_report(sint32 lap, uint32 checkpoint, uint32 time, sint32 rank)
{
    if (checkpoint >= 8)
        game_failure("checkpoint index", checkpoint);
    CHECKPOINT_RESULTS *results = &race_session.checkpoints[checkpoint];
    if (results->lap < lap)
    {
        results->lap = lap;
        results->count = 1;
        results->displayed = 0;
        results->times[0] = time;
        results->ranks[0] = rank;
        return 1;
    }
    if (lap != results->lap)
        return results->lap;
    uint32 position = results->count;
    if (position >= ROSTER_CAPACITY)
        game_failure("checkpoint capacity", position);
    while (position > results->displayed && time < results->times[position - 1])
    {
        --position;
    }
    /* only times shift during insertion */
    for (uint32 i = results->count; i > position; --i)
    {
        results->times[i] = results->times[i - 1];
    }
    results->times[position] = time;
    results->ranks[position] = rank;
    return ++results->count;
}

/* GTMAIN.EXE 8002D5A8 */
uint32 race_input_record_flush(REPLAY_INPUT *stream)
{
    uint32 offset = stream->cursor, duration = stream->duration, header = stream->header;
    uint32 flags = stream->flags, buttons = stream->buttons, steer = stream->steering, axes = stream->pedals;
    uint32 cursor = offset, prefix_middle = 0, prefix_low = 0;
    sint32 encoded;
    if (offset >= 8184)
    {
        game_failure("replay write cursor", offset);
    }
    header = header & 248 | duration & 7;
    if ((sint32)duration >= 8)
        header |= 128;
    stream->data[cursor++] = (uint8)header;
    if (header & 8)
        stream->data[cursor++] = (uint8)flags;
    if (header & 16)
        stream->data[cursor++] = (uint8)buttons;
    if (header & 32)
        stream->data[cursor++] = (uint8)steer;
    if (header & 64)
        stream->data[cursor++] = (uint8)axes;
    encoded = (sint32)duration >> 3;
    if (header & 128)
    {
        if (encoded > 0x1FFFFF)
        {
            stream->data[cursor++] = (uint8)(encoded >> 24 | 224);
            stream->data[cursor++] = (uint8)(encoded >> 16);
            stream->data[cursor++] = (uint8)(encoded >> 8);
        }
        else if (encoded >= 0x4000)
        {
            prefix_middle = 192;
            stream->data[cursor++] = (uint8)(encoded >> 16 | prefix_middle);
            stream->data[cursor++] = (uint8)(encoded >> 8);
        }
        else if (encoded >= 128)
        {
            prefix_low = 128;
            stream->data[cursor++] = (uint8)(encoded >> 8 | prefix_low);
        }
        stream->data[cursor++] = (uint8)encoded;
    }
    stream->cursor = (uint16)cursor;
    stream->length = (uint16)cursor;
    if ((sint32)cursor >= 8184)
        stream->stopped = 1;
    return 1;
}

/* GTMAIN.EXE 80055068 */
static uint32 events_control_latch(VEHICLE_DYNAMICS *car, uint8 value, uint32 hold, uint32 previous_result)
{
    if (hold)
    {
        car->event = value;
        car->event_ticks = (uint8)hold;
        return previous_result;
    }
    uint32 result = car->event_ticks;
    if (!result)
    {
        car->event = value;
        car->event_ticks = 0;
    }
    return result;
}

/* GTMAIN.EXE 80055068 */
uint32 race_course_events(VEHICLE_DYNAMICS *car, sint32 current, sint32 previous)
{
    const ROUTE_POINT *rows = course_track.routes[4].points;
    uint32 count = course_track.routes[4].count, wheel, contacts, surface, result, finished = 0;
    sint32 length, current_normal = current, previous_normal = previous, lap_limit, target, first, second;
    if (!count)
        return 0;
    if (car->pit_slot >= count)
        game_failure("pit route index", car->pit_slot);
    length = course_track.length;
    if (current < length / 2)
        current_normal = current + (uint32)length;
    if (previous < length / 2)
        previous_normal = previous + (uint32)length;
    if (car->control_delay)
        race_control_latch(car, 11, 0);
    if (car->lap_flags & 1)
    {
        if ((sint8)car->mode == 2)
            return 2;
        result = car->lap_flags & 16;
        if (car->behavior || !result)
            return result;
        if (((sint32)rows[3].progress) >= current_normal)
            return count * 4;
        result = current_normal < ((sint32)rows[count - 2].progress);
        if (!result)
            return result;
        target = rows[count - 3].progress;
        if (target < previous_normal && target >= current_normal)
        {
            result = race_behavior_set(car, 4);
            return events_control_latch(car, 12, 2 * race_session.tick_rate, result);
        }
        if (car->forward_speed + 5690 < 0x2C75)
        {
            result = car->lateral_speed + 5690 < 0x2C75;
            if (result)
                return result;
        }
        result = car->collision_flags;
        if (result)
            return result;
        return events_control_latch(car, 2, 0, 0);
    }
    if (car->mode)
    {
        result = car->lap_flags & 8;
        if (!result)
            return result;
    }
    lap_limit = (sint16)race_session.laps;
    if (lap_limit)
    {
        uint32 progress = car->progress, half = course_track.length >> 1;
        sint32 lap = (sint16)car->lap;
        if (progress >= half ? lap >= lap_limit : lap >= lap_limit + 1)
            if (!(car->lap_flags & 2))
                finished = 1;
    }
    if ((uint32)car->behavior == 3)
    {
        if (car->control_delay)
        {
            result = race_session.tick_rate;
            if ((uint32)car->control_delay == result)
                return race_wheel_surface_reset(car);
            return result;
        }
        contacts = 0;
        surface = tire_wear.minimum;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            if (car->wheels[wheel].wear != surface)
                ++contacts;
        }
        target = rows[car->pit_slot].progress;
        if (contacts && previous_normal < target && current_normal >= target)
        {
            race_vehicle_reset(car);
            if (race_session.solo_trial)
            {
                car->control_delay = 1;
                return 1;
            }
            car->control_delay = (uint16)(5 * race_session.tick_rate);
            return events_control_latch(car, 11, 0, 0);
        }
        result = current_normal < (sint32)(target + 0x10000u);
        if (result)
            return result;
        race_behavior_set(car, 4);
        result = car->lap_flags & 251;
        car->lap_flags = (uint8)result;
        return result;
    }
    if ((uint32)car->behavior == 2)
    {
        if (finished || !tire_wear.maximum)
        {
            result = race_behavior_set(car, 4);
            return events_control_latch(car, finished ? 8 : 9, 2 * race_session.tick_rate, result);
        }
        target = rows[car->pit_slot].progress - 1310720;
        if (previous_normal < target && current_normal >= target)
        {
            if ((sint32)car->forward_speed <= 125179)
                return race_behavior_set(car, 3);
            result = race_behavior_set(car, 4);
            if (!finished)
                return events_control_latch(car, 7, 2 * race_session.tick_rate, result);
            return result;
        }
        if (!finished && tire_wear.maximum)
            race_control_latch(car, 10, 0);
        result = ((sint8)car->mode);
        if (result)
            return result;
        result = car->lap_flags & 16;
        if (result)
            return result;
        race_behavior_set(car, 0);
        return events_control_latch(car, 0, 0, 0);
    }
    if ((uint32)car->behavior == 4)
    {
        if (!(sint8)car->mode && !(car->lap_flags & 16) && current_normal < length)
        {
            race_behavior_set(car, 0);
            race_control_latch(car, 0, 0);
        }
        if ((sint8)car->mode || car->finished)
        {
            first = rows[count - 1].progress;
            second = rows[count - 2].progress;
        }
        else
        {
            first = rows[count - 2].progress;
            second = rows[count - 3].progress;
        }
        if (previous_normal < first && current_normal >= first)
        {
            if (car->finished)
                race_finish_mark(car);
            else
            {
                result = race_behavior_set(car, 0);
                if (!finished)
                    events_control_latch(car, 6, 2 * race_session.tick_rate, result);
            }
            result = car->lap_flags & 247;
            car->lap_flags = (uint8)result;
            return result;
        }
        result = current_normal < second;
        if (!result)
        {
            if (finished)
                return result;
            return events_control_latch(car, (car->pedal_display & 15u) == 15 ? 5 : 4, 0, 0);
        }
        if (finished)
            return result;
        result = tire_wear.maximum;
        if (!result)
            return result;
        return events_control_latch(car, 10, 0, 0);
    }
    result = ((sint8)car->mode);
    if (result)
    {
        if (finished)
            return result;
        if (car->mode)
            target = rows[0].progress;
        else
            target = rows[1].progress;
    }
    else
    {
        result = car->lap_flags & 16;
        if (!result)
            return result;
        target = rows[1].progress;
    }
    if (previous_normal < target && current_normal >= target)
        return race_behavior_set(car, 2);
    result = car->lap_flags & 16;
    if (!result)
        return result;
    result = ((sint8)car->mode);
    if (!result)
        return result;
    target = rows[1].progress;
    result = current_normal < target;
    if (previous_normal >= target || result)
        return result;
    return race_behavior_set(car, 2);
}

/* GTMAIN.EXE 80055D50 */
void race_controls_ai_update(VEHICLE_DYNAMICS *car, sint32 index)
{
    const DRIVING_PROFILE *profile = race_driving_profile(car->parameters.gearbox.drive);
    sint32 drive = 0, braking = 0, oversteer = 0, sign = 1, steering = 0;
    sint32 direction_x;
    sint32 direction_z;
    uint32 s;
    uint32 c;
    sint32 angle;
    sint32 absolute_angle;
    sint32 force;
    sint32 limit;
    sint32 absolute_x, absolute_z, speed_estimate, coefficient, delta, next;
    sint32 distance;
    uint32 table_index;
    uint32 numerator;
    uint32 type;
    uint32 allow_changes;
    uint32 ai_mode;
    uint32 flags;
    sint32 first_speed, second_speed, control_mode, target, change;
    if (car->behavior - 6u < 2)
        goto steering_publish;
    if (car->route != 4)
        race_ai_segment_update(car);
    if ((sint8)car->motion_locked || race_session.elapsed_ticks < 6000)
    {
        drive = 1;
        goto steering_publish;
    }
    table_index = car->yaw & 4095;
    type = car->behavior;
    s = -angle_sin(table_index);
    c = angle_cos(table_index);
    if (type == 3)
        distance = 0x80000;
    else if (car->behavior == 4 && car->pit_approach)
        distance = 0xA0000;
    else
        distance = race_ai_distance(profile, car->forward_speed);
    race_ai_direction(car, distance, &direction_x, &direction_z);
    angle = angle_atan_wide(0u - direction_x, direction_z);
    angle = race_angle_delta(angle, (sint16)car->yaw);
    absolute_angle = angle < 0 ? (sint32)(0u - angle) : angle;
    if (car->recovery == 1)
    {
        if (absolute_angle >= 341)
        {
            if (car->contact_mask & 12)
                car->recovery = 2;
        }
        else if ((sint32)car->forward_speed < 5691)
            car->recovery = 2;
        else
            car->recovery = 0;
    }
    else if (car->recovery == 0)
    {
        if (absolute_angle >= 683)
            car->recovery = 1;
    }
    else if (car->recovery == 2)
    {
        if (absolute_angle < 341 && (sint32)car->forward_speed >= 5691)
            car->recovery = 0;
        else if (car->contact_mask & 3)
            car->recovery = 1;
    }
    if (car->recovery && car->recovery != 2 && absolute_angle >= 341)
    {
        sign = -1;
        if ((sint32)car->forward_speed < 2277)
            drive = -1;
        else
        {
            sign = 1;
            drive = 0;
            braking = 1;
        }
    }
    else
    {
        sign = -1;
        if ((sint32)car->forward_speed < -2275)
        {
            drive = 0;
            braking = 1;
        }
        else
        {
            sign = 1;
            drive = 1;
        }
    }
    if (drive == 1)
    {
        sint64 product_x = (sint64)direction_x * direction_x, product_z = (sint64)direction_z * direction_z;
        sint32 squared = (uint32)(product_x / 4096) + (uint32)(product_z / 4096);

        absolute_x = 0 - car->velocity[0];
        if (absolute_x < 0)
            absolute_x = car->velocity[0];
        absolute_z = 0 - car->velocity[1];
        if (absolute_z < 0)
            absolute_z = 0u - absolute_z;
        speed_estimate = absolute_x + (uint32)absolute_z - ((absolute_x < absolute_z ? absolute_x : absolute_z) >> 1);
        if (speed_estimate >= 5690)
        {
            table_index = angle_atan_wide(0 - car->velocity[0], car->velocity[1]) & 4095;
            s = -angle_sin(table_index);
            c = angle_cos(table_index);
        }
        delta = ai_fp(c, direction_x) - ai_fp(s, direction_z);
        product_x = (sint64)delta * speed_estimate;
        product_x = int64_divide((sint64)(sint32)(product_x / 4096) * 4096, squared, 0x80056180);
        product_x = (sint64)(sint32)product_x * 1304;
        force = (sint32)(product_x / 4096);
        if ((sint32)car->forward_speed >= 0)
            force = 0u - force;
        coefficient = 0;
        if (force > 0 && force >= (sint32)car->yaw_velocity || force < 0 && (sint32)car->yaw_velocity >= force)
        {
            coefficient = ai_fp(force - car->yaw_velocity, profile->steering);
            limit = (sint16)car->parameters.steering_peak;
            if (force > 0 && coefficient > limit)
            {
                oversteer = ai_div((uint32)coefficient << 12, limit);
                coefficient = limit;
            }
            else if (force < 0 && coefficient < -limit)
            {
                oversteer = ai_div((0u - coefficient) << 12, limit);
                coefficient = -limit;
            }
        }
        steering = coefficient + (uint32)(sint16)car->slip_angle[0];
        if (steering > 512)
            steering = 512;
        else if (steering < -512)
            steering = -512;
    }
    else if (angle < -227)
        steering = -512;
    else if (angle >= 228)
        steering = 512;
    else
        steering = ai_fp(9238, angle);
    if (sign == -1)
        steering = -steering;
steering_publish:
    if ((sint8)car->mode == 2 || car->behavior)
    {
        next = (sint16)car->steering;
        if (next < steering)
        {
            numerator = ((sint16)car->parameters.axle_angle) * race_session.physics_step;
            if ((sint32)numerator < 0)
                numerator += 65535;
            next = (sint16)(car->steering + (uint32)((sint32)numerator >> 16));
            car->steering = (uint16)next;
            if (steering < next)
                car->steering = (uint16)steering;
        }
        else if (steering < (sint16)car->steering)
        {
            numerator = ((sint16)car->parameters.axle_angle) * race_session.physics_step;
            if ((sint32)numerator < 0)
                numerator += 65535;
            next = (sint16)(car->steering - (uint32)((sint32)numerator >> 16));
            car->steering = (uint16)next;
            if (next < steering)
                car->steering = (uint16)steering;
        }
    }
    if (car->behavior == 7)
    {
        car->throttle = 0;
        car->brake = 0;
        car->drive_throttle = 0;
        car->front_brake = 0;
        car->rear_brake = 0;
        return;
    }
    if (car->behavior - 5u < 2)
    {
        flags = car->forward_speed;
        car->throttle = 0;
        car->drive_throttle = 0;
        if (flags + 1137 >= 0x8E3 || car->lateral_speed + 1137 >= 0x8E3)
        {
            car->brake = 4096;
            car->front_brake = 4096;
            car->rear_brake = 4096;
            race_brake_assist(car);
        }
        else
        {
            car->brake = 0;
            car->front_brake = 0;
            car->rear_brake = 0;
            race_behavior_set(car, 7);
        }
        return;
    }
    car->drive_throttle = 0;
    car->front_brake = 0;
    car->rear_brake = 0;
    car->throttle = 0;
    car->brake = 0;
    if (drive != 1)
    {
        race_session.gears[index].reverse = drive == -1 ? 1 : 0;
        car->drive_throttle = (uint16)(drive == -1 ? 4096 : 0);
        car->rear_brake = (uint16)(braking ? 4096 : 0);
        car->front_brake = (uint16)(braking ? 4096 : 0);
        type = car->front_brake;
        car->throttle = car->drive_throttle;
        car->brake = (uint16)type;
        race_brake_assist(car);
        goto oversteer_apply;
    }
    allow_changes = 0;
    if (car->forward_speed + 1137 >= 0x8E3)
    {
        direction_x = car->velocity[0];
        direction_z = car->velocity[1];
        angle = angle_atan_wide(0u - direction_x, direction_z);
        race_angle_delta(angle, (sint16)car->yaw);
    }
    ai_mode = car->route;
    car->pit_approach = 0;
    if (ai_mode == 4)
    {
        first_speed = second_speed = 22760;
        control_mode = 3;
        car->pit_approach = 1;
    }
    else if (car->route != 3)
    {
        allow_changes = 1;
        first_speed = car->target_speed;
        second_speed = car->next_speed;
        control_mode = car->current_speed_mode;
    }
    else
    {
        sint32 progress = car->progress, course_length;
        course_length = course_track.length;
        const AI_ROUTE *route = course_route(4);
        const ROUTE_POINT *rows = route->points;
        if (progress < course_length / 2)
            progress += (uint32)course_length;
        target = (sint16)race_session.laps;
        if (target)
        {
            sint32 lap = (sint16)car->lap;
            if ((car->progress >= course_track.length >> 1 ? lap >= target : lap >= target + 1) && !(car->lap_flags & 2))
                goto ordinary_speed;
        }
        if (tire_wear.maximum)
        {
            if (progress < (sint32)rows[1].progress)
            {
                first_speed = (sint32)car->target_speed < 138836 ? (sint32)car->target_speed : 138836;
                second_speed = (sint32)car->next_speed < 138836 ? (sint32)car->next_speed : 138836;
                control_mode = 4;
                goto speed_ready;
            }
            if (progress < (sint32)rows[2].progress || progress < (sint32)rows[route->count - 3].progress)
            {
                first_speed = second_speed = 116076;
                control_mode = 3;
                car->pit_approach = 1;
                goto speed_ready;
            }
        }
    ordinary_speed:
        first_speed = car->target_speed;
        second_speed = car->next_speed;
        control_mode = car->current_speed_mode;
    }
speed_ready:
    if (control_mode == 0)
        car->drive_throttle = 4096;
    else if (control_mode == 1 || control_mode == 3 || control_mode == 4)
    {
        sint32 speed = car->forward_speed, reference = control_mode == 1 ? first_speed : second_speed;
        next = (sint16)race_speed_control(speed, reference - 2276u, 3072, (control_mode == 1 ? -2048 : control_mode == 3 ? -8192 : -4096));
        car->drive_throttle = (uint16)next;
        car->shift_delay = (uint8)(next != 4096 && next != 0);
        speed = car->forward_speed;
        if (reference < speed && !(sint16)car->drive_throttle)
        {
            numerator = (uint32)race_speed_control(speed, second_speed - 2276u, (control_mode == 1 ? -8192 : control_mode == 3 ? 0 : -2048), 4096) * car->brake_scale;
            if ((sint32)numerator < 0)
                numerator += 4095;
            numerator >>= 12;
            car->rear_brake = (uint16)numerator;
            car->front_brake = (uint16)numerator;
        }
    }
    ai_mode = car->route;
    if (ai_mode == 3)
    {
        if ((sint8)car->proximity[3] && (sint8)car->proximity[1])
            car->drive_throttle = (uint16)((sint16)car->drive_throttle / 2);
        goto controls_publish;
    }
    if (car->braking_distance)
    {
        if (!allow_changes)
            goto controls_publish;
        if (!(sint8)car->proximity[1])
        {
            change = race_ai_mode_right(ai_mode);
            if (change != -1)
                goto change_mode;
        }
        if (!(sint8)car->proximity[2])
        {
            change = race_ai_mode_left(ai_mode);
            if (change != -1)
                goto change_mode;
        }
    }
    if (!allow_changes)
        goto controls_publish;
    if (!((sint8)car->proximity[0] + (sint8)car->proximity[1] + (sint8)car->proximity[2] + (sint8)car->proximity[3] + (sint8)car->proximity[4]))
        change = race_ai_mode_neutral(car->route);
    else
    {
        sint32 right = (sint8)car->proximity[3], left = (sint8)car->proximity[4];
        if (!right && !left || right && left)
            goto controls_publish;
        ai_mode = car->route;
        if (right)
        {
            change = race_ai_mode_left(ai_mode);
            if (change != -1)
                goto change_mode;
        }
        if (!left)
            goto controls_publish;
        change = race_ai_mode_right(ai_mode);
    }
    if (change == -1)
        goto controls_publish;
change_mode:
    race_ai_mode_set(car, (uint8)change);
controls_publish:;
    type = car->front_brake;
    car->throttle = car->drive_throttle;
    car->brake = (uint16)type;
    race_throttle_assist(car);
    race_brake_assist(car);
    if ((sint8)car->mode == 2 || car->behavior)
        race_session.gears[index].reverse = 0;
oversteer_apply:
    if (oversteer && car->gear >= 2)
    {
        delta = oversteer - 4096u;
        coefficient = 4096 - ai_fp(profile->throttle_cut, delta);
        if (coefficient < 0)
            coefficient = 0;
        next = ai_fp(coefficient, ((sint16)car->drive_throttle));
        car->drive_throttle = (uint16)next;
        car->throttle = (uint16)next;
        numerator = ai_fp(profile->brake_gain, delta);
        next = car->front_brake + numerator;
        car->front_brake = (uint16)next;
        if ((sint16)next >= 4097)
            car->front_brake = 4096;
        next = car->front_brake;
        car->brake = (uint16)next;
        car->rear_brake = (uint16)next;
        race_brake_assist(car);
    }
    if (!car->parameters.gearbox.drive && ((sint16)car->steering >= 23 && (sint32)car->yaw_velocity < -227 || (sint16)car->steering < -22 && (sint32)car->yaw_velocity >= 228))
    {
        next = (sint16)car->steering;
        if (next < 0)
            next = -next;
        next = ai_fp(4096 - (next < 228 ? (sint32)((uint32)next << 12) / 227 : 4096) / 2, ((sint16)car->drive_throttle));
        car->drive_throttle = (uint16)next;
        car->throttle = (uint16)next;
    }
}

const AI_ROUTE *course_route(uint32 mode)
{
    if (mode >= 7 || !course_track.routes[mode].count)
        game_failure("missing AI route", mode);
    return &course_track.routes[mode];
}

static sint32 route_divide(sint32 numerator, sint32 denominator, uint32 owner)
{
    if (!denominator)
        game_failure("GTMAIN AI route BREAK7", owner);
    if ((uint32)numerator == 0x80000000 && denominator == -1)
        game_failure("GTMAIN AI route BREAK6", owner);
    return numerator / denominator;
}

static uint32 product_shift12(sint32 first, sint32 second)
{
    return (uint32)((sint64)first * second / 4096);
}

static sint32 route_position(sint32 segment, uint32 x, uint32 z)
{
    const uint32 position[3] = {x << 4, 0, z << 4};
    return course_segment_find(segment, position);
}

/* GTMAIN.EXE 80053148 */
sint32 race_ai_route_segment(const ROUTE_POINT *records, uint32 index, sint32 segment)
{
    const ROUTE_POINT *previous = &records[index - 1], *current = &records[index];
    if (!previous->kind)
    {
        uint32 x = previous->x, z = previous->z;
        uint32 target_x = current->x, target_z = current->z;
        uint32 ax = x - target_x, az = z - target_z;
        if ((sint32)ax < 0)
            ax = 0 - ax;
        if ((sint32)az < 0)
            az = 0 - az;
        sint32 minimum = ax;
        if ((sint32)az < minimum)
            minimum = az;
        sint32 steps = (sint32)(ax + az - (minimum >> 1)) / 81920;
        if (!steps)
            steps = 1;
        if (steps <= 0)
            return segment;
        sint32 dx = target_x - x, dz = target_z - z;
        uint32 sample = 1;
        do
        {
            sint32 fraction = route_divide(sample << 12, steps, 0x8005323C);
            segment = route_position(segment, x + product_shift12(fraction, dx), z + product_shift12(fraction, dz));
            ++sample;
        } while ((sint32)sample <= steps);
        return segment;
    }
    uint32 angle = previous->angle;
    uint32 radius_word = previous->radius;
    sint32 c = angle_cos(angle);
    uint32 previous_z = previous->z;
    sint32 s = angle_sin(angle);
    uint32 previous_x = previous->x;
    uint32 target_x = current->x, target_z = current->z;
    uint32 dx = product_shift12(c, radius_word);
    uint32 dz = product_shift12(-s, radius_word);
    uint32 center_x = previous_x - dx, center_z = previous_z + dz;
    sint32 first_angle = angle_atan_wide(center_x - previous_x, previous_z - center_z);
    sint32 last_angle = angle_atan_wide(center_x - target_x, target_z - center_z);
    sint32 span;
    if ((sint32)radius_word <= 0)
    {
        radius_word = 0 - radius_word;
        if (first_angle < last_angle)
            first_angle += 4096u;
        span = first_angle - (uint32)last_angle;
    }
    else
    {
        span = last_angle - (uint32)first_angle;
        if (last_angle < first_angle)
        {
            last_angle += 4096u;
            span = last_angle - (uint32)first_angle;
        }
    }
    sint32 steps = span / 170;
    if (!steps)
        steps = 1;
    if (steps <= 0)
        return segment;
    uint32 sample = 1;
    do
    {
        sint32 fraction = route_divide(sample << 12, steps, 0x8005345C);
        uint32 sample_angle = (sint32)((4096u - fraction) * first_angle) / 4096 + (sint32)(fraction * (uint32)last_angle) / 4096;
        sint32 sample_sine = angle_sin(sample_angle);
        uint32 offset_x = product_shift12(sample_sine, radius_word);
        sint32 sample_cosine = angle_cos(sample_angle);
        uint32 offset_z = product_shift12(sample_cosine, radius_word);
        segment = route_position(segment, center_x - offset_x, center_z + offset_z);
        ++sample;
    } while ((sint32)sample <= steps);
    return segment;
}

/* GTMAIN.EXE 80053620 */
uint32 race_ai_route_ground(sint32 *height, sint32 *pitch, sint32 *roll, uint32 *flags, sint32 x, sint32 z, sint32 angle, uint32 segment)
{
    sint32 s = (sint32)((uint32)angle_sin(angle) << 11) / 4096;
    sint32 c = (sint32)((uint32)angle_cos(angle) << 11) / 4096;
    GROUND_QUERY query = {
        .position = {(uint32)x << 4, 6553600, (uint32)z << 4},
          .segment = (uint16)segment
    };
    uint32 mutable_segment = segment;
    uint32 ground_word = collision_query(&query);
    sint32 ground = (sint32)ground_word >> 4;
    if (ground_word == 0x7fffffff)
    {
        ground = 0x7fffffff;
        *flags = 0;
    }
    else
        *flags = query.flags & 2;
    sint32 first = collision_height_query(x - (uint32)s, z + (uint32)c, 409600, &mutable_segment);
    sint32 second = collision_height_query(x + (uint32)s, z - (uint32)c, 409600, &mutable_segment);
    sint32 third = collision_height_query(x - (uint32)c, z - (uint32)s, 409600, &mutable_segment);
    sint32 fourth = collision_height_query(x + (uint32)c, z + (uint32)s, 409600, &mutable_segment);
    if (ground == 0x7fffffff || first == 0x7fffffff && second == 0x7fffffff || third == 0x7fffffff && fourth == 0x7fffffff)
        return 1;
    *height = ground;
    sint32 difference, distance;
    if (first == 0x7fffffff)
    {
        difference = ground - (uint32)second;
        distance = 2048;
    }
    else if (second == 0x7fffffff)
    {
        difference = first - (uint32)ground;
        distance = 2048;
    }
    else
    {
        difference = first - (uint32)second;
        distance = 4096;
    }
    *pitch = angle_atan_wide(difference, distance);
    if (third == 0x7fffffff)
    {
        difference = ground - (uint32)fourth;
        distance = 2048;
    }
    else if (fourth == 0x7fffffff)
    {
        difference = third - (uint32)ground;
        distance = 2048;
    }
    else
    {
        difference = third - (uint32)fourth;
        distance = 4096;
    }
    *roll = angle_atan_wide(difference, distance);
    return 0;
}

/* GTMAIN.EXE 80053898 */
sint32 race_ai_routes_relocate(COURSE_READER *reader)
{
    sint32 course_length = course_track.length;
    sint32 half_length = course_length / 2;
    uint32 size = reader->remaining, header[9];
    const uint8 *base = reader->cursor;
    memcpy(header, course_take(reader, 9, 4), sizeof(header));
    if (header[0] != size || header[1] != 7)
        game_failure("route directory", size);
    for (uint32 table = 0; table < 7; ++table)
    {
        uint32 offset = header[table + 2];
        if (!offset)
            continue;
        if (offset < sizeof(header) || offset > size - 4)
            game_failure("route offset", offset);
        COURSE_READER source = {base + offset, size - offset};
        AI_ROUTE *route = &course_track.routes[table];
        memcpy(&route->count, course_take(&source, 1, 4), 4);
        if (route->count < (table == 4 ? 10 : 4u) || route->count > 84)
            game_failure("route points", route->count);
        ROUTE_POINT *records = route->points;
        sint32 count = route->count;
        memcpy(records, course_take(&source, route->count, sizeof(*records)), route->count * sizeof(*records));
        sint32 segment = course_start_segment();
        for (sint32 i = 0; i < count; ++i)
        {
            ROUTE_POINT *row = &records[i];
            const uint32 position[3] = {row->x << 4, 0, row->z << 4};
            if (i)
                segment = race_ai_route_segment(records, i, segment);
            else
                segment = course_segment_find(segment, position);
            uint32 progress = course_progress(segment, position);
            sint32 x = row->x;
            row->progress = progress;

            sint32 height, pitch, roll;
            uint32 flags;
            if (race_ai_route_ground(&height, &pitch, &roll, &flags, x, row->z, row->angle, segment))
            {
                row->height = 0;
                row->pitch = 0;
                row->roll = 0;
            }
            else
            {
                row->height = height;
                row->pitch = pitch;
                row->roll = roll;
            }
            if (table == 4)
            {
                if ((sint32)row->progress < half_length)
                    row->progress = course_length + row->progress;
            }
        }
    }
    return 0 - size;
}

/* GTMAIN.EXE 80057460 */
uint32 race_event_tables_reset(void)
{
    race_session.elapsed_ticks = 0;
    for (uint32 i = 0; i < 8; ++i)
    {
        CHECKPOINT_RESULTS *results = &race_session.checkpoints[i];
        for (uint32 j = 0; j < ROSTER_CAPACITY; ++j)
        {
            results->times[j] = 0x405f7dfd;
        }
        results->lap = -1;
        results->count = 0;
        results->displayed = 0;
    }
    return 0;
}

/* GTMAIN.EXE 8006200C */
uint32 race_speed_tables_reset(void)
{
    collision_cache = (COLLISION_CACHE){.bank = 1};
    for (uint32 car = 0; car < ROSTER_CAPACITY; ++car)
    {
        for (uint32 slot = 0; slot < OPPONENT_COUNT; ++slot)
        {
            CAR_CONTACT *contact = &collision_cache.pairs[car][slot];
            contact->fraction = 4096;
            contact->corner = -1;
            contact->side = -1;
        }
    }
    return 1;
}
