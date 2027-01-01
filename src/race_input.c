#include <string.h>

#include "game_state.h"
#include "game_services.h"

PAD_STATE race_menu_pads[2];
RACE_PAD driver_pads[2], playback_pad;

/* GTMAIN.EXE 8007B7B4 */
void input_buttons_reset(PAD_STATE *state)
{
    controller_buttons_clear(state);
}

/* GTMAIN.EXE 8007B7C8 */
uint32 input_buttons_update(PAD_STATE *state, uint32 buttons)
{
    return controller_buttons_update(state, buttons);
}

/* GTMAIN.EXE 8007B7FC */
sint32 input_button_repeat(BUTTON_REPEAT *counter, uint32 held)
{
    return controller_repeat(counter, held);
}

/* GTMAIN.EXE 8007A81C */
uint32 race_input_reset(PAD_STATE *state, uint8 delay, uint8 interval)
{
    return pad_reset(state, delay, interval);
}

/* GTMAIN.EXE 8007A8BC */
sint32 input_decode(PAD_STATE *state, const uint8 *packet)
{
    FUNCTION_MARKER(0x8007A8BC, "GTMAIN.EXE");
    return pad_decode(state, packet, input_buttons_reset, input_buttons_update, input_button_repeat);
}

/* GTMAIN.EXE 8007A6F0 */
sint32 input_connected(uint32 port)
{
    sint32 state = PadGetState(port ^ port & 4 | (port & 4) << 2);
    return state == 0 || state == 2 || state == 6;
}

/* GTMAIN.EXE 8007A7F8 */
uint32 input_rumble(uint32 slot, uint8 small, uint8 large)
{
    if (slot >= 8)
        game_failure("rumble slot", slot);
    PAD_PORT *port = &pad_bus.ports[slot];
    port->small = small;
    port->large = large;
    port->pending = 1;
    return 1;
}

/* GTMAIN.EXE 8007A87C */
/* GTOS.EXE 8003ABDC */
/* GTMENU.EXE 800412DC */
/* GTEND.EXE 80016090 */
/* SCUS_941.94 80013094 */
const uint8 *pad_packet(uint32 slot)
{
    if (slot >= 8)
        game_failure("controller slot", slot);
    const uint8 *packet = pad_bus.snapshot[slot >> 2];
    if ((packet[1] & 0xF0) == 0x80)
        packet += 2 + (slot & 3) * 8;
    return packet;
}

static uint32 controls_special_course_progress(const uint32 position[3])
{
    return race_course_progress(position);
}

static uint32 controls_div(uint32 value, uint32 shift)
{
    return (uint32)((sint32)value / (sint32)(1u << shift));
}

static uint32 controls_fp(uint32 first, uint32 second)
{
    return controls_div(first * second, 12);
}

/* GTMAIN.EXE 80020BDC */
sint32 race_controls_decode(DRIVER_INPUT *controls, RACE_PAD *state, sint32 player, REPLAY_INPUT *stream)
{
    static const sint16 pedal_levels[16] = {0, 273, 546, 819, 1092, 1365, 1638, 1911, 2185, 2458, 2731, 3003, 3277, 3550, 3823, 4096};
    uint32 buttons, flags, result;
    if (race_session.assist)
    {
        buttons = state->held;
        state->steering = (uint8)0;
        state->throttle = (uint8)0;
        state->brake = (uint8)0;
        state->held = (uint16)(buttons & 0xFF00);
    }
    if (player >= 0 && player < 2)
        race_input_record(stream, state);
    else if (player == 2)
        race_input_playback(stream, state);
    buttons = state->held;
    flags = state->flags;
    controls->reverse = (uint8)(buttons >> 4 & 1);
    controls->handbrake = (uint8)(buttons >> 7 & 1);
    controls->shift = (uint8)((buttons >> 5 & 1) - (buttons >> 6 & 1));
    controls->flags = (uint16)flags;
    if (flags & 1)
        result = 0 - ((uint32)(sint8)state->steering << 6);
    else
        result = ((buttons & 1) ? 2 : 0) - ((buttons & 2) ? 2 : 0);
    controls->steering = (uint16)result;
    if (flags & 2)
        result = pedal_levels[state->throttle & 15];
    else
        result = buttons >> 2 & 1;
    controls->throttle = (uint16)result;
    if (flags & 4)
        result = pedal_levels[state->brake & 15];
    else
        result = buttons >> 3 & 1;
    controls->brake = (uint16)result;
    return result;
}

/* GTMAIN.EXE 800654C0 */
uint32 race_controls_apply(VEHICLE_DYNAMICS *car, const DRIVER_INPUT *controls, GEAR_INPUT *output, sint32 index)
{
    uint32 speed = car->forward_speed, rotation = car->slip_angle[0], curve, limit, first, result, target;
    if ((uint32)index >= 2)
        game_failure("driver control index", (uint32)index);
    const uint16 *step = race_tuning.step[index];
    sint32 steering, direction, current, next;
    first = 0;
    if ((sint32)speed > 0)
    {
        first = controls_fp(speed, 461);
        if ((sint32)first > 32767)
            first = 32767;
    }
    curve = race_curve16(&car->parameters.steering, NULL, (sint16)first);
    limit = ((sint16)car->parameters.steering_peak);
    if ((sint16)curve < (sint32)limit)
        limit = curve;
    speed = car->forward_speed;
    if ((sint32)speed <= 34139 || (sint16)rotation >= -((sint16)limit) && (sint16)rotation <= (sint16)limit)
    {
        car->steer_positive = (uint16)curve;
        car->steer_negative = (uint16)(0 - curve);
    }
    else if ((sint16)rotation > 0)
    {
        car->steer_positive = (uint16)rotation;
        first = ((sint16)car->parameters.alignment[1]);
        if ((sint32)first < (sint16)rotation)
            car->steer_positive = (uint16)first;
        car->steer_negative = (uint16)(0 - curve);
    }
    else if ((sint16)rotation < 0)
    {
        car->steer_positive = (uint16)curve;
        car->steer_negative = (uint16)rotation;
        first = -((sint16)car->parameters.alignment[1]);
        if ((sint16)rotation < (sint32)first)
            car->steer_negative = (uint16)first;
    }
    if (controls->flags & 1)
    {
        if (controls->flags & 8)
        {
            steering = (sint16)controls->steering;
            if (steering < 0)
                steering = -steering;
            static const CURVE16 analog = {
                9, {0, 512,  1024, 1536, 2048, 2560, 3072, 3584, 4096},
                 {0, 1720, 2600, 3160, 3510, 3730, 3880, 3980, 4096}
            };
            steering = (sint16)((uint32)race_curve16(&analog, NULL, (sint16)steering));
            if ((sint16)controls->steering < 0)
                steering = -steering;
        }
        else
        {
            steering = (sint16)controls->steering;
            result = controls_fp(steering, steering);
            steering = (sint16)controls->steering < 0 ? (sint32)(0 - result) : (sint32)result;
        }
        if (steering < 0)
            result = controls_fp(((sint16)car->steer_negative), 0u - steering);
        else
            result = controls_fp(((sint16)car->steer_positive), steering);
        car->steering = (uint16)result;
    }
    else
    {
        steering = (sint16)controls->steering;
        target = steering > 0 ? car->steer_positive : (steering < 0 ? car->steer_negative : 0);
        first = controls_fp(((sint16)target) - ((sint16)car->steering), race_tuning.steering_gain);
        result = first - controls_fp(((sint16)car->steering_velocity), race_tuning.steering_damping);
        if (!target)
            result -= controls_fp(((sint16)car->steering), race_tuning.steering_return);
        result *= race_session.physics_step;
        result = car->steering_velocity + controls_div(result, 16);
        car->steering_velocity = (uint16)result;
        current = (sint16)car->steering;
        next = current + controls_div(((sint16)result) * race_session.physics_step, 16);
        direction = (sint16)target;
        if (direction > 0 && next > direction || direction < 0 && next < direction || current < direction && next >= direction || direction < current && next <= direction)
        {
            car->steering = (uint16)target;
            car->steering_velocity = 0;
        }
        else
            car->steering = (uint16)next;
    }
    if (controls->flags & 2)
    {
        if (controls->reverse)
        {
            output->reverse = 1;
            result = 4096;
        }
        else
        {
            output->reverse = 0;
            result = controls->throttle;
        }
        car->throttle = (uint16)result;
        first = ((sint16)car->throttle);
        if (first)
            car->throttle = (uint16)(controls_fp(first, 3584) + 512);
    }
    else
    {
        if ((sint8)controls->reverse && !car->control_delay)
        {
            output->reverse = 1;
            result = car->throttle + step[0];
        }
        else
        {
            output->reverse = 0;
            if (controls->throttle)
                result = car->throttle + step[0];
            else
            {
                result = car->throttle - step[1];
                car->throttle = (uint16)result;
                if ((sint16)result < 0)
                    car->throttle = 0;
                goto throttle_done;
            }
        }
        car->throttle = (uint16)result;
        if ((sint16)result >= 4097)
            car->throttle = 4096;
    }
throttle_done:
    if (controls->flags & 4)
    {
        result = controls->brake;
        car->brake = (uint16)result;
        if ((sint16)result)
            car->brake = (uint16)(controls_div((((sint16)result) * 7u) << 9, 12) + 512);
    }
    else if (controls->brake)
    {
        result = car->brake + step[2];
        car->brake = (uint16)result;
        if ((sint16)result >= 4097)
            car->brake = 4096;
    }
    else
    {
        result = car->brake - step[3];
        car->brake = (uint16)result;
        if ((sint16)result < 0)
            car->brake = 0;
    }
    if (car->control_delay)
        output->shift = (sint8)0;
    else
        output->shift = controls->shift;
    if (controls->handbrake)
    {
        result = car->handbrake + step[4];
        car->handbrake = (uint16)result;
        if ((sint16)result >= 4097)
            car->handbrake = 4096;
    }
    else
    {
        result = car->handbrake - step[5];
        car->handbrake = (uint16)result;
        if ((sint16)result < 0)
            car->handbrake = 0;
    }
    result = car->countdown;
    if (result)
    {
        output->clutch = 0;
        return result;
    }
    if (car->control_delay)
    {
        output->clutch = 0;
        return 7;
    }
    if (car->behavior == 7)
    {
        output->clutch = 0;
        return 1;
    }
    if (car->parameters.gearbox.rear_drive == 1 && (sint16)car->handbrake == 4096)
    {
        output->clutch = 0;
        return 4096;
    }
    if (car->shift_mode)
    {
        output->clutch = 1;
        result = car->parameters.engine.idle;
        result = ((sint16)car->rpm) < (sint32)result;
        if (result)
            output->clutch = 0;
        return result;
    }
    output->clutch = 0;
    if ((sint16)car->brake == 4096)
        return 4096;
    if (car->parameters.gearbox.launch_rpm < ((sint16)car->rpm) || car->forward_speed + 11380 >= 0x58E9)
        output->clutch = 1;
    return 1;
}

/* GTMAIN.EXE 80065C6C */
void race_controls_drive(VEHICLE_DYNAMICS *car, const DRIVER_INPUT *controls, sint32 index)
{
    uint32 brake, second_brake;
    race_controls_apply(car, controls, &race_session.gears[index], index);
    brake = car->brake;
    second_brake = car->brake;
    car->drive_throttle = car->throttle;
    car->front_brake = (uint16)brake;
    car->rear_brake = (uint16)second_brake;
    if (race_tuning.settings.drivers[index].brake_assist)
        race_brake_assist(car);
    if (!car->gear || race_tuning.settings.drivers[index].throttle_assist)
        race_throttle_assist(car);
}

/* GTMAIN.EXE 80056D04 */
void race_controls_ai(VEHICLE_DYNAMICS *car, sint32 index)
{
    GEAR_INPUT *output = &race_session.gears[index];
    car->shift_delay = 0;
    output->reverse = 0;
    output->shift = car->gear;
    if (car->countdown)
    {
        output->clutch = 0;
        race_controls_launch(car, index, ((sint16)race_session.countdown_ticks) - race_session.tick_rate);
        car->handbrake = 0;
        return;
    }
    if (car->control_delay)
    {
        output->clutch = 0;
        race_controls_launch(car, index, car->control_delay);
        car->handbrake = 0;
        return;
    }
    if (car->behavior == 7)
        output->clutch = 0;
    else
    {
        if (car->shift_mode)
        {
            output->clutch = 1;
            if ((sint16)car->rpm < car->parameters.engine.idle)
                output->clutch = 0;
        }
        else
        {
            sint32 limit;
            output->clutch = 0;
            limit = controls_div(3 * car->parameters.gearbox.shift_rpm[0], 2);
            if (limit < (sint16)car->rpm)
                output->clutch = 1;
        }
        race_controls_ai_update(car, index);
    }
    car->handbrake = 0;
}

/* GTMAIN.EXE 80052094 */
uint32 race_controls_hud(VEHICLE_DYNAMICS *car, const DRIVER_INPUT *controls)
{
    sint32 level;
    uint32 value;
    car->pedal_display = 0;
    if (controls->flags & 2)
    {
        value = (uint32)controls->throttle << 16;
        level = (sint32)value >> 24;
        if (value)
        {
            if (level >= 16)
                level = 15;
            car->pedal_display = (uint8)(car->pedal_display | level);
        }
    }
    else if (controls->throttle)
        car->pedal_display = 15;
    if (controls->flags & 4)
    {
        value = (uint32)controls->brake << 16;
        if (!value)
            return 0;
        level = (sint32)value >> 24;
        if (level >= 16)
            level = 15;
        value = car->pedal_display | (uint32)level << 4;
    }
    else
    {
        if (!((uint32)(sint16)controls->brake))
            return 0;
        value = car->pedal_display | 0xF0;
    }
    car->pedal_display = (uint8)value;
    return value;
}

/* GTMAIN.EXE 80052164 */
uint32 race_controls_hud_ai(VEHICLE_DYNAMICS *car)
{
    sint32 throttle = (sint16)car->throttle;
    uint32 result;
    car->pedal_display = 0;
    if (throttle)
        car->pedal_display = 15;
    result = ((sint16)car->brake);
    if (result)
    {
        result = car->pedal_display | 0xF0;
        car->pedal_display = (uint8)result;
    }
    return result;
}

static sint32 controls_curve_divide(uint32 scaled, uint32 divisor, uint32 link)
{
    return (sint32)int64_divide((sint64)(sint32)scaled * 4096, ((sint32)divisor), link);
}

/* GTMAIN.EXE 80058C34 */
sint32 race_curve32(const CURVE32 *curve, sint32 value)
{
    if (!curve->count || curve->count > 16)
        game_failure("curve32 samples", curve->count);
    uint32 lower = 0, upper = curve->count - 1;
    const uint32 *xs = curve->x, *ys = curve->y;
    if ((sint32)xs[0] >= value)
        return ys[0];
    if (value >= (sint32)xs[upper])
        return ys[upper];
    while (upper - lower >= 4)
    {
        uint32 middle = (upper + lower) >> 1;
        if (value < (sint32)xs[middle])
            upper = middle;
        else
        {
            if ((uint32)value == xs[middle])
                return ys[middle];
            lower = middle;
        }
    }
    if (lower == upper)
        return ys[lower];
    while (lower < upper && value >= (sint32)xs[lower])
    {
        ++lower;
    }
    uint32 x0 = xs[lower - 1];
    uint32 x1 = xs[lower];
    sint32 y0 = ys[lower - 1];
    sint32 y1 = ys[lower];
    if ((uint32)value == x0)
        return y0;
    uint32 scaled = (uint32)((sint64)(sint32)(value - x0) * y1 / 4096);
    scaled += (uint32)((sint64)(sint32)(x1 - value) * y0 / 4096);
    return controls_curve_divide(scaled, x1 - x0, 0x80058F60);
}

/* GTMAIN.EXE 8005F000 */
sint32 race_basis_set(VEHICLE_POSE *pose, sint32 first_angle, sint32 second_angle, sint32 third_angle)
{
    uint32 sb = angle_sin(second_angle), cc = angle_cos(third_angle);
    uint32 sa = angle_sin(first_angle), ca = angle_cos(first_angle);
    uint32 cb = angle_cos(second_angle), sc = angle_sin(third_angle);
    uint32 mixed_c = controls_fp(cc, sb), mixed_s = controls_fp(sc, sb), result;
    pose->lateral[0] = (uint16)controls_fp(cc, cb);
    pose->lateral[1] = (uint16)controls_fp(sc, cb);
    pose->lateral[2] = (uint16)(0 - sb);
    result = controls_fp(mixed_c, sa) - controls_fp(sc, ca);
    pose->forward[0] = (uint16)result;
    result = controls_fp(mixed_s, sa) + controls_fp(cc, ca);
    pose->forward[1] = (uint16)result;
    pose->forward[2] = (uint16)controls_fp(cb, sa);
    result = controls_fp(mixed_c, ca) + controls_fp(sc, sa);
    pose->up[0] = (uint16)result;
    result = controls_fp(mixed_s, ca) - controls_fp(cc, sa);
    pose->up[1] = (uint16)result;
    result = controls_fp(cb, ca);
    pose->up[2] = (uint16)result;
    return result;
}

/* GTMAIN.EXE 8005F1CC */
sint32 race_angle_wrap(sint32 angle)
{
    while (angle < -2048)
    {
        angle += 4096u;
    }
    while (angle >= 2048)
    {
        angle -= 4096u;
    }
    return angle;
}

/* GTMAIN.EXE 8005F208 */
sint32 race_angle_delta(sint32 first, sint32 second)
{
    sint32 a = race_angle_wrap(first);
    sint32 b = race_angle_wrap(second);
    sint32 difference = a - (uint32)b;
    if (difference >= 2048)
        return difference - 4096u;
    if (difference < -2048)
        return difference + 4096u;
    return difference;
}

/* GTMAIN.EXE 8005F53C */
uint32 race_wheel_pose(VEHICLE_DYNAMICS *car)
{
    uint32 a = controls_fp(((sint16)car->body.forward[2]), ((sint16)car->parameters.front_distance));
    uint32 b = controls_fp(((sint16)car->body.forward[2]), ((sint16)car->parameters.rear_distance));
    uint32 c = controls_fp(((sint16)car->body.lateral[2]), ((sint16)car->parameters.half_track[0]));
    uint32 d = controls_fp(((sint16)car->body.lateral[2]), ((sint16)car->parameters.half_track[1]));
    uint32 e = ((sint16)car->body.forward[0]) * ((sint16)car->parameters.front_distance), f, g, h, i, j, k, l;
    car->wheels[0].offset[2] = (uint16)(a - c);
    car->wheels[1].offset[2] = (uint16)(c + a);
    car->wheels[2].offset[2] = (uint16)(0 - d - b);
    car->wheels[3].offset[2] = (uint16)(d - b);
    e = controls_div(e, 12);
    f = controls_fp(((sint16)car->body.forward[1]), ((sint16)car->parameters.front_distance));
    g = controls_fp(((sint16)car->body.forward[0]), ((sint16)car->parameters.rear_distance));
    h = controls_fp(((sint16)car->body.forward[1]), ((sint16)car->parameters.rear_distance));
    i = controls_fp(((sint16)car->body.lateral[0]), ((sint16)car->parameters.half_track[0]));
    j = controls_fp(((sint16)car->body.lateral[1]), ((sint16)car->parameters.half_track[0]));
    k = controls_fp(((sint16)car->body.lateral[0]), ((sint16)car->parameters.half_track[1]));
    l = controls_fp(((sint16)car->body.lateral[1]), ((sint16)car->parameters.half_track[1]));
    car->wheels[0].offset[0] = (uint16)(e - i);
    car->wheels[0].offset[1] = (uint16)(f - j);
    car->wheels[1].offset[0] = (uint16)(i + e);
    car->wheels[1].offset[1] = (uint16)(j + f);
    car->wheels[2].offset[0] = (uint16)(0 - k - g);
    car->wheels[2].offset[1] = (uint16)(0 - l - h);
    car->wheels[3].offset[0] = (uint16)(k - g);
    car->wheels[3].offset[1] = (uint16)(l - h);
    return k - g;
}

/* GTMAIN.EXE 8005C3A4 */
void race_suspension_prepare(RACE_VEHICLE *cars, sint32 count)
{
    sint32 index;
    for (index = 0; index < count; ++index)
    {
        race_suspension_car_prepare(&cars[index].dynamics);
    }
}

/* GTMAIN.EXE 8005C5E8 */
void race_suspension_update(RACE_VEHICLE *cars, sint32 count)
{
    sint32 index;
    for (index = 0; index < count; ++index)
    {
        race_suspension_car_update(&cars[index].dynamics);
    }
}

/* GTMAIN.EXE 80065D34 */
void race_velocity_publish(RACE_VEHICLE *cars, sint32 count, CAR_MOTION motions[6])
{
    sint32 index;
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 step = car->dynamics.time_step, value;
        race_session.physics_step = step;
        value = car->dynamics.velocity[0] * step;
        motions[index].translation[0] = controls_div(value, 16);
        value = car->dynamics.velocity[1] * race_session.physics_step;
        motions[index].translation[1] = controls_div(value, 16);
        value = car->dynamics.velocity[2] * race_session.physics_step;
        motions[index].translation[2] = controls_div(value, 16);
        value = car->dynamics.yaw_velocity * race_session.physics_step;
        motions[index].yaw = controls_div(value, 16);
    }
}

/* GTMAIN.EXE 80057BF8 */
uint32 race_lap_car_tick(VEHICLE_DYNAMICS *car, sint32 rank)
{
    sint32 previous = car->progress;
    uint32 current;
    uint32 sum;
    if ((uint32)race_status.launch.run_mode == 4 && race_objective.mode == 4)
        current = controls_special_course_progress(car->body.position);
    else
    {
        const uint32 position[3] = {car->body.position[0] << 4, car->body.position[2] << 4, car->body.position[1] << 4};
        current = course_progress(car->segment, position);
    }
    car->progress = current;
    sint32 paused = (sint16)race_session.countdown_seconds;
    if (paused)
        return paused;
    if (((uint32)race_lap_crossing(car, previous, rank)) == 1)
    {
        sint32 component = car->forward_speed;
        car->lap_flags = (uint8)(car->lap_flags | 1);
        sum = (uint32)((sint64)component * component / 4096);
        sum += (uint32)((sint64)(sint32)car->lateral_speed * (sint32)car->lateral_speed / 4096);
        if ((sint32)sum > 7904)
        {
            if (!car->collision_flags)
                race_control_latch(car, 1, 0);
        }
        else if ((sint32)sum < 2845)
            race_control_latch(car, 0, 0);
    }
    else
    {
        car->lap_flags = (uint8)(car->lap_flags & 254);
        race_control_latch(car, 0, 0);
    }
    return race_course_events(car, car->progress, previous);
}

/* GTMAIN.EXE 8002E0B8 */
uint32 race_lap_difference_show(sint32 car_index, sint32 difference)
{
    if ((uint32)car_index >= ROSTER_CAPACITY)
        game_failure("lap difference car", (uint32)car_index);
    sint32 type = race_session.standings[car_index].player;
    uint32 prefix = 43, value = difference, first, tick;
    if (type >= 4 || type <= 0)
        return type < 4;
    if (!value)
        prefix = 32;
    else if ((sint32)value < 0)
    {
        prefix = 45;
        value = 0 - value;
    }
    if (car_index && prefix == 43)
        prefix = 45;
    char *text = race_captions.difference;
    char elapsed[16];
    if (value)
        time_string_format(elapsed, value);
    else
        memcpy(elapsed, "0:00:00", 8);
    first = 0;
    while (elapsed[first] == ' ')
    {
        ++first;
    }
    memcpy(text + 1, elapsed + first, strlen(elapsed + first) + 1);
    tick = race_session.tick_rate;
    text[0] = (char)prefix;
    race_session.timing.difference_ticks = (uint16)(3 * tick);
    return 3 * tick;
}

static uint32 cq_mul(sint32 a, sint32 b)
{
    return (uint32)((sint64)a * b / 4096);
}

static uint32 cq_abs(uint32 a)
{
    return (sint32)a < 0 ? 0 - a : a;
}

static void cq_angle_wrap(VEHICLE_DYNAMICS *car)
{
    if ((sint16)car->yaw >= 4096)
        car->yaw = (uint16)(car->yaw - 4096);
    if ((sint16)car->yaw < -4095)
        car->yaw = (uint16)(car->yaw + 4096);
}

/* GTMAIN.EXE 80066D9C */
uint32 race_controls_query(VEHICLE_DYNAMICS *car, const CAR_MOTION *motion, uint32 *output, sint32 mode)
{
    uint32 fraction, flags = 0, contact = 0, i;
    car->body.position[0] += motion->translation[0];
    car->body.position[1] += motion->translation[1];
    uint32 angle = car->yaw;
    car->body.position[2] += motion->translation[2];
    car->yaw = (uint16)(angle + (uint16)motion->yaw);
    cq_angle_wrap(car);
    if (mode != 1)
        car->bounds_index = (uint8)(1 - car->bounds_index);
    race_vehicle_bounds_update(car);
    if ((sint8)car->mode != 4 && !(sint16)race_session.countdown_seconds)
        contact = race_contact_query(car, &fraction, &flags);
    if (!contact)
    {
        *output = 0;
        return 0;
    }
    car->contact_flags = (uint8)flags;
    if (mode >= 0 && mode < 3)
    {
        if (!mode)
            car->contact_impulse = 0;
        race_contact_response(car);
    }
    fraction = 4096 - fraction;
    *output = fraction;
    for (i = 0; i < 3; ++i)
    {
        uint32 value = cq_mul(motion->translation[i], fraction);
        car->body.position[i] -= value;
    }
    car->yaw = (uint16)(car->yaw - (sint32)(motion->yaw * fraction) / 4096);
    cq_angle_wrap(car);
    uint32 s = (sint16)car->contact_normal[0] >> 4;
    car->body.position[0] -= (sint16)car->contact_normal[1] >> 4;
    car->body.position[1] += s;
    if (mode)
        race_vehicle_bounds_update(car);
    return contact;
}

/* GTMAIN.EXE 80067094 */
uint32 race_controls_commit(VEHICLE_DYNAMICS *car, CAR_MOTION *motion, uint32 output, sint32 mode)
{
    uint32 first = car->velocity[0];
    sint32 s = (sint16)car->contact_normal[0];
    uint32 second = car->velocity[1];
    sint32 c = (sint16)car->contact_normal[1];
    sint32 projection = cq_mul(first, s) + cq_mul(second, c);
    car->velocity[0] = cq_mul(projection, s);
    uint32 projected_second = cq_mul(projection, c);
    car->velocity[1] = projected_second;
    if (((sint32)car->velocity[2]) >= 4097)
    {
        uint32 a = cq_abs(first);
        uint32 b = cq_abs(second);
        sint32 minimum = a;
        if ((sint32)b < minimum)
            minimum = b;
        sint32 approximate = a + b - (minimum >> 1);
        if (approximate > 0)
        {
            sint32 ratio = (uint32)int64_divide((sint64)projection * 4096, approximate, 0x80067204);
            car->velocity[2] = cq_mul(car->velocity[2], ratio);
        }
    }
    if (mode == 1)
        return 1;
    uint32 a = cq_abs(first - car->velocity[0]);
    uint32 b = cq_abs(second - car->velocity[1]);
    sint32 minimum = a;
    if ((sint32)b < minimum)
        minimum = b;
    car->impact = (uint16)((sint32)((a + b - (minimum >> 1)) * 41) / 4096);
    race_session.physics_step = car->time_step;
    race_controls_impulse(car, motion, output);
    uint32 discarded_output;
    return race_controls_query(car, motion, &discarded_output, 1);
}

PAD_BUS pad_bus;

void pad_init(void)
{
    pad_bus = (PAD_BUS){0};
    if (!InitPADNative(pad_bus.live[0], 64, pad_bus.live[1], 64) || !StartPAD())
        game_failure("race controller initialization", 0x80080804);
}
