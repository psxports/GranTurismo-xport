#include <string.h>
#include <stdio.h>

#include "hd.h"
#include "race_transitions.h"
#include "game_state.h"
#include "game_services.h"

/* GTMAIN.EXE 80028F00 */
void race_input_update(RACE_PAD *state, const RACE_CONTROLS *controls)
{
    static const uint8 steering[3] = {128, 37, 120};
    static const uint8 range[2] = {0, 255};
    sint32 port = (sint16)state->port;
    const uint8 *packet;
    uint32 connected, previous, kind;
    if (port == -1)
        return;
    packet = pad_packet(port);
    if (packet[0])
    {
        if (state->connected)
            race_pad_reset(state);
        return;
    }
    connected = state->connected;
    previous = state->held;
    state->connected = (uint8)1;
    state->held = (uint16)0;
    state->flags = (uint8)0;
    input_decode(&state->buttons, packet);
    kind = packet[1] & 0xF0;
    state->family = (uint8)kind;
    switch (kind)
    {
        case 0x40:
            race_pad_map(state, packet, controls->digital, steering, range, range, 0);
            break;
        case 0x20:
            race_pad_map(state, packet, controls->twist, controls->steering, controls->twist_throttle, controls->twist_brake, 0);
            state->flags = (uint8)(state->flags | 8);
            break;
        case 0x50:
        case 0x70:
            race_pad_map(state, packet, controls->analog, steering, controls->analog_throttle, controls->analog_brake, 1);
            break;
        default:
            race_pad_reset(state);
            break;
    }
    state->pressed = (uint16)(connected ? (uint32)state->held & ((uint32)state->held ^ previous) : 0);
}

/* GTMAIN.EXE 80029928 */
sint32 race_menu_input(void)
{
    uint32 pressed, held;
    sint32 selected, count;
    FUNCTION_MARKER(0x80029928, "GTMAIN.EXE");
    menu_request_phase_tick();
    menu_scroll_tick();
    pressed = driver_pads[0].buttons.pressed;
    selected = (sint8)race_session.license.selected;
    held = driver_pads[0].buttons.held;
    count = (sint8)race_session.license.count;
    if (pressed & 0x80)
    {
        race_sound_effect_default(0);
        race_session.license.pulse = 7;
        --selected;
        if (selected == -1)
            selected = count - 1;
    }
    if (pressed & 0x20)
    {
        race_sound_effect_default(0);
        race_session.license.pulse = 7;
        if (++selected >= count)
            selected = 0;
    }
    {
        sint32 animation = (sint8)race_session.license.velocity;
        race_session.license.selected = (uint8)selected;
        if (!animation)
        {
            if (held & 0x10)
            {
                if (race_session.license.line)
                    race_session.license.velocity = (uint8)-3;
            }
            else if (held & 0x40)
            {
                if (((sint8)race_session.license.line) < ((sint8)race_session.license.limit))
                    race_session.license.velocity = 3;
            }
        }
    }
    if (pressed & 0x6000)
    {
        race_sound_effect_default(4);
        return 1;
    }
    return 0;
}

/* GTMAIN.EXE 8006CA50 */
uint32 time_string_format(char *destination, uint32 milliseconds)
{
    if (!milliseconds || milliseconds == 0xFFFFFFFF)
    {
        memcpy(destination, "--:--:---", 10);
        return 9;
    }
    if (milliseconds > 35999999)
        milliseconds = 35999999;
    uint32 seconds = milliseconds / 1000;
    uint32 minutes = seconds / 60;
    sint32 hours = minutes / 60;
    if (!hours)
        return snprintf(destination, 16, "%2d:%02d:%03d", (int)minutes, (int)(seconds % 60), (int)(milliseconds % 1000));
    return snprintf(destination, 16, "%d-%02d'%02d\"%d", hours, (int)(minutes % 60), (int)(seconds % 60), (int)(milliseconds / 100 % 10));
}

/* GTMAIN.EXE 8002D8BC */
uint32 race_time_set(uint32 time)
{
    uint32 mode = race_session.replay;
    if (mode)
        return mode;
    race_session.timing.total_time = time;
    return time_string_format(race_captions.total, time);
}

/* GTMAIN.EXE 8002D9FC */
uint32 race_lap_time_store(uint32 time)
{
    sint32 index = (sint8)race_session.timing.lap_count;
    if (race_session.replay)
        return index < 100;
    if (index < 100)
        race_session.timing.lap_times[index] = time;
    return (uint32)index << 2;
}

/* GTMAIN.EXE 800313F8 */
sint32 race_sound_callbacks_apply(CAR_SOUND_CALLBACK primary, CAR_SOUND_CALLBACK secondary, CAR_SOUND_CALLBACK other)
{
    sint32 index = 0;
    sint32 count = race_roster.active_count;
    if (count <= 0)
        return count;
    do
    {
        sint32 kind = race_session.standings[index].player;
        CAR_SOUND_CALLBACK callback = kind == 1 ? primary : kind == 2 ? secondary : other;
        if (callback)
            callback(&car_audio[index]);
        ++index;
        count = race_roster.active_count;
    } while (index < count);
    return 0;
}

/* GTMAIN.EXE 8002E574 */
WHEEL_EFFECT *race_effect_alloc(void)
{
    uint32 group, bit;
    for (group = 0; group < 4; ++group)
    {
        uint32 mask = race_session.wheel_effect_mask[group];
        for (bit = 0; bit < 32; ++bit)
        {
            if (!(mask >> bit & 1u))
            {
                race_session.wheel_effect_mask[group] = mask | 1u << bit;
                hd_smoke_spawn(group, bit);
                return &race_session.wheel_effects[group][bit];
            }
        }
    }
    return 0;
}

/* GTMAIN.EXE 8002E620 */
void race_effect_init(WHEEL_EFFECT *effect)
{
    *effect = (WHEEL_EFFECT){.uv_clut = 0x7FC00080u, .uv_page = 0x0026008Fu, .uv_bottom = 0x0F8F0F80u, .radius = 16, .growth = 17, .decay = 137, .lifetime = 4095};
}

static uint32 race_license_result_service(VEHICLE_DYNAMICS *car_state)
{
    return race_objective_update(car_state);
}

/* GTMAIN.EXE 80029F40 */
uint32 race_license_result_tick(void)
{
    const LICENSE_TEST *record;
    const DRIVER_TIME *thresholds;
    uint32 result, second, third, time, category = 0;
    if (race_status.launch.run_mode != 4 || (sint8)race_session.license.status)
        return 4;
    result = race_license_result_service(&race_session.vehicles[0].dynamics);
    if (!result)
        return result;
    thresholds = license_time_records();
    record = race_mode_record();
    second = thresholds[1].time;
    third = thresholds[0].time;
    if (!second)
        second = record->target_time;
    if (!third)
        third = second;
    time = race_objective.time;
    if (record->target_time < time)
        result = 0xFFFFFFFF;
    else if (second < time)
        category = 1;
    else
        category = third < time ? 2 : 3;
    {
        sint32 lap = (sint16)race_session.vehicles[0].dynamics.lap;
        race_session.license.status = (uint8)result;
        race_session.license.medal = (uint8)category;
        if (lap < 2)
        {
            if (!category)
                time = 0;
            race_session.vehicles[0].dynamics.lap = 2;
            race_session.standings[0].time = time;
            race_time_set(time);
            race_lap_time_append(time);
        }
    }
    {
        uint16 countdown = (uint16)race_session.tick_rate;
        race_session.phase = 3;
        race_session.result_timer = countdown;
    }
    return 3;
}

/* GTMAIN.EXE 80030C24 */
uint32 race_assist_tick(void)
{
    sint32 result = race_choice_input_tick();
    if (result >= 0 && result < 2)
    {
        race_session.assist = 0;
        race_sound_effect_default(4);
    }
    else if (!(sint16)race_session.countdown_seconds)
        race_session.assist = 0;
    return race_selector_set((sint16)race_session.timing.choice != 0);
}

/* GTMAIN.EXE 80030B0C */
void race_assist_reset(void)
{
    race_session.timing.choice_ticks = 0;
    race_session.timing.choice = 0;
}

/* GTMAIN.EXE 8002B190 */
void race_mode_tick(void)
{
    if (!(sint16)race_session.phase)
        return;
    switch (race_status.launch.run_mode)
    {
        case 0:
            single_race_results_tick();
            break;
        case 1:
            race_summary_delay_tick();
            break;
        case 2:
            race_summary_delay_tick();
            break;
        case 3:
            event_results_tick();
            break;
        case 4:
            if ((sint16)race_session.phase == 3)
            {
                uint16 countdown = (uint16)(race_session.result_timer - 1);
                race_session.result_timer = countdown;
                if ((sint16)countdown == -1)
                {
                    driver_mode_set(&race_session.cameras[0], 3);
                    race_session.phase = 4;
                    race_session.result_timer = 0;
                    race_session.demo_overlay = 0;
                }
            }
            break;
        case 5:
            event_speed_summary_tick();
            break;
        default:
            break;
    }
}

/* GTMAIN.EXE 8002B0DC */
sint32 race_countdown_tick(void)
{
    sint32 timer = (sint16)race_session.countdown_ticks, divisor, numerator, quotient, previous;
    if (!timer)
        return 0;
    numerator = (sint16)(timer - 1);
    divisor = race_session.tick_rate;
    if (!divisor)
        game_failure("GTMAIN race countdown division by zero", 0x8002B114);
    quotient = numerator / divisor;
    previous = (sint16)race_session.countdown_seconds;
    race_session.countdown_ticks = (uint16)(timer - 1);
    race_session.countdown_seconds = (uint16)quotient;
    if (previous != quotient && quotient < 4)
    {
        sint32 sound = 8;
        if (!quotient)
        {
            race_stream_start((sint8)race_session.music_track, 1);
            sound = 10;
        }
        return race_sound_effect_default(sound);
    }
    return quotient < 4;
}

/* GTMAIN.EXE 8002ADA4 */
uint32 race_rumble_clear(void)
{
    input_rumble(0, 0, 0);
    return input_rumble(4, 0, 0);
}

static sint32 spline_fixed64(sint64 value)
{
    return (sint32)(value / 4096);
}

static sint32 spline_fixed32(uint32 a, uint32 b)
{
    return (sint32)(a * b) / 4096;
}

static sint32 spline_weight(uint32 numerator, uint32 denominator)
{
    return (sint32)int64_divide((sint64)(sint32)numerator * 4096, (sint32)denominator, 0x800542C4);
}

/* GTMAIN.EXE 80054164 */
void race_ai_spline_position(sint32 mode, sint32 segment, sint32 progress, sint32 *first, sint32 *second)
{
    const AI_ROUTE *route = course_route(mode);
    const ROUTE_POINT *rows = route->points;
    sint32 length = course_track.length, count = route->count, previous = 0, next = 0, weight = 0;
    sint32 start;
    uint32 end;
    sint32 step;
    sint32 lower;
    sint32 upper;
    const ROUTE_POINT *previous_row, *next_row;
    if ((uint32)segment > route->count)
        game_failure("route segment", (uint32)segment);
    if (progress < 0)
        progress += (uint32)length;
    else if (progress >= length)
        progress -= (uint32)length;
    start = rows[0].progress;
    if (progress < start)
    {
        previous = count - 1u;
        end = rows[previous].progress;
        weight = spline_weight(progress + (uint32)length - end, length + (uint32)start - end);
    }
    else if (progress >= (sint32)rows[count - 1].progress)
    {
        previous = count - 1u;
        end = rows[previous].progress;
        weight = spline_weight(progress - end, length + rows[0].progress - end);
    }
    else
    {
        for (step = 0; step <= count; step += 1u)
        {
            segment = ((step & 1) ? (uint32)segment + (uint32)step : (uint32)segment - (uint32)step);
            next = segment;
            if (next < 0)
                next += (uint32)count;
            else if (next >= count)
                next -= (uint32)count;
            if (!next)
                continue;
            previous = next - 1u;
            if (previous < 0)
                previous += (uint32)count;
            lower = rows[previous].progress;
            if (progress < lower)
                continue;
            upper = rows[next].progress;
            if (progress < upper)
            {
                weight = spline_weight(progress - (uint32)lower, upper - (uint32)lower);
                break;
            }
        }
    }
    previous_row = &rows[previous];
    next_row = &rows[next];
    if (!previous_row->kind)
    {
        uint32 x = previous_row->x, next_x = next_row->x;
        sint64 x_product = (sint64)weight * (sint32)(next_x - x);
        uint32 z = previous_row->z, next_z = next_row->z;
        sint64 z_product = (sint64)weight * (sint32)(next_z - z);
        *first = x + spline_fixed64(x_product);
        *second = z + spline_fixed64(z_product);
    }
    else
    {
        sint32 radius = previous_row->radius, angle = previous_row->angle & 4095;
        sint64 cosine_product = (sint64)angle_cos(angle) * radius;
        sint32 s = -angle_sin(angle);
        uint32 next_x = next_row->x, next_z = next_row->z;
        uint32 fx = spline_fixed64(cosine_product);
        uint32 fz = spline_fixed64((sint64)s * radius);
        uint32 center_x = previous_row->x - fx, center_z = previous_row->z + fz;
        /* Use the canonical angle service with the existing shared LZ binding */
        sint32 first_angle = angle_atan_wide(0 - fx, 0 - fz);
        sint32 second_angle = angle_atan_wide(center_x - next_x, next_z - center_z);
        if (radius > 0)
        {
            if (second_angle < first_angle)
                second_angle += 4096u;
        }
        else
        {
            radius = 0u - radius;
            if (first_angle < second_angle)
                first_angle += 4096u;
        }
        angle = spline_fixed32(4096u - weight, first_angle) + (uint32)spline_fixed32(weight, second_angle);
        s = angle_sin(angle);
        *first = center_x - spline_fixed64((sint64)s * radius);
        s = angle_cos(angle);
        *second = center_z + spline_fixed64((sint64)s * radius);
    }
}

/* GTMAIN.EXE 80053CD8 */
void race_ai_segment_speed(VEHICLE_DYNAMICS *car)
{
    const AI_ROUTE *route = course_route(car->route);
    const ROUTE_POINT *rows = route->points;
    uint32 old_speed = car->next_speed;
    uint32 segment;
    sint32 sum;
    uint32 wheel;
    uint32 sqrt_value;
    sint32 count = route->count;
    sint32 radius;
    sint32 strength;
    uint32 friction;
    sint32 coefficient;
    sint32 value;
    sint32 angle;
    sint32 speed;
    car->current_speed_mode = car->next_speed_mode;
    segment = car->route_segment;
    car->target_speed = old_speed;
    if (segment > route->count)
        game_failure("route speed segment", segment);
    car->next_speed_mode = (uint8)((sint32)segment == count ? 0 : (uint8)rows[segment].kind);
    if (!car->next_speed_mode)
    {
        car->next_speed = car->parameters.top_speed;
        return;
    }
    if (car->next_speed_mode != 1)
        return;
    segment = car->route_segment;
    while ((sint32)segment >= count)
    {
        segment -= count;
    }
    radius = rows[segment].radius;
    strength = spline_fixed64((sint64)radius * 32);
    if (strength < 0)
        strength = 0u - strength;
    if (strength > 4096)
        strength = 4096;
    friction = spline_fixed64((sint64)strength * (sint32)car->parameters.tire_acceleration) + car->parameters.grip_acceleration;
    if (tire_wear.maximum && !(car->lap_flags & 16))
    {
        sum = 0;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            sum = (uint32)sum + car->wheels[wheel].grip_scale;
        }
        friction = spline_fixed32((sint32)((uint32)sum << 16) >> 18, friction);
    }
    coefficient = spline_fixed32(((sint16)car->throttle_limit), friction);
    value = spline_fixed64((sint64)radius * coefficient);
    angle = rows[segment].roll;
    if (radius > 0)
    {
        if (angle < 0)
            value = (sint32)int64_divide((sint64)value * 4096, angle_sin(angle) + 4096, 0x80053FC0);
    }
    else
    {
        value = 0u - value;
        if (angle > 0)
            value = (sint32)int64_divide((sint64)value * 4096, 4096 - angle_sin(angle), 0x80053FC0);
    }
    /* Use the canonical square root with the existing shared LZ binding */
    sqrt_value = fixed_sqrt(value, 6);
    const DRIVING_PROFILE *profile = race_driving_profile(car->parameters.gearbox.drive);
    speed = spline_fixed64(profile->speed * (sint64)sqrt_value) + profile->offset;
    car->next_speed = speed;
    if (race_tuning.preset.mode == 1)
        car->next_speed = spline_fixed64((sint64)speed * (sint16)car->speed_adjustment);
    else if (race_tuning.preset.mode == 2)
    {
        car->next_speed = ((sint16)car->speed_adjustment) + car->next_speed;
    }
    if (((sint32)car->next_speed) > (sint32)car->parameters.top_speed)
        car->next_speed = car->parameters.top_speed;
    else if ((sint32)car->next_speed < 22760)
        car->next_speed = 22760;
}

/* GTMAIN.EXE 800548F0 */
void race_ai_segment_bind(VEHICLE_DYNAMICS *car)
{
    const AI_ROUTE *route = course_route(car->route);
    const ROUTE_POINT *rows = route->points;
    sint32 progress = car->progress, count = route->count, index;
    car->route_segment = (uint8)count;
    for (index = 0; index < count; ++index)
    {
        if (progress < (sint32)rows[index].progress)
        {
            car->route_segment = (uint8)index;
            break;
        }
    }
    if (!car->route_segment)
        car->next_speed_mode = 0;
    else
    {
        index = car->route_segment + (uint32)count - 1;
        while (index >= count)
        {
            index -= (uint32)count;
        }
        car->next_speed_mode = (uint8)rows[index].kind;
    }
    race_ai_segment_speed(car);
}

/* GTMAIN.EXE 80053AF0 */
sint32 race_ai_mode_select(uint32 mode)
{
    static const sint8 preference[7][6] = {
        {0, 6,  1,  2,  3,  5 },
        {1, 6,  0,  2,  3,  5 },
        {2, 6,  0,  1,  3,  5 },
        {3, 6,  0,  1,  2,  5 },
        {4, -1, -1, -1, -1, -1},
        {5, 3,  6,  0,  1,  2 },
        {6, 0,  1,  2,  3,  5 },
    };
    if (mode >= 7)
        mode = 0;
    for (uint32 i = 0; i < 6; ++i)
    {
        sint32 candidate = preference[mode][i];
        if (candidate < 0 || course_track.routes[candidate].count)
            return candidate;
    }
    return -1;
}

/* GTMAIN.EXE 8002DB8C */
void race_best_time_set(uint32 time)
{
    if (!race_session.timing.best_split || time < race_session.timing.best_split)
    {
        race_session.timing.best_split = time;
        time_string_format(race_captions.split, time);
        race_session.timing.split_improved = 1;
    }
}

/* GTMAIN.EXE 8002DCA0 */
void race_best_lap_set(uint32 elapsed)
{
    if (!race_session.timing.best_lap || elapsed < race_session.timing.best_lap)
    {
        race_session.timing.best_lap = elapsed;
        time_string_format(race_captions.best, elapsed);
        race_session.timing.lap_improved = 1;
    }
}

/* TODO Resolve independent input decode and mapping adapter limitations */
/* GTMAIN.EXE 800290C8 */
void race_input_poll(void)
{
    pad_poll_ports();
    race_input_update(&driver_pads[0], &race_status.profile.options.controls[0]);
    race_input_update(&driver_pads[1], &race_status.profile.options.controls[1]);
    race_input_update(&playback_pad, &race_status.profile.options.controls[0]);
}

/* GTMAIN.EXE 80029E90 */
void race_demo_input(void)
{
    uint32 action;
    race_session.paused = 1;
    race_camera_tick(&race_session.cameras[0], &driver_pads[0]);
    if ((sint16)race_session.phase == 4)
    {
        if (driver_pads[0].buttons.pressed & 0xFF0F)
            race_session.action = 3;
        return;
    }
    action = race_menu_input();
    if (action == 1)
        license_accept();
    else if (action == 2)
        license_cancel();
}

/* GTMAIN.EXE 8002CF84 */
void race_pause_input(void)
{
    uint32 pad_second, pressed, held_second, held;
    sint32 selected, sound = -1;
    uint32 item;
    race_check_controllers();
    pressed = driver_pads[0].buttons.pressed | ((uint32)race_status.launch.run_mode == 2 ? (uint32)driver_pads[1].buttons.pressed : 0);
    if (pressed & 1)
        race_status.profile.options.hud = (uint8)(race_status.profile.options.hud == 0);
    if (pressed & 8)
    {
        if (race_session.replay == 1)
            race_session.action = 4;
        race_session.paused = (uint8)((sint8)race_session.paused == 0);
        race_sound_effect_default(2);
        return;
    }
    if (!(sint8)race_session.paused)
        return;
    pad_second = driver_pads[1].buttons.pressed;
    held_second = driver_pads[1].buttons.repeated;
    held = driver_pads[0].buttons.pressed | driver_pads[0].buttons.repeated;
    if ((uint32)race_status.launch.run_mode == 2)
        held |= pad_second | held_second;
    selected = pause_menu.selected;
    if ((held & 0x50) == 0x10)
    {
        selected -= 1u;
        sound = 0;
        if (selected == -1)
            selected = pause_menu.count - 1;
    }
    else if ((held & 0x50) == 0x40)
    {
        selected += 1u;
        sound = 0;
        if (selected >= pause_menu.count)
            selected = 0;
    }
    pause_menu.selected = selected;
    item = pause_menu.items[selected];
    if (sound >= 0)
    {
        race_sound_effect_default(sound);
        return;
    }
    if (pressed & 0x6000)
    {
        sound = 4;
        switch (item)
        {
            case 1:
                race_session.paused = 0;
                sound = 2;
                break;
            case 2:
                race_session.action = 5;
                break;
            case 3:
                race_session.action = 4;
                break;
            case 4:
            case 5:
                race_session.action = 1;
                break;
            case 6:
                race_session.action = 7;
                break;
            case 7:
                race_status.profile.options.hud = (uint8)(race_status.profile.options.hud == 0);
                break;
            default:
                break;
        }
    }
    if (sound >= 0)
        race_sound_effect_default(sound);
}

/* GTMAIN.EXE 8002E4C0 */
uint32 race_effects_tick(void)
{
    uint32 group, bit;
    for (group = 0; group < 4; ++group)
    {
        uint32 mask = race_session.wheel_effect_mask[group];
        for (bit = 0; bit < 32; ++bit)
        {
            if (mask >> bit & 1u)
            {
                WHEEL_EFFECT *effect = &race_session.wheel_effects[group][bit];
                effect->y += 1092;
                effect->radius = (uint16)(effect->radius + effect->growth);
                effect->lifetime = (uint16)(effect->lifetime - effect->decay);
                if (effect->lifetime & 0x8000)
                    mask &= ~(1u << bit);
            }
        }
        race_session.wheel_effect_mask[group] = mask;
    }
    return 0;
}

/* GTMAIN.EXE 80020F94 */
void race_cars_tick(void)
{
    RACE_VEHICLE *car = race_session.vehicles;
    sint32 index = 0;
    // keep smoke growth, decay and emission on the original 30 Hz cadence
    uint32 phase = race_session.countdown_seconds ? race_session.countdown_ticks : race_session.elapsed_ticks / 50;
    sint32 effects = race_session.frame_interval != 1 || (!(phase & 1) && !race_is_hifi());
    if (effects)
        race_effects_tick();
    race_physics_tick();
    if (race_session.phase)
        race_rank_list_sort();
    while (index < race_roster.active_count)
    {
        uint32 wheel;
        car_rumble_update(car);
        for (wheel = 0; wheel < 4; ++wheel)
        {
            uint32 strength = car->dynamics.wheels[wheel].effect;
            if (effects && strength >= 128)
            {
                WHEEL_EFFECT *effect = race_effect_alloc();
                if (effect)
                {
                    uint32 y, z;
                    race_effect_init(effect);
                    y = car->wheels[wheel].position[1];
                    z = car->wheels[wheel].position[2];
                    effect->x = car->wheels[wheel].position[0];
                    effect->y = y;
                    effect->z = z;
                    effect->lifetime = (uint16)(strength << 4);
                }
            }
        }
        ++index;
        ++car;
    }
    race_license_result_tick();
    if (race_session.vehicles[0].dynamics.control_delay && (sint8)race_session.solo_trial)
        race_session.action = 5;
}

/* GTMAIN.EXE 8002E214 */
sint32 race_hud_tick(void)
{
    sint32 lap = (sint16)race_session.vehicles[0].dynamics.lap;
    sint32 limit = (sint16)race_session.laps;
    sint32 timer;
    if (lap)
        --lap;
    if (!limit)
        limit = 100;
    if (lap < limit)
    {
        race_time_set(race_session.elapsed_ticks / 3);
        race_lap_time_store(race_session.elapsed_ticks / 3 - race_session.vehicles[0].dynamics.lap_start);
    }
    if (!(sint16)race_session.phase)
    {
        sint32 current = (sint16)race_session.vehicles[0].dynamics.speed;
        if (((sint16)race_session.timing.peak_speed) < current)
            race_session.timing.peak_speed = (uint16)current;
    }
    timer = (sint16)race_session.timing.message_ticks;
    if (timer)
        race_session.timing.message_ticks = (uint16)(timer - 1);
    timer = (sint16)race_session.timing.difference_ticks;
    if (timer)
        race_session.timing.difference_ticks = (uint16)(timer - 1);
    return timer ? timer - 1 : 0;
}

/* GTMAIN.EXE 80030D3C */
void race_pause_blink(void)
{
    if (!race_session.replay)
    {
        if (race_session.assist)
            race_assist_tick();
    }
    else if (race_session.replay == 1)
    {
        uint8 blink = (uint8)(race_session.timing.replay_blink + 1);
        race_session.timing.replay_blink = blink;
        if ((sint8)blink >= 7)
            race_session.timing.replay_blink = (uint8)-3;
    }
}

/* GTMAIN.EXE 80031668 */
sint32 race_sound_callbacks_active(void)
{
    return race_sound_callbacks_apply(race_sound_car_primary, race_sound_car_secondary, race_sound_car_init);
}

/* GTMAIN.EXE 80031710 */
sint32 race_sound_callbacks_stopped(void)
{
    return race_sound_callbacks_apply(race_sound_car_stop, race_sound_car_stop, race_sound_car_stop);
}

/* GTMAIN.EXE 8002D874 */
uint32 race_time_reset(void)
{
    if (!race_session.replay)
        return race_time_set(0xFFFFFFFF);
    else
        return time_string_format(race_captions.total, race_session.timing.total_time);
}

/* GTMAIN.EXE 8002D970 */
uint32 race_lap_history_reset(void)
{
    uint32 mode = race_session.replay, index;
    race_session.timing.peak_speed = 0;
    race_session.timing.lap_count = 0;
    if (!mode)
        for (index = 0; index < 100; ++index)
        {
            race_session.timing.lap_times[index] = 0xFFFFFFFF;
        }
    return mode ? mode : 400;
}

/* GTMAIN.EXE 8002DB48 */
uint32 race_split_reset(void)
{
    if (race_session.replay != 1)
        race_session.timing.split_improved = 0;
    return time_string_format(race_captions.split, race_session.timing.best_split);
}

/* GTMAIN.EXE 8002DC5C */
uint32 race_best_reset(void)
{
    if (race_session.replay != 1)
        race_session.timing.lap_improved = 0;
    return time_string_format(race_captions.best, race_session.timing.best_lap);
}

/* GTMAIN.EXE 8002E1F4 */
void race_timers_reset(void)
{
    race_session.timing.message_ticks = 0;
    race_session.timing.difference_ticks = 0;
}
