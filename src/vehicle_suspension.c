#include "game_state.h"
#include "game_services.h"

static sint32 suspension_div(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        arithmetic_failure(7);
    if (denominator == -1 && numerator == 0x80000000)
        arithmetic_failure(6);
    return (sint32)numerator / denominator;
}

static uint32 suspension_fp(uint32 a, uint32 b)
{
    return (sint32)(a * b) / 4096;
}

/* GTMAIN.EXE 80067D48 */
sint32 race_curve16(const CURVE16 *curve, const uint16 *values, sint32 value)
{
    uint16 count = curve->count;
    if (!count || count > 12)
        game_failure("curve16 samples", count);
    uint16 low = 0, high = count - 1;
    const uint16 *xs = curve->x, *ys = values ? values : curve->y;
    value = (sint16)value;
    if ((sint16)xs[0] >= value)
        return (sint16)ys[0];
    if (value >= (sint16)xs[high])
        return (sint16)ys[high];
    while (high - low >= 4)
    {
        uint16 mid = (uint16)(((uint32)high + low) >> 1);
        sint32 at = (sint16)xs[mid];
        if (value >= at)
        {
            if (value == at)
                return (sint16)ys[mid];
            low = mid;
        }
        else
            high = mid;
    }
    if (low == high)
        return (sint16)ys[low];
    uint16 index = low;
    while (index < high && value >= (sint16)xs[index])
    {
        ++index;
    }
    sint32 x0 = (sint16)xs[index - 1], x1 = (sint16)xs[index];
    sint32 y0 = (sint16)ys[index - 1];
    if (value == x0)
        return y0;
    uint32 numerator = (suspension_fp((uint32)(value - x0), ((sint16)ys[index])) + suspension_fp((uint32)(x1 - value), y0)) << 12;
    return (sint16)suspension_div(numerator, x1 - x0);
}

/* GTMAIN.EXE 8005C0C0 */
uint32 race_suspension_car_prepare(VEHICLE_DYNAMICS *car)
{
    uint32 force[4], rate[4], enabled, i;
    sint32 delta = (sint16)car->tilt[1] - (sint16)car->road_roll, value;
    value = (sint16)car->parameters.camber[0] - delta;
    rate[0] = (value < 0 ? -value : value);
    value = (sint16)car->parameters.camber[0] + delta;
    rate[1] = (value < 0 ? -value : value);
    value = (sint16)car->parameters.camber[1] - delta;
    rate[2] = (value < 0 ? -value : value);
    value = (sint16)car->parameters.camber[1] + delta;
    rate[3] = (value < 0 ? -value : value);
    for (i = 0; i < 4; ++i)
    {
        rate[i] = (uint32)(sint16)race_curve16(&car->parameters.damping[i / 2], NULL, (sint16)rate[i]);
    }
    force[0] = car->wheels[0].load;
    enabled = tire_wear.maximum;
    force[1] = car->wheels[1].load;
    force[2] = car->wheels[2].load;
    force[3] = car->wheels[3].load;
    if (enabled && !(car->lap_flags & 16))
        for (i = 0; i < 4; ++i)
        {
            force[i] = suspension_fp(((sint16)car->wheels[i].grip_scale), force[i]);
        }
    for (i = 0; i < 4; ++i)
    {
        car->wheels[i].lateral_load = force[i];
    }
    for (i = 0; i < 4; ++i)
    {
        force[i] = race_curve32(&car->parameters.response[i / 2], force[i]);
    }
    for (i = 0; i < 4; ++i)
    {
        force[i] = suspension_fp(force[i], rate[i]);
    }
    for (i = 0; i < 4; ++i)
    {
        car->wheels[i].grip = suspension_fp(race_tuning.surfaces[car->wheels[i].material].grip, force[i]);
    }
    return 64;
}

/* GTMAIN.EXE 8005C514 */
void race_suspension_car_update(VEHICLE_DYNAMICS *car)
{
    uint32 coefficient = suspension_fp(car->yaw_velocity, 25736);
    uint32 result;
    sint32 first;
    sint32 second;
    car->axle_lateral[0] = car->lateral_speed - suspension_fp(coefficient, ((sint16)car->parameters.front_distance));
    result = suspension_fp(coefficient, ((sint16)car->parameters.rear_distance));
    first = car->axle_speed[0];
    car->axle_lateral[1] = result + car->lateral_speed;
    result = race_suspension_angle(&car->slip_scale[0], first, car->axle_lateral[0]);
    first = car->axle_speed[1];
    second = car->axle_lateral[1];
    car->slip_angle[0] = (uint16)result;
    result = race_suspension_angle(&car->slip_scale[1], first, second);
    car->slip_angle[1] = (uint16)result;
}

/* GTMAIN.EXE 8002D424 */
void race_input_playback(REPLAY_INPUT *stream, RACE_PAD *state)
{
    uint32 count, cursor, duration, axes, buttons, flags, steer, header, old_buttons;
    if (!stream)
        return;
    count = stream->remaining - 1;
    if (stream->stopped)
        return;
    stream->remaining = count;
    if (!count)
    {
        stream->stopped = 1;
        stream->duration = 0;
        return;
    }
    flags = stream->flags;
    buttons = stream->buttons;
    steer = stream->steering;
    axes = stream->pedals;
    duration = stream->duration - 1;
    if ((sint32)stream->duration <= 0)
    {
        cursor = stream->cursor;
        if (cursor >= sizeof(stream->data))
        {
            game_failure("replay header", cursor);
        }
        header = stream->data[cursor++];
        stream->header = (uint8)header;
        uint32 fields = !!(header & 8) + !!(header & 16) + !!(header & 32) + !!(header & 64);
        if (cursor + fields + !!(header & 128u) > sizeof(stream->data))
        {
            game_failure("replay fields", cursor);
        }
        if (header & 8)
        {
            flags = stream->data[cursor++];
            stream->flags = (uint8)flags;
        }
        if (header & 16)
        {
            buttons = stream->data[cursor++];
            stream->buttons = (uint8)buttons;
        }
        if (header & 32)
        {
            steer = stream->data[cursor++];
            stream->steering = (uint8)steer;
        }
        if (header & 64)
        {
            axes = stream->data[cursor++];
            stream->pedals = (uint8)axes;
        }
        duration = 0;
        if (header & 128)
        {
            duration = stream->data[cursor++];
            if (duration & 128)
            {
                uint32 extra = (duration & 64) ? ((duration & 32) ? 3 : 2) : 1;
                if (cursor + extra > sizeof(stream->data))
                {
                    game_failure("replay duration", cursor);
                }
                duration = (duration & 127) << 8 | stream->data[cursor++];
                if (duration & 0x4000)
                {
                    duration = (duration & 0x3FFF) << 8 | stream->data[cursor++];
                    if (duration & 0x200000)
                        duration = (duration & 0x1FFFFF) << 8 | stream->data[cursor++];
                }
            }
            duration <<= 3;
        }
        duration |= header & 7;
        stream->cursor = (uint16)cursor;
    }
    stream->duration = duration;
    state->throttle = (uint8)(axes & 15);
    old_buttons = state->held;
    state->flags = (uint8)flags;
    state->steering = (uint8)steer;
    state->brake = (uint8)(axes >> 4);
    state->held = (uint16)(old_buttons & 0xFF00 | buttons);
}

/* GTMAIN.EXE 80055780 */
sint32 race_brake_assist(VEHICLE_DYNAMICS *car)
{
    uint32 axle, wheel;
    sint32 maximum, coefficient, value = 0;
    for (axle = 0; axle < 2; ++axle)
    {
        uint16 *brake = axle ? &car->rear_brake : &car->front_brake;
        if (!*brake)
            continue;
        maximum = -4096;
        for (wheel = 2 * axle; wheel < 2 * axle + 2; ++wheel)
        {
            if (car->wheels[wheel].active)
            {
                value = (sint16)car->wheels[wheel].slip;
                if (value > maximum)
                    maximum = value;
            }
        }
        coefficient = race_tuning.brake_limit[axle] - suspension_fp((uint32)(maximum - (sint16)car->parameters.traction[axle].brake_peak), car->parameters.brake_assist[axle]);
        if (coefficient < 0)
            coefficient = 0;
        if (coefficient > 4096)
            coefficient = 4096;
        value = suspension_fp(coefficient, (uint32)(sint16)*brake);
        *brake = (uint16)value;
        if (!axle)
            value = 0;
    }
    return value;
}

/* GTMAIN.EXE 80055A64 */
uint32 race_controls_launch(VEHICLE_DYNAMICS *car, sint32 index, sint32 time)
{
    uint32 value;
    race_session.gears[index].clutch = 0;
    if (time > (sint32)race_session.tick_rate)
    {
        if (car->launch_throttle)
        {
            if ((sint16)car->rpm >= (car->parameters.engine.cutoff + car->parameters.gearbox.shift_rpm[0]) >> 1)
                car->launch_throttle = 0;
        }
        else if ((sint16)car->rpm < (sint32)(2u * car->parameters.gearbox.shift_rpm[0] - car->parameters.engine.cutoff))
            car->launch_throttle = 1;
        car->throttle = (uint16)(car->launch_throttle ? 4096 : 0);
    }
    else
    {
        car->throttle = (uint16)(2560u - suspension_div((uint32)((sint16)car->rpm - car->parameters.gearbox.shift_rpm[0]) << 13, car->parameters.engine.cutoff));
        if ((sint16)car->throttle < 0)
            car->throttle = 0;
        else if ((sint16)car->throttle > 4096)
            car->throttle = 4096;
    }
    value = car->throttle;
    car->brake = 0;
    car->rear_brake = 0;
    car->front_brake = 0;
    car->steering = 0;
    car->drive_throttle = (uint16)value;
    return value;
}

/* GTMAIN.EXE 80055928 */
sint32 race_throttle_assist(VEHICLE_DYNAMICS *car)
{
    uint32 wheel;
    sint32 minimum = 4096, value, front, rear, coefficient;
    if (car->shift_mode != 1)
        return 4;
    if ((uint32)car->parameters.gearbox.drive == 4)
        return 2;
    if ((uint32)car->parameters.gearbox.drive == 2 || (uint32)car->parameters.gearbox.drive == 3)
        return 3;
    value = car->parameters.gearbox.shift_rpm[0] >> 1;
    if ((sint16)car->rpm < value)
        return value;
    if (!(sint16)car->drive_throttle)
        return 0;
    for (wheel = 0; wheel < 4; ++wheel)
    {
        if (car->wheels[wheel].active)
        {
            value = (sint16)car->wheels[wheel].slip;
            if (value < minimum)
                minimum = value;
        }
    }
    front = (sint16)car->parameters.traction[0].drive_peak;
    rear = (sint16)car->parameters.traction[1].drive_peak;
    if (rear < front)
        front = rear;
    coefficient = suspension_fp((uint32)(minimum - front), race_tuning.throttle_gain) + race_tuning.throttle_base;
    if (coefficient < 0)
        coefficient = 0;
    if (coefficient > 4096)
        coefficient = 4096;
    value = suspension_fp(coefficient, ((sint16)car->drive_throttle));
    car->drive_throttle = (uint16)value;
    return value;
}

static uint32 suspension_lap_ratio(uint32 difference, uint32 span)
{
    return suspension_div(difference * (race_session.frame_interval == 1 ? 50 : 100), span);
}

/* GTMAIN.EXE 800576D4 */
sint32 race_lap_crossing(VEHICLE_DYNAMICS *car, sint32 previous, sint32 rank)
{
    sint32 length;
    sint32 lap = 0;
    sint32 current;
    sint32 target;
    uint32 time;
    uint32 index, ratio, tick, elapsed, old, flags;
    if (race_status.launch.run_mode == 4 && race_objective.mode == 4)
        length = 0x7C0000;
    else
        length = course_track.length;
    if (car->lap)
        lap = (sint16)car->lap - 1;
    current = car->progress;
    if (current < previous)
    {
        if ((sint32)(length / 2 + car->progress) >= previous)
            return 1;
        flags = car->lap_flags;
        if (flags & 2)
        {
            sint32 actual_lap = (sint16)car->lap;
            car->lap_flags = (uint8)(flags & ~2);
            if (!actual_lap)
                car->lap = 1;
            return 0;
        }
        if (!car->lap)
        {
            car->lap = 1;
            return 0;
        }
        ratio = suspension_lap_ratio(length - (uint32)previous, length - (uint32)previous + car->progress);
        if (!car->finished)
        {
            old = car->lap_start;
            time = (sint32)(ratio + race_session.elapsed_ticks) / 3;
            car->lap_start = time;
            elapsed = time - old;
            if (race_tuning.settings.report_laps)
                race_lap_report(lap, car->sector, time, rank);
            if (race_tuning.settings.record_laps)
                race_lap_record(rank, (sint16)car->lap, time, elapsed);
            if (race_status.launch.run_mode == 4)
            {
                race_objective_mode3_time(elapsed);
                race_objective_mode4_time(((sint16)car->lap), time);
            }
        }
        old = car->lap;
        car->sector = 0;
        car->lap = (uint16)(old + 1);
        if ((sint16)(old + 1) >= 10001)
            car->lap = 10000;
        return 0;
    }
    if ((sint32)(previous + (uint32)(length / 2)) < current)
    {
        car->lap_flags = (uint8)(car->lap_flags | 2);
        return 1;
    }
    if (race_tuning.settings.split_times)
    {
        static const sint16 split_markers[5] = {50, 100, 200, 400, 1000};
        index = car->split_index;
        if (index < 5)
        {
            target = (uint32)split_markers[index] << 16;
            if (!(car->lap_flags & 2) && previous < target && (current = car->progress) >= target)
            {
                ratio = suspension_lap_ratio(target - (uint32)previous, current - (uint32)previous);
                race_split_record(rank, car->split_index, (ratio + race_session.elapsed_ticks) / 3 - car->lap_start);
                car->split_index = (uint8)(car->split_index + 1);
            }
        }
    }
    index = car->sector;
    if (index >= 8)
        game_failure("checkpoint index", index);
    flags = car->lap_flags;
    target = course_track.checkpoints[index];
    if (!(flags & 2) && previous < target && (current = car->progress) >= target)
    {
        if (!car->finished)
        {
            ratio = suspension_lap_ratio(target - (uint32)previous, current - (uint32)previous);
            tick = ratio + race_session.elapsed_ticks;
            elapsed = tick / 3 - car->lap_start;
            if (race_tuning.settings.report_laps)
                race_lap_report(lap, car->sector, (sint32)tick / 3, rank);
            if (race_status.launch.run_mode == 4)
                race_objective_mode2_time(elapsed);
        }
        car->sector = (uint8)(car->sector + 1);
    }
    return 0;
}

/* GTMAIN.EXE 80065C44 */
void race_control_latch(VEHICLE_DYNAMICS *car, uint8 value, uint32 hold)
{
    if (hold || !car->event_ticks)
    {
        car->event = value;
        car->event_ticks = (uint8)hold;
    }
}

/* GTMAIN.EXE 8002D6D4 */
void race_input_record(REPLAY_INPUT *stream, RACE_PAD *state)
{
    uint32 flags, buttons, steer, axes, low, high, changed = 120;
    sint32 duration;
    if (!stream)
        return;
    if (stream->stopped)
        return;
    stream->frames += 1;
    if (state->connected)
    {
        flags = state->flags;
        buttons = (uint8)state->held;
        steer = state->steering;
        low = state->throttle & 15;
        high = state->brake & 15;
    }
    else
        flags = buttons = steer = low = high = 0;
    duration = stream->duration;
    axes = low | high << 4;
    if (duration >= 0)
    {
        changed = flags != stream->flags ? 8 : 0;
        if (buttons != stream->buttons)
            changed |= 16;
        if (steer != stream->steering)
            changed |= 32;
        if (axes != stream->pedals)
            changed |= 64;
        if (!(changed & 120))
        {
            stream->duration = duration + 1u;
            return;
        }
        race_input_record_flush(stream);
    }
    stream->header = (uint8)changed;
    stream->flags = (uint8)flags;
    stream->buttons = (uint8)buttons;
    stream->steering = (uint8)steer;
    stream->pedals = (uint8)axes;
    stream->duration = 0;
}

static sint32 suspension_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

static sint32 suspension_sub(sint32 a, sint32 b)
{
    return a - (uint32)b;
}

static sint32 suspension_neg(sint32 a)
{
    return 0u - a;
}

static sint32 suspension_low(sint32 a, sint32 b)
{
    return (sint32)(a * (uint32)b) / 4096;
}

static sint32 suspension_wide(sint32 a, sint32 b)
{
    return (sint32)((sint64)a * b / 4096);
}

static sint32 suspension_time(sint32 a)
{
    return (sint32)(a * race_session.physics_step) / 65536;
}

static uint32 suspension_half(sint32 a)
{
    return (a + ((uint32)a >> 31)) >> 1;
}

static uint32 suspension_route(uint32 key, sint32 *mode)
{
    return race_route_fraction(key, mode);
}

static uint32 suspension_route_apply(VEHICLE_DYNAMICS *car, uint32 route)
{
    return race_route_pose_apply(car, route);
}

typedef struct
{
    sint32 fraction;
    uint32 inactive_count;
    sint32 heights[4], spring[4], damping[4];
} SUSPENSION_STEP;

static void suspension_heights(VEHICLE_DYNAMICS *car, SUSPENSION_STEP *step, sint32 fraction, sint32 thresholds[4])
{
    uint32 wheel;
    sint32 first, second, height = car->body.position[2];
    for (wheel = 0; wheel < 4; ++wheel)
    {
        WHEEL_STATE *contact = &car->wheels[wheel];
        first = (sint16)contact->offset[2];
        second = contact->height;
        first = suspension_sub(suspension_add(height, first), second);
        first = suspension_sub(first, ((sint16)contact->slope_response));
        first = suspension_add(suspension_low(first, fraction), thresholds[wheel]);
        step->heights[wheel] = first;
    }
}

static uint32 suspension_mask(const SUSPENSION_STEP *step, sint32 thresholds[4], uint32 mask)
{
    uint32 wheel, bit = 1;
    for (wheel = 0; wheel < 4; ++wheel)
    {
        if (step->heights[wheel] < thresholds[wheel])
            mask |= bit;
        bit <<= 1;
    }
    return mask;
}

static void suspension_basis(VEHICLE_DYNAMICS *car)
{
    sint32 x = (sint16)car->tilt[0], y = (sint16)car->tilt[1], z = (sint16)car->yaw;
    race_basis_set(&car->body, x, y, z);
}

static void suspension_axis(VEHICLE_DYNAMICS *car, const SUSPENSION_STEP *step, VEHICLE_PARAMETERS *parameters, int lateral)
{
    sint32 first, second, coefficient, delta, old, next, angle;
    first = step->spring[0];
    second = step->spring[1];
    coefficient = parameters->inertia[lateral][0];
    first = suspension_low(lateral ? suspension_sub(first, second) : suspension_add(first, second), coefficient);
    second = step->spring[2];
    coefficient = step->spring[3];
    second = lateral ? suspension_sub(second, coefficient) : suspension_add(second, coefficient);
    second = suspension_low(second, parameters->inertia[lateral][1]);
    delta = suspension_time(lateral ? suspension_add(first, second) : suspension_sub(first, second));
    old = car->tilt_velocity[lateral];
    car->tilt_velocity[lateral] = suspension_add(delta, old);
    first = step->damping[0];
    second = step->damping[1];
    coefficient = parameters->inertia[0][0];
    first = suspension_low(lateral ? suspension_sub(first, second) : suspension_add(first, second), coefficient);
    second = step->damping[2];
    coefficient = step->damping[3];
    second = lateral ? suspension_sub(second, coefficient) : suspension_add(second, coefficient);
    second = suspension_low(second, parameters->inertia[0][1]);
    delta = suspension_time(lateral ? suspension_add(first, second) : suspension_sub(first, second));
    old = car->tilt_velocity[lateral];
    next = suspension_add(delta, old);
    if (old > 0 && next < 0 || (sint32)car->tilt_velocity[lateral] < 0 && next > 0)
        car->tilt_velocity[lateral] = 0;
    else
        car->tilt_velocity[lateral] = next;
    delta = suspension_time(car->tilt_velocity[lateral]);
    angle = (sint16)(car->tilt[lateral] + (uint32)delta);
    car->tilt[lateral] = (uint16)angle;
    if (angle < -512)
    {
        car->tilt[lateral] = (uint16)-512;
        car->tilt_velocity[lateral] = 0;
    }
    else if ((sint16)car->tilt[lateral] >= 513)
    {
        car->tilt[lateral] = 512;
        car->tilt_velocity[lateral] = 0;
    }
}

static void suspension_velocity(VEHICLE_DYNAMICS *car, sint32 impulse)
{
    uint32 axis;
    sint32 delta, old;
    for (axis = 0; axis < 3; ++axis)
    {
        delta = suspension_low(((sint16)car->body.up[axis]), impulse);
        old = car->velocity[axis];
        car->velocity[axis] = suspension_add(delta, old);
    }
}

static sint32 suspension_impulse(const sint32 forces[4], VEHICLE_PARAMETERS *parameters)
{
    sint32 sum = forces[0], next;
    sum = suspension_add(sum, forces[1]);
    sum = suspension_add(sum, forces[2]);
    sum = suspension_add(sum, forces[3]);
    next = parameters->inverse_sprung_mass;
    return suspension_time(suspension_wide(sum, next));
}

static uint32 suspension_ground_pair(VEHICLE_DYNAMICS *car, VEHICLE_PARAMETERS *parameters, uint32 axis, sint32 first, sint32 second)
{
    sint32 a = (sint16)first, b = (sint16)second, selected = b < a ? b : a;
    sint32 delta;
    uint32 angle;
    if (!a && !b)
        return 0;
    if (a != b)
    {
        delta = suspension_sub(a, b);
        angle = angle_atan_wide(delta, (sint16)(axis ? parameters->track : parameters->wheelbase));
        car->tilt[axis] = (uint16)(car->tilt[axis] + angle);
    }
    return suspension_half(selected);
}

/* GTMAIN.EXE 8006008C */
void race_suspension_step(RACE_VEHICLE *cars, sint32 count)
{
    sint32 index;
    uint32 wheel;
    SUSPENSION_STEP grid[6];
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *outer = &cars[index];
        VEHICLE_DYNAMICS *car = &outer->dynamics;
        SUSPENSION_STEP *step = &grid[index];
        sint32 thresholds[4], numerator, divisor, fraction, first, second;
        if ((sint8)outer->dynamics.mode == 4)
            continue;
        numerator = (uint32)(sint16)outer->dynamics.ground.up[2] << 12;
        divisor = (sint16)outer->dynamics.body.up[2];
        if (!divisor)
        {
            arithmetic_failure(7);
            return;
        }
        if (divisor == -1 && (uint32)numerator == 0x80000000)
        {
            arithmetic_failure(6);
            return;
        }
        fraction = numerator / divisor;
        step->fraction = fraction;
        first = (sint16)outer->dynamics.parameters.gearbox.radius[0];
        second = (sint16)outer->dynamics.parameters.spring[0].hub_height;
        thresholds[0] = thresholds[1] = suspension_sub(second, first);
        first = (sint16)outer->dynamics.parameters.gearbox.radius[1];
        second = (sint16)outer->dynamics.parameters.spring[1].hub_height;
        thresholds[2] = thresholds[3] = suspension_sub(second, first);
        suspension_heights(car, step, fraction, thresholds);
        first = (sint16)outer->dynamics.parameters.spring[0].minimum;
        thresholds[0] = thresholds[1] = first;
        first = (sint16)outer->dynamics.parameters.spring[1].minimum;
        thresholds[2] = thresholds[3] = first;
        car->ground_mask = (uint8)suspension_mask(step, thresholds, 0);
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *outer = &cars[index];
        VEHICLE_DYNAMICS *car = &outer->dynamics;
        SUSPENSION_STEP *step = &grid[index];
        SPRING_PARAMETERS *parameters[4];
        if ((sint8)outer->dynamics.mode == 4)
            continue;
        parameters[0] = parameters[1] = &car->parameters.spring[0];
        parameters[2] = parameters[3] = &car->parameters.spring[1];
        step->inactive_count = 0;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            race_suspension_response(car, &car->wheels[wheel], step->heights[wheel], parameters[wheel], &step->inactive_count);
        }
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *outer = &cars[index];
        VEHICLE_DYNAMICS *car = &outer->dynamics;
        SUSPENSION_STEP *step = &grid[index];
        VEHICLE_PARAMETERS *parameters = &outer->dynamics.parameters;
        sint32 difference, front, rear, square, first, second, pitch, roll, value;
        if ((sint8)outer->dynamics.mode == 4)
            continue;
        difference = suspension_sub(((sint16)outer->dynamics.wheels[0].compression), ((sint16)outer->dynamics.wheels[1].compression));
        square = suspension_low(difference, difference);
        if (difference < 0)
            square = suspension_neg(square);
        front = suspension_wide(square, outer->dynamics.parameters.spring[0].anti_roll);
        difference = suspension_sub(((sint16)car->wheels[2].compression), ((sint16)car->wheels[3].compression));
        square = suspension_low(difference, difference);
        if (difference < 0)
            square = suspension_neg(square);
        rear = suspension_wide(square, parameters->spring[1].anti_roll);
        first = car->lateral_acceleration;
        second = (sint16)parameters->roll_transfer;
        roll = suspension_low(second, suspension_neg(first));
        first = car->traction[0];
        second = car->traction[1];
        pitch = suspension_low((sint16)parameters->pitch_transfer, suspension_sub(second, first));
        first = car->wheels[0].spring_force;
        second = car->front_downforce;
        value = suspension_sub(suspension_sub(first, front), second / 2);
        step->spring[0] = suspension_add(suspension_add(value, pitch), roll);
        first = car->wheels[1].spring_force;
        second = car->front_downforce;
        value = suspension_sub(suspension_add(front, first), second / 2);
        step->spring[1] = suspension_sub(suspension_add(value, pitch), roll);
        first = car->wheels[2].spring_force;
        second = car->rear_downforce;
        value = suspension_sub(suspension_sub(first, rear), second / 2);
        step->spring[2] = suspension_add(suspension_sub(value, pitch), roll);
        first = car->wheels[3].spring_force;
        second = car->rear_downforce;
        value = suspension_sub(suspension_add(rear, first), second / 2);
        step->spring[3] = suspension_sub(suspension_sub(value, pitch), roll);
        for (wheel = 0; wheel < 4; ++wheel)
        {
            step->damping[wheel] = car->wheels[wheel].damping;
        }
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *outer = &cars[index];
        VEHICLE_DYNAMICS *car = &outer->dynamics;
        SUSPENSION_STEP *step = &grid[index];
        VEHICLE_PARAMETERS *parameters = &outer->dynamics.parameters;
        uint32 key, route;
        sint32 mode, heading, difference, turn, first, old_gravity;
        if ((sint8)outer->dynamics.mode == 4)
            continue;
        key = outer->dynamics.control_delay;
        if (key >= 2)
        {
            route = suspension_route(key, &mode);
            if (suspension_route_apply(car, route))
            {
                if (mode == 2)
                {
                    sint32 route_index = (sint8)outer->dynamics.pit_slot;
                    const AI_ROUTE *pit = course_route(4);
                    if ((uint32)route_index >= pit->count)
                        game_failure("pit route heading", (uint32)route_index);
                    heading = pit->points[route_index].angle;
                    difference = race_angle_delta(heading, (sint16)outer->dynamics.yaw);
                    if (difference)
                    {
                        turn = suspension_time(341);
                        if (turn < difference)
                            car->yaw = (uint16)(car->yaw + (uint32)turn);
                        else if (difference < suspension_neg(turn))
                            car->yaw = (uint16)(car->yaw - (uint32)turn);
                        else
                            car->yaw = (uint16)heading;
                    }
                }
                suspension_basis(car);
                continue;
            }
        }
        race_session.physics_step = car->time_step;
        suspension_axis(car, step, parameters, 0);
        suspension_axis(car, step, parameters, 1);
        if (car->motion_locked)
        {
            if (step->inactive_count < 4)
                car->motion_locked = 0;
        }
        else if (step->inactive_count == 4)
            car->motion_locked = 1;
        suspension_basis(car);
        suspension_velocity(car, suspension_impulse(step->spring, parameters));
        first = suspension_time(40141);
        old_gravity = suspension_sub(car->velocity[2], first);
        car->velocity[2] = old_gravity;
        suspension_velocity(car, suspension_impulse(step->damping, parameters));
        if ((sint32)car->velocity[2] > 0 && old_gravity < 0 || (sint32)car->velocity[2] < 0 && old_gravity > 0)
            car->velocity[2] = 0;
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *outer = &cars[index];
        VEHICLE_DYNAMICS *car = &outer->dynamics;
        SUSPENSION_STEP *step = &grid[index];
        VEHICLE_PARAMETERS *parameters = &outer->dynamics.parameters;
        uint32 flags;
        sint32 first, second, third, fourth, fraction, thresholds[4], d[4], average_front, average_rear;
        uint32 correction;
        if ((sint8)outer->dynamics.mode == 4 || !outer->dynamics.ground_mask)
            continue;
        first = suspension_low((sint16)outer->dynamics.body.forward[2], (sint16)outer->dynamics.parameters.front_distance);
        second = suspension_low((sint16)car->body.forward[2], (sint16)parameters->rear_distance);
        third = suspension_low((sint16)car->body.lateral[2], (sint16)parameters->half_track[0]);
        fourth = suspension_low((sint16)car->body.lateral[2], (sint16)parameters->half_track[1]);
        car->wheels[0].offset[2] = (uint16)suspension_sub(first, third);
        car->wheels[1].offset[2] = (uint16)suspension_add(third, first);
        car->wheels[3].offset[2] = (uint16)suspension_sub(fourth, second);
        car->wheels[2].offset[2] = (uint16)suspension_sub(suspension_neg(fourth), second);
        fraction = step->fraction;
        first = (sint16)parameters->gearbox.radius[0];
        second = (sint16)parameters->spring[0].hub_height;
        thresholds[0] = thresholds[1] = suspension_sub(second, first);
        first = (sint16)parameters->gearbox.radius[1];
        second = (sint16)parameters->spring[1].hub_height;
        thresholds[2] = thresholds[3] = suspension_sub(second, first);
        suspension_heights(car, step, fraction, thresholds);
        flags = car->ground_mask;
        first = (sint16)parameters->spring[0].minimum;
        thresholds[0] = thresholds[1] = first;
        first = (sint16)parameters->spring[1].minimum;
        thresholds[2] = thresholds[3] = first;
        flags = suspension_mask(step, thresholds, flags << 4);
        car->ground_mask = (uint8)flags;
        if (flags & 15)
        {
            d[0] = suspension_sub(parameters->spring[0].minimum, ((uint16)step->heights[0]));
            if ((sint16)d[0] < 0)
                d[0] = 0;
            d[1] = suspension_sub(parameters->spring[0].minimum, ((uint16)step->heights[1]));
            if ((sint16)d[1] < 0)
                d[1] = 0;
            d[2] = suspension_sub(parameters->spring[1].minimum, ((uint16)step->heights[2]));
            if ((sint16)d[2] < 0)
                d[2] = 0;
            d[3] = suspension_sub(parameters->spring[1].minimum, ((uint16)step->heights[3]));
            if ((sint16)d[3] < 0)
                d[3] = 0;
            first = suspension_sub((sint16)d[2], (sint16)d[0]);
            second = (sint16)parameters->rear_share;
            average_front = suspension_half(suspension_add((sint16)d[0], (sint16)d[1]));
            average_rear = suspension_half(suspension_add((sint16)d[2], (sint16)d[3]));
            first = suspension_add(d[0], suspension_low(first, second));
            second = suspension_sub((sint16)d[3], (sint16)d[1]);
            third = (sint16)parameters->rear_share;
            second = suspension_add(d[1], suspension_low(second, third));
            correction = suspension_ground_pair(car, parameters, 1, first, second);
            correction += suspension_ground_pair(car, parameters, 0, average_front, average_rear);
            car->body.position[2] = suspension_add((sint16)correction, car->body.position[2]);
        }
        const uint32 velocity[3] = {car->velocity[0], car->velocity[1], car->velocity[2]};
        const sint16 front_normal[3] = {(sint16)car->ground.forward[0], (sint16)car->ground.forward[1], (sint16)car->ground.forward[2]};
        const sint16 rear_normal[3] = {(sint16)car->ground.lateral[0], (sint16)car->ground.lateral[1], (sint16)car->ground.lateral[2]};
        first = vector_dot_fixed(velocity, front_normal);
        second = vector_dot_fixed(velocity, rear_normal);
        first = suspension_low(first, front_normal[2]);
        second = suspension_low(second, rear_normal[2]);
        first = suspension_add(first, second);
        if (first > 0)
            first = 0;
        if ((sint32)car->velocity[2] < first)
            car->velocity[2] = first;
    }
}
