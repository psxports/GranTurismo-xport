#include <string.h>

#include "game_state.h"
#include "game_services.h"

static sint32 aero_fixed(uint32 product)
{
    if ((sint32)product < 0)
        product += 4095;
    return (sint32)product >> 12;
}

static sint32 aero_square(sint32 speed)
{
    sint32 magnitude = speed;
    uint32 scaled;
    if (speed < 0)
        magnitude = 0u - magnitude;
    scaled = magnitude >> 5;
    return aero_fixed(scaled * scaled);
}

/* GTMAIN.EXE 80051FA8 */
sint32 race_aero_force(VEHICLE_PARAMETERS *car, sint32 speed)
{
    uint32 square = aero_square(speed);
    sint32 force = aero_fixed(square * car->aero[0]);
    return speed < 0 ? force : (sint32)(0u - force);
}

/* GTMAIN.EXE 80052024 */
sint32 race_aero_components(VEHICLE_PARAMETERS *car, sint32 speed, sint32 *first, sint32 *second)
{
    uint32 square = aero_square(speed);
    sint32 force = aero_fixed(square * car->aero[1]);
    memcpy(first, &force, sizeof(force));
    force = aero_fixed(square * car->aero[2]);
    memcpy(second, &force, sizeof(force));
    return force;
}

static void physics_controls_hud_clear(VEHICLE_DYNAMICS *car)
{
    race_controls_hud_clear(car);
}

static uint32 physics_mul(uint32 a, uint32 b)
{
    return a * b;
}

static uint32 physics_div_pow2(uint32 value, uint32 shift)
{
    return (uint32)((sint32)value / (sint32)(1u << shift));
}

static uint32 physics_fp(uint32 a, uint32 b)
{
    return physics_div_pow2(physics_mul(a, b), 12);
}

static uint32 physics_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

/* GTMAIN.EXE 800521AC */
void race_physics_prepare(RACE_VEHICLE *cars, sint32 count, CAR_MOTION motions[6])
{
    sint32 index;
    uint32 replay = (sint16)race_session.countdown_seconds != 0;
    DRIVER_INPUT controls;
    if ((uint32)count > ROSTER_CAPACITY)
        game_failure("physics car count", (uint32)count);
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        sint32 timer = (sint16)car->dynamics.impact_ticks;
        car->dynamics.countdown = (uint8)replay;
        if (timer)
            car->dynamics.impact_ticks = (uint16)(timer - 1);
        if (car->dynamics.control_delay)
            car->dynamics.control_delay = (uint16)(car->dynamics.control_delay - 1);
        {
            if (car->dynamics.event_ticks && (uint32)car->dynamics.event_ticks != 255)
                car->dynamics.event_ticks = (uint8)(car->dynamics.event_ticks - 1);
        }
        race_speed_apply(&car->dynamics);
    }
    if (count > 0)
    {
        uint32 blend = race_tuning.aero_blend;
        for (index = 0; index < count; ++index)
        {
            RACE_VEHICLE *car = &cars[index];
            uint32 square, speed, coefficient, result;
            sint32 acceleration;
            race_session.physics_step = car->dynamics.time_step;
            speed = (sint32)physics_abs(car->dynamics.forward_speed) >> 5;
            square = physics_div_pow2(physics_mul(speed, speed), 12);
            acceleration = (sint16)car->dynamics.wake;
            if (acceleration)
            {
                uint32 step = physics_div_pow2(race_session.physics_step, 4);
                uint32 adjustment = physics_fp(acceleration, step);
                result = car->dynamics.wake_blend + adjustment;
                car->dynamics.wake_blend = (uint16)result;
                if ((sint16)result >= 4097)
                    car->dynamics.wake_blend = 4096;
            }
            else
            {
                uint32 adjustment = physics_div_pow2(race_session.physics_step, 6);
                result = car->dynamics.wake_blend - adjustment;
                car->dynamics.wake_blend = (uint16)result;
                if ((sint16)result < 0)
                    car->dynamics.wake_blend = 0;
            }
            coefficient = physics_fp(physics_fp(4096 - blend, 4096 - ((sint16)car->dynamics.wake_blend)) + blend, square);
            result = physics_fp(coefficient, car->dynamics.parameters.aero[0]);
            speed = car->dynamics.forward_speed;
            car->dynamics.drag = (uint16)result;
            if ((sint32)speed >= 0)
                car->dynamics.drag = (uint16)(0 - result);
            car->dynamics.front_downforce = physics_fp(coefficient, car->dynamics.parameters.aero[1]);
            car->dynamics.rear_downforce = physics_fp(coefficient, car->dynamics.parameters.aero[2]);
        }
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 result = race_curve32(&car->dynamics.parameters.engine.torque, car->dynamics.engine_speed);
        sint64 product = (sint64)((sint32)car->dynamics.parameters.engine.drag) * ((sint32)car->dynamics.engine_speed);
        car->dynamics.engine_torque = result;
        car->dynamics.engine_drag = (uint32)(product / 4096);
    }
    race_suspension_prepare(cars, count);
    race_suspension_update(cars, count);
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        sint32 type = (sint16)car->controller, state;
        switch (type)
        {
            case 0:
                controls = (DRIVER_INPUT){0};
                break;
            case 2:
                race_controls_decode(&controls, &driver_pads[0], 1, race_session.recorders[index]);
                break;
            case 3:
                race_controls_decode(&controls, &driver_pads[1], 0, race_session.recorders[index]);
                break;
            case 6:
                if (replay_stopped(race_session.recorders[index]))
                {
                    car->flags &= ~1;
                    break;
                }
                /* Fall through */
            case 5:
                race_controls_decode(&controls, &playback_pad, 2, race_session.recorders[index]);
                break;
            default:
                break;
        }
        race_session.physics_step = car->dynamics.time_step;
        state = (sint8)car->dynamics.mode;
        XASSERT((uint32)state <= 4);
        if (state == 2)
        {
            race_controls_ai(&car->dynamics, index);
            race_controls_hud_ai(&car->dynamics);
        }
        else if (state == 4)
            physics_controls_hud_clear(&car->dynamics);
        else if (!state)
        {
            uint32 ai_route = car->dynamics.behavior && !car->dynamics.control_delay;
            if (ai_route)
                race_controls_ai(&car->dynamics, index);
            if (!ai_route)
                race_controls_drive(&car->dynamics, &controls, index);
            race_controls_hud(&car->dynamics, &controls);
        }
    }
    race_simulation_step(cars, count);
    race_velocity_publish(cars, count, motions);
}

/* GTMAIN.EXE 80067368 */
void race_collisions_tick(RACE_VEHICLE *cars, sint32 count, CAR_MOTION motions[6])
{
    sint32 index, other;
    for (index = 0; index < count; ++index)
    {
        race_controls_reset(&cars[index].dynamics);
    }
    for (index = 0; index < count; ++index)
    {
        race_controls_apply_basic(&cars[index].dynamics, &motions[index]);
    }
    race_pair_cache_update(cars, count);
    race_pair_clip_publish(cars, count);
    race_pair_response(cars, count);
    race_pair_cache_refresh(cars, count);
    race_pair_impulses_update(cars, count);
    for (index = 0; index < count; ++index)
    {
        for (other = index + 1; other < count; ++other)
        {
            race_pair_proximity_update(&cars[index].dynamics, &cars[other].dynamics);
        }
    }
    if (count > 0)
    {
        sint32 limit = (sint32)(3 * race_session.tick_rate) / 5;
        for (index = 0; index < count; ++index)
        {
            RACE_VEHICLE *car = &cars[index];
            sint32 contact = (sint16)car->dynamics.impact;
            if (contact)
            {
                if (contact >= 4097)
                    car->dynamics.impact = 4096;
                if ((sint16)car->dynamics.impact_ticks < limit)
                    car->dynamics.impact_ticks = (uint16)race_session.tick_rate;
            }
        }
    }
}

/* GTMAIN.EXE 8005F734 */
void race_wheel_contacts_prepare(RACE_VEHICLE *cars, sint32 count, WHEEL_CONTACTS *contacts)
{
    sint32 index;
    uint32 wheel;
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 a = physics_fp(((sint16)car->dynamics.body.forward[0]), ((sint16)car->dynamics.parameters.front_distance));
        uint32 b = physics_fp(((sint16)car->dynamics.body.forward[1]), ((sint16)car->dynamics.parameters.front_distance));
        uint32 c = physics_fp(((sint16)car->dynamics.body.forward[0]), ((sint16)car->dynamics.parameters.rear_distance));
        uint32 d = physics_fp(((sint16)car->dynamics.body.forward[1]), ((sint16)car->dynamics.parameters.rear_distance));
        uint32 e = physics_fp(((sint16)car->dynamics.body.lateral[0]), ((sint16)car->dynamics.parameters.half_track[0]));
        uint32 f = physics_fp(((sint16)car->dynamics.body.lateral[1]), ((sint16)car->dynamics.parameters.half_track[0]));
        uint32 g = physics_fp(((sint16)car->dynamics.body.lateral[0]), ((sint16)car->dynamics.parameters.half_track[1]));
        uint32 h = physics_fp(((sint16)car->dynamics.body.lateral[1]), ((sint16)car->dynamics.parameters.half_track[1]));
        car->dynamics.wheels[0].offset[0] = (uint16)(a - e);
        car->dynamics.wheels[0].offset[1] = (uint16)(b - f);
        car->dynamics.wheels[1].offset[0] = (uint16)(e + a);
        car->dynamics.wheels[1].offset[1] = (uint16)(f + b);
        car->dynamics.wheels[2].offset[0] = (uint16)(0 - g - c);
        car->dynamics.wheels[2].offset[1] = (uint16)(0 - h - d);
        car->dynamics.wheels[3].offset[0] = (uint16)(g - c);
        car->dynamics.wheels[3].offset[1] = (uint16)(h - d);
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        for (wheel = 0; wheel < 4; ++wheel)
        {
            WHEEL_STATE *contact = &car->dynamics.wheels[wheel];
            GROUND_QUERY *query = &contacts->wheels[index][wheel];
            uint32 longitudinal = physics_abs(car->dynamics.forward_speed);
            uint32 lateral = physics_abs(car->dynamics.axle_lateral[wheel / 2]);
            uint32 strength = (uint32)((sint64)(sint32)(longitudinal + lateral - ((sint32)((sint32)lateral < (sint32)longitudinal ? lateral : longitudinal) >> 1)) * 82 / 4096);
            if ((sint32)strength >= 4097)
                strength = 4096;
            contact->speed_scale = (uint16)strength;
            query->position[0] = (((sint16)contact->offset[0]) + car->dynamics.body.position[0]) << 4;
            query->position[1] = (((sint16)contact->offset[2]) + car->dynamics.body.position[2]) << 4;
            query->position[2] = (((sint16)contact->offset[1]) + car->dynamics.body.position[1]) << 4;
            query->segment = (uint16)car->dynamics.segment;
        }
    }
}

/* GTMAIN.EXE 8005FA9C */
void race_wheel_contacts_query(WHEEL_CONTACTS *contacts, sint32 count)
{
    sint32 index;
    uint32 wheel;
    for (index = 0; index < count; ++index)
    {
        for (wheel = 0; wheel < 4; ++wheel)
        {
            collision_query(&contacts->wheels[index][wheel]);
        }
    }
}

/* GTMAIN.EXE 8005FB34 */
void race_wheel_contacts_apply(RACE_VEHICLE *cars, sint32 count, const WHEEL_CONTACTS *contacts)
{
    sint32 index;
    uint32 wheel;
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 terrain_count = 0;
        car->dynamics.segment = contacts->wheels[index][0].segment;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            WHEEL_STATE *contact = &car->dynamics.wheels[wheel];
            const GROUND_QUERY *query = &contacts->wheels[index][wheel];
            sint32 height = query->height;
            uint32 response = 0;
            if (height != 0x7FFFFFFF)
            {
                uint32 interpolated = (uint32)((sint64)(sint32)contact->height * 1024 / 4096);
                interpolated += (uint32)((sint64)(height >> 4) * 3072 / 4096);
                contact->height = interpolated;
                contact->material = query->material;
                contact->surface = query->surface;
                if (query->flags & 2)
                    ++terrain_count;
                if (race_tuning.surfaces[query->material].roughness)
                {
                    uint32 x = query->position[0], y = query->position[2];
                    sint32 slope = angle_sin((x & 0x1FF0) >> 1);
                    slope += angle_cos((y & 0x1FF0) >> 1);
                    response = physics_fp(slope / 8, ((sint16)contact->speed_scale));
                    response = physics_fp(response, race_tuning.surfaces[query->material].roughness);
                }
            }
            contact->slope_response = (uint16)response;
        }
        if (terrain_count)
            car->dynamics.lap_flags = (uint8)(car->dynamics.lap_flags | 16);
        else
            car->dynamics.lap_flags = (uint8)(car->dynamics.lap_flags & 239);
    }
}

/* GTMAIN.EXE 80052884 */
void race_pose_update(RACE_VEHICLE *cars, sint32 count)
{
    sint32 index;
    if (!(sint16)race_session.countdown_seconds)
        race_suspension_step(cars, count);
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        race_session.physics_step = car->dynamics.time_step;
        race_wheel_effects_update(&car->dynamics);
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 coefficient, result, drive, damp;
        sint32 target = ((sint16)car->dynamics.yaw);
        sint32 current = ((sint16)car->dynamics.filtered_yaw);
        static const uint32 response[] = {245760, 122880, 40960};
        static const uint32 damping[] = {40960, 40960, 20480};
        coefficient = race_tuning.settings.drivers[0].response;
        result = race_angle_delta(target, current);
        drive = physics_mul(result, response[coefficient]);
        damp = physics_mul(((sint16)car->dynamics.filtered_yaw_velocity), damping[coefficient]);
        result = physics_mul(physics_div_pow2(drive, 12) - physics_div_pow2(damp, 12), race_session.physics_step);
        result = car->dynamics.filtered_yaw_velocity + physics_div_pow2(result, 16);
        car->dynamics.filtered_yaw_velocity = (uint16)result;
        result = physics_mul(((sint16)result), race_session.physics_step);
        result = car->dynamics.filtered_yaw + physics_div_pow2(result, 16);
        car->dynamics.filtered_yaw = (uint16)result;
        result = race_angle_wrap((sint16)result);
        drive = ((sint16)car->dynamics.yaw);
        car->dynamics.filtered_yaw = (uint16)result;
        result = race_angle_delta(drive, (sint16)result);
        car->dynamics.yaw_error = (uint16)result;
    }
    for (index = 0; index < count; ++index)
    {
        race_wheel_pose(&cars[index].dynamics);
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];

        race_basis_set(&car->dynamics.body, ((sint16)car->dynamics.tilt[0]), ((sint16)car->dynamics.tilt[1]), ((sint16)car->dynamics.yaw));
    }
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 first, second, third, fourth, x, y, left, right, angle;
        x = physics_mul(car->dynamics.wheels[2].height - car->dynamics.wheels[0].height, ((sint16)car->dynamics.parameters.rear_share));
        y = physics_mul(car->dynamics.wheels[3].height - car->dynamics.wheels[1].height, ((sint16)car->dynamics.parameters.rear_share));
        left = physics_div_pow2(x, 12) + car->dynamics.wheels[0].height;
        right = physics_div_pow2(y, 12);
        second = car->dynamics.body.position[1];
        third = car->dynamics.wheels[0].height;
        fourth = car->dynamics.wheels[1].height;
        car->dynamics.ground.position[0] = car->dynamics.body.position[0];
        right += car->dynamics.wheels[1].height;
        car->dynamics.ground.position[1] = second;
        car->dynamics.ground.position[2] = physics_div_pow2(left + right, 1);
        first = car->dynamics.wheels[2].height;
        second = car->dynamics.wheels[3].height;
        car->dynamics.road_pitch = (uint16)angle_atan_wide(physics_div_pow2(third + fourth - (first + second), 1), (sint16)car->dynamics.parameters.wheelbase);
        angle = angle_atan_wide(left - right, (sint16)car->dynamics.parameters.track);
        car->dynamics.road_roll = (uint16)angle;
        race_basis_set(&car->dynamics.ground, ((sint16)car->dynamics.road_pitch), (sint16)angle, ((sint16)car->dynamics.yaw));
    }
    race_wheel_rotation_update(cars, count);
}

/* GTMAIN.EXE 80057DB8 */
uint32 race_lap_groups_tick(RACE_VEHICLE *cars)
{
    sint32 index, group = 0;
    for (index = 0; index < race_roster.active_count; ++index)
    {
        sint32 rank = race_roster.running_order[index];
        race_lap_car_tick(&cars[rank].dynamics, rank);
    }
    uint32 limit = course_track.checkpoint_count + 1;
    if ((sint32)limit <= 0)
        return limit;
    do
    {
        if (group >= 8)
            game_failure("checkpoint group", (uint32)group);
        CHECKPOINT_RESULTS *results = &race_session.checkpoints[group];
        for (uint32 item = results->displayed; item < results->count; ++item)
        {
            if (item)
            {
                race_lap_difference_show(results->ranks[item], results->times[item] - results->times[0]);
            }
        }
        results->displayed = results->count;
        limit = course_track.checkpoint_count + 1;
        ++group;
    } while (group < (sint32)limit);
    return 4u * group;
}

/* GTMAIN.EXE 80057F7C */
uint32 race_clock_tick(void)
{
    if (!(sint16)race_session.countdown_seconds)
    {
        uint32 result = race_session.elapsed_ticks + (race_session.frame_interval == 1 ? 50 : 100);
        race_session.elapsed_ticks = result;
        return result;
    }
    return 1;
}

/* GTMAIN.EXE 80028BA8 */
sint32 race_pad_axis_value(sint32 mapping, const uint8 *packet, const uint8 *range, uint32 analog)
{
    sint32 value, minimum, maximum;
    if (mapping < 16)
        return 0;
    value = packet[(mapping & 15u) + 4];
    minimum = range[0];
    maximum = range[1];
    if (value < minimum)
        value = minimum;
    else if (maximum < value)
        value = maximum;
    if (maximum == minimum)
        game_failure("Original MIPS BREAK7 pad axis division by zero", 0x80028C08);
    value = 15 * (value - minimum) / (maximum - minimum);
    if (analog && maximum < 128)
        value = 15 - value;
    return value;
}

static sint32 simulation_fixed(sint64 value)
{
    return (sint32)(value / 4096);
}

static sint32 simulation_divide(sint32 value, sint32 denominator, uint32 caller)
{
    return (sint32)int64_divide((sint64)value * 4096, denominator, caller);
}

/* GTMAIN.EXE 80059AE4 */
sint32 race_slip_ratio(AXLE_FORCES *row, sint32 reference, sint32 speed)
{
    sint32 difference = reference - (uint32)speed, value;
    row->speed = speed;
    row->slip_source = 0;
    if (speed + 568u < 1137)
    {
        if (speed < reference)
        {
            row->slip = 4096;
            row->direction = 255;
        }
        else if (reference < speed)
        {
            row->slip = 4096;
            row->direction = 1;
        }
        else
        {
            row->slip = 0;
            row->direction = 0;
        }
        row->slip_source = 255;
    }
    else if (speed > 0)
    {
        if (speed < reference)
        {
            if (reference + 568u < 1137)
                row->slip = 0;
            else
                row->slip = (uint16)simulation_divide(difference, reference, 0x80059BC8);
            row->direction = 255;
            row->slip_source = 255;
        }
        else
        {
            row->slip = (uint16)simulation_divide(difference, speed, 0x80059B80);
            row->direction = 1;
            row->slip_source = 1;
        }
    }
    else if (reference < speed)
    {
        if (reference + 568u < 1137)
            row->slip = 0;
        else
            row->slip = (uint16)simulation_divide(difference, reference, 0x80059C58);
        row->direction = 1;
        row->slip_source = 255;
    }
    else
    {
        row->slip = (uint16)simulation_divide(difference, speed, 0x80059C08);
        row->direction = 255;
        row->slip_source = 1;
    }
    if ((sint16)row->slip > 4096)
        row->slip = 4096;
    else if ((sint16)row->slip < -4096)
        row->slip = (uint16)-4096;
    if (!(sint8)row->slip_source)
    {
        row->slip = 0;
        return 0;
    }
    value = (sint8)row->slip_source > 0 ? speed : reference;
    if (value < 0)
        value = 0u - value;
    if (value < 22760)
    {
        value = simulation_divide(value, 22760, 0x80059CF4);
        value *= (uint32)(sint16)row->slip;
        value /= 4096;
        row->slip = (uint16)value;
        return value;
    }
    return 0;
}

/* GTMAIN.EXE 8005A780 */
uint32 race_axle_slip_update(VEHICLE_DYNAMICS *car, VEHICLE_FORCES *forces)
{
    sint32 reference;
    uint32 value;
    sint32 axle, coefficient, sum;
    reference = forces->reference;
    forces->previous_speed = forces->reference;
    race_slip_ratio(&forces->axles[0], reference, car->axle_speed[0]);
    race_slip_ratio(&forces->axles[1], forces->reference, car->axle_speed[1]);
    value = forces->axles[0].slip;
    car->wheels[1].slip = (uint16)value;
    car->wheels[0].slip = (uint16)value;
    value = forces->axles[1].slip;
    car->wheels[3].slip = (uint16)value;
    car->wheels[2].slip = (uint16)value;
    value = race_curve16(&car->parameters.traction[0].grip, NULL, (sint16)forces->axles[0].slip);
    coefficient = (sint16)forces->axles[1].slip;
    forces->axles[0].grip = (uint16)value;
    value = race_curve16(&car->parameters.traction[1].grip, NULL, coefficient);
    coefficient = (sint8)forces->axles[0].slip_source;
    forces->axles[1].grip = (uint16)value;
    for (axle = 0; axle < 2; ++axle)
    {
        if (axle)
            coefficient = (sint8)forces->axles[axle].slip_source;
        if (coefficient > 0)
        {
            coefficient = (sint16)forces->axles[axle].grip;
            sum = car->wheels[2 * axle].grip + car->wheels[2 * axle + 1].grip;
            forces->axles[axle].drive_force = simulation_fixed((sint64)coefficient * sum);
            if ((sint8)forces->axles[axle].direction == -1)
                forces->axles[axle].drive_force = 0 - forces->axles[axle].drive_force;
            forces->axles[axle].brake_force = 0;
        }
        else
        {
            coefficient = (sint16)forces->axles[axle].grip;
            forces->axles[axle].drive_force = 0;
            sum = car->wheels[2 * axle].grip + car->wheels[2 * axle + 1].grip;
            forces->axles[axle].brake_force = simulation_fixed((sint64)coefficient * sum);
            if ((sint8)forces->axles[axle].direction == -1)
                forces->axles[axle].brake_force = 0 - forces->axles[axle].brake_force;
        }
    }
    car->drive_force[0] = forces->axles[0].drive_force;
    car->drive_force[1] = forces->axles[1].drive_force;
    car->brake_force[0] = forces->axles[0].brake_force;
    car->brake_force[1] = forces->axles[1].brake_force;
    return forces->axles[1].brake_force;
}

/* GTMAIN.EXE 8005AD5C */
sint32 race_slip_publish(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces)
{
    sint32 value = (sint16)forces->axles[0].slip;
    if (value < 0)
        value = -value;
    car->wheels[1].slip_magnitude = (uint16)value;
    car->wheels[0].slip_magnitude = (uint16)value;
    value = (sint16)forces->axles[1].slip;
    if (value < 0)
        value = -value;
    car->wheels[3].slip_magnitude = (uint16)value;
    car->wheels[2].slip_magnitude = (uint16)value;
    value = (sint16)forces->axles[0].slip / 32;
    if (value < -128)
        value = -128;
    if (value > 127)
        value = 127;
    car->wheels[1].slip_level = (uint8)value;
    car->wheels[0].slip_level = (uint8)value;
    value = (sint16)forces->axles[1].slip / 32;
    if (value < -128)
        value = -128;
    if (value > 127)
        value = 127;
    car->wheels[3].slip_level = (uint8)value;
    car->wheels[2].slip_level = (uint8)value;
    return value;
}

/* GTMAIN.EXE 8005AE80 */
sint32 race_axle_velocity_integrate(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, sint32 axle, sint32 time_step)
{
    VEHICLE_PARAMETERS *parameters = &car->parameters;
    const AXLE_FORCES *row = &forces->axles[axle];
    uint32 gear;
    sint32 value, force, coefficient, current, updated;
    if (car->axle_flags[axle] & 8)
    {
        value = simulation_fixed((sint64)(sint16)parameters->gearbox.radius[axle] * ((sint32)(0 - (row->drive_force + row->brake_force))));
        gear = car->gear;
        value = simulation_divide(value + row->drive, parameters->gearbox.ratio[gear], 0x8005AFE8);
        value = simulation_fixed((sint64)(sint32)((uint32)value << 10) * ((sint32)parameters->gearbox.inverse_inertia[gear]));
    }
    else if (car->axle_flags[axle] & 4)
    {
        value = simulation_fixed((sint64)(sint16)parameters->gearbox.radius[axle] * ((sint32)(0 - (row->drive_force + row->brake_force))));
        value += row->drive;
        value = simulation_divide(value, parameters->gearbox.ratio[car->gear], 0x8005B164);
        value = simulation_divide(value, (sint16)parameters->gearbox.inertia[axle], 0x8005B1A0);
    }
    else
        goto braking;
    value = (sint32)((sint64)value * time_step / 65536);
    coefficient = (sint16)parameters->gearbox.radius[axle];
    car->axle_speed[axle] = car->axle_speed[axle] + simulation_fixed((sint64)value * coefficient);
braking:
    if (!(car->axle_flags[axle] & 2))
        return 0;
    value = row->brake;
    value = simulation_divide(value, parameters->gearbox.ratio[car->gear], 0x8005B2F8);
    value = simulation_divide(value, (sint16)parameters->gearbox.inertia[axle], 0x8005B334);
    value = (sint32)((sint64)value * time_step / 65536);
    force = simulation_fixed((sint64)value * ((sint16)parameters->gearbox.radius[axle]));
    current = car->axle_speed[axle];
    if (current > 0)
    {
        updated = current - (uint32)force;
        car->axle_speed[axle] = updated;
        if (updated < 0)
            car->axle_speed[axle] = 0;
    }
    else
    {
        current = car->axle_speed[axle];
        updated = force + (uint32)current;
        if (current < 0)
        {
            car->axle_speed[axle] = updated;
            if (updated > 0)
                car->axle_speed[axle] = 0;
        }
    }
    return updated;
}

static void simulation_clamp(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, int self_store)
{
    uint32 axle;
    sint32 previous;
    for (axle = 0; axle < 2; ++axle)
    {
        if (!car->axle_flags[axle])
        {
            if (self_store)
                car->axle_speed[axle] = car->axle_speed[axle];
            continue;
        }

        if (((sint32)forces->axles[axle].speed) < ((sint32)forces->previous_speed))
        {
            previous = forces->reference;
            if (previous < ((sint32)car->axle_speed[axle]))
            {
                car->axle_speed[axle] = previous;
                continue;
            }
        }

        if (((sint32)forces->previous_speed) < ((sint32)forces->axles[axle].speed))
        {
            previous = forces->reference;
            if (((sint32)car->axle_speed[axle]) < previous)
                car->axle_speed[axle] = previous;
        }
    }
}

/* GTMAIN.EXE 8005DC70 */
void race_simulation_step(RACE_VEHICLE *nodes, sint32 count)
{
    sint32 index, axle, speed, coefficient, sum;
    RACE_VEHICLE *node;
    VEHICLE_DYNAMICS *car;
    uint32 wheel;
    VEHICLE_FORCES grid[ROSTER_CAPACITY];
    for (index = 0; index < count; ++index)
    {
        VEHICLE_FORCES *forces = &grid[index];
        node = &nodes[index];
        car = &node->dynamics;
        forces->sine = (uint16)angle_sin(node->dynamics.steering);
        forces->cosine = (uint16)angle_cos(node->dynamics.steering);
        race_drive_forces_update(car, index, forces, node->dynamics.time_step);
        node->dynamics.traction[0] = 0;
        node->dynamics.traction[1] = 0;
        node->dynamics.lateral_impulse = 0;
        node->dynamics.forward_acceleration = 0;
        race_traction_apply(car, index, forces);
        sum = 0;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            sum = sum + (uint32)simulation_fixed((sint64)(sint32)car->wheels[wheel].load * race_tuning.surfaces[car->wheels[wheel].material].rolling_drag);
        }
        speed = car->forward_speed;
        if (speed > 0)
            coefficient = 0u - race_curve32(&race_tuning.rolling, speed);
        else
        {
            speed = car->forward_speed;
            coefficient = speed < 0 ? race_curve32(&race_tuning.rolling, 0u - speed) : 0;
        }
        forces->resistance = simulation_fixed((sint64)coefficient * sum);
    }
    for (index = 0; index < count; ++index)
    {
        grid[index].reference = nodes[index].dynamics.forward_speed;
    }
    for (index = 0; index < count; ++index)
    {
        race_axle_slip_update(&nodes[index].dynamics, &grid[index]);
    }
    for (index = 0; index < count; ++index)
    {
        node = &nodes[index];
        sint32 half_step = (sint32)node->dynamics.time_step >> 1;
        for (axle = 0; axle < 2; ++axle)
        {
            race_axle_velocity_integrate(&node->dynamics, &grid[index], axle, half_step);
        }
    }
    for (index = 0; index < count; ++index)
    {
        simulation_clamp(&nodes[index].dynamics, &grid[index], 1);
    }
    for (index = 0; index < count; ++index)
    {
        race_axle_slip_update(&nodes[index].dynamics, &grid[index]);
    }
    for (index = 0; index < count; ++index)
    {
        race_slip_publish(&nodes[index].dynamics, &grid[index]);
    }
    for (index = 0; index < count; ++index)
    {
        race_slip_curve_update(&nodes[index].dynamics);
    }
    for (index = 0; index < count; ++index)
    {
        race_lateral_force_update(&nodes[index].dynamics);
    }
    for (index = 0; index < count; ++index)
    {
        race_lateral_drag_update(&nodes[index].dynamics, &grid[index]);
    }
    for (index = 0; index < count; ++index)
    {
        node = &nodes[index];
        race_longitudinal_integrate(&node->dynamics, &grid[index], node->dynamics.time_step);
    }
    for (index = 0; index < count; ++index)
    {
        node = &nodes[index];
        sint32 remaining_step = node->dynamics.time_step - ((sint32)node->dynamics.time_step >> 1);
        for (axle = 0; axle < 2; ++axle)
        {
            race_axle_velocity_integrate(&node->dynamics, &grid[index], axle, remaining_step);
        }
        simulation_clamp(&node->dynamics, &grid[index], 0);
    }
    for (index = 0; index < count; ++index)
    {
        node = &nodes[index];
        race_engine_velocity_update(&node->dynamics, index, &grid[index], node->dynamics.time_step);
    }
    for (index = 0; index < count; ++index)
    {
        node = &nodes[index];
        race_yaw_integrate(&node->dynamics, &grid[index], node->dynamics.time_step);
    }
    for (index = 0; index < count; ++index)
    {
        node = &nodes[index];
        race_world_velocity_integrate(&node->dynamics, node->dynamics.time_step);
    }
    if (tire_wear.maximum)
    {
        for (index = 0; index < count; ++index)
        {
            node = &nodes[index];
            if (node->dynamics.lap_flags & 16)
                continue;
            race_tire_wear_update(&node->dynamics, node->dynamics.time_step);
        }
    }
}

static sint32 forces_fixed(sint64 v)
{
    return (sint32)(v / 4096);
}

static sint32 forces_low(sint32 a, sint32 b)
{
    return (sint32)(a * (uint32)b) / 4096;
}

static sint32 forces_time(sint32 time_step, sint32 v)
{
    return (sint32)((sint64)v * time_step / 65536);
}

/* GTMAIN.EXE 8005BDEC */
void race_slip_curve_update(VEHICLE_DYNAMICS *car)
{
    sint32 first = race_curve16(&car->parameters.traction[0].grip, car->parameters.traction[0].slip_limit, (sint16)car->wheels[0].slip);
    sint32 second_argument = (sint16)car->wheels[2].slip;
    car->wheels[1].slip_limit = (uint16)first;
    car->wheels[0].slip_limit = (uint16)first;
    first = race_curve16(&car->parameters.traction[1].grip, car->parameters.traction[1].slip_limit, second_argument);
    car->wheels[3].slip_limit = (uint16)first;
    car->wheels[2].slip_limit = (uint16)first;
}

/* GTMAIN.EXE 8005C65C */
void race_lateral_force_update(VEHICLE_DYNAMICS *car)
{
    sint32 wheel_values[4], axle, wheel, angle, steering, value, limit, speed;
    uint32 sum;
    for (axle = 0; axle < 2; ++axle)
    {
        if (!(sint16)car->slip_scale[axle])
        {
            car->lateral_force[axle] = 0;
            car->wheels[2 * axle].lateral_slip = 0;
            car->wheels[2 * axle + 1].lateral_slip = 0;
            continue;
        }
        speed = car->axle_speed[axle];
        steering = (sint16)car->slip_angle[axle];
        angle = axle ? 0 : (sint16)car->steering;
        if (speed <= 0)
            angle += 2048u;
        angle = race_angle_delta(angle, steering);
        value = race_steering_curve(&car->parameters.cornering[axle], angle);
        value = forces_fixed((sint64)value * (sint16)car->slip_scale[axle]);
        wheel_values[2 * axle] = value;
        wheel_values[2 * axle + 1] = value;
        for (wheel = 2 * axle; wheel < 2 * axle + 2; ++wheel)
        {
            limit = (sint16)car->wheels[wheel].slip_limit;
            if (limit < wheel_values[wheel])
                wheel_values[wheel] = limit;
            else if (wheel_values[wheel] < -limit)
                wheel_values[wheel] = -limit;
            value = wheel_values[wheel];
            if (value < 0)
                value = 0u - value;
            car->wheels[wheel].lateral_slip = (uint16)value;
            value = car->wheels[wheel].grip;
            wheel_values[wheel] = forces_low(value, wheel_values[wheel]);
        }
        sum = wheel_values[2 * axle] + (uint32)wheel_values[2 * axle + 1];
        if (speed <= 0)
            sum = 0 - sum;
        car->lateral_force[axle] = sum;
    }
}

/* GTMAIN.EXE 8005CD5C */
void race_lateral_drag_update(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces)
{
    uint32 wheel;
    sint32 wheel_values[4], cosine, speed, axis, difference, projected, first, second, value, coefficient;
    cosine = (sint16)forces->cosine;
    first = car->axle_lateral[0];
    first = forces_fixed((sint64)cosine * first);
    speed = car->forward_speed;
    axis = car->axle_speed[0];
    difference = speed - (uint32)axis;
    projected = first + (uint32)forces_fixed((sint64)(sint16)forces->sine * speed);
    value = (sint16)race_curve16(&car->parameters.traction[0].grip, car->parameters.traction[0].drag, (sint16)car->wheels[0].slip);
    value = (sint16)forces_fixed((sint64)cosine * value);
    coefficient = race_lateral_drag_curve(&car->parameters.slip[0], projected);
    wheel_values[0] = forces_low(value, coefficient);
    wheel_values[1] = wheel_values[0];
    if (axis + 5689u < 11379 && difference + 1137u < 2275)
    {
        value = (sint16)race_lateral_low_speed(axis, projected);
        wheel_values[0] += (uint32)value;
        wheel_values[1] = wheel_values[0];
    }
    axis = car->axle_speed[1];
    value = (sint16)car->wheels[2].slip;
    projected = car->axle_lateral[1];
    difference = car->forward_speed - axis;
    first = (sint16)race_curve16(&car->parameters.traction[1].grip, car->parameters.traction[1].drag, value);
    coefficient = race_lateral_drag_curve(&car->parameters.slip[1], projected);
    wheel_values[2] = forces_low(first, coefficient);
    wheel_values[3] = wheel_values[2];
    if (axis + 5689u < 11379 && difference + 1137u < 2275)
    {
        value = (sint16)race_lateral_low_speed(axis, projected);
        wheel_values[2] += (uint32)value;
        wheel_values[3] = wheel_values[2];
    }
    for (wheel = 0; wheel < 4; ++wheel)
    {
        coefficient = race_tuning.surfaces[car->wheels[wheel].material].grip;
        wheel_values[wheel] = forces_low(coefficient, wheel_values[wheel]);
        coefficient = car->wheels[wheel].lateral_load;
        wheel_values[wheel] = forces_fixed((sint64)coefficient * wheel_values[wheel]);
    }
    car->lateral_drag[0] = wheel_values[0] + (uint32)wheel_values[1];
    car->lateral_drag[1] = wheel_values[2] + (uint32)wheel_values[3];
    for (wheel = 0; wheel < 4; ++wheel)
    {
        first = wheel_values[wheel];
        second = (sint16)car->wheels[wheel].lateral_slip;
        if (first < 0)
            first = 0u - first;
        value = second + (uint32)first;
        if (value > 32767)
            value = 32767;
        car->wheels[wheel].lateral_slip = (uint16)value;
    }
}

/* GTMAIN.EXE 8005BB54 */
void race_longitudinal_integrate(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, sint32 time_step)
{
    uint32 value, second;
    sint32 cosine, sine, force, acceleration, speed, updated, coefficient;
    cosine = (sint16)forces->cosine;
    sine = (sint16)forces->sine;
    value = forces_low(cosine, car->drive_force[0]);
    value += car->drive_force[1];
    value += car->traction[1];
    car->traction[1] = value;
    value += forces->resistance;
    car->traction[1] = value;
    value += car->traction[0];
    value += ((sint16)car->drag);
    acceleration = forces_fixed((sint64)(sint32)value * ((sint32)forces->inverse_mass));
    acceleration = car->forward_acceleration + acceleration;
    car->forward_acceleration = acceleration;
    acceleration = forces_time(time_step, acceleration);
    updated = acceleration + car->forward_speed;
    car->forward_speed = updated;
    if (!updated)
        return;
    force = forces_low(cosine, car->brake_force[0]);
    coefficient = forces_low(sine, car->lateral_force[0] + car->lateral_drag[0]);
    force = force + car->brake_force[1] - coefficient;
    acceleration = forces_low(force, forces->inverse_mass);
    coefficient = forces_time(time_step, acceleration);
    speed = car->forward_speed;
    updated = coefficient + (uint32)speed;
    if (speed > 0 && updated > 0 || speed < 0 && updated < 0)
    {
        second = car->forward_acceleration;
        car->traction[1] = force + car->traction[1];
        car->forward_acceleration = acceleration + second;
    }
    else
    {
        acceleration = forces_fixed((sint64)((sint32)(0u - speed)) * ((sint32)car->time_step));
        updated = 0;
        car->forward_acceleration += acceleration;
    }
    car->forward_speed = updated;
}

/* GTMAIN.EXE 8005B470 */
void race_engine_velocity_update(VEHICLE_DYNAMICS *car, sint32 index, const VEHICLE_FORCES *forces, sint32 time_step)
{
    VEHICLE_PARAMETERS *params = &car->parameters;
    uint32 kind;
    sint32 value, coefficient, limit, selected;
    int commit = 0;
    if (!car->shift_mode)
    {
        value = race_engine_torque(car, time_step);
        coefficient = car->parameters.gearbox.inverse_loss;
        value = forces_time(time_step, forces_fixed((sint64)value * coefficient));
        value = car->engine_speed + value;
        car->engine_speed = value;
        limit = ((uint32)params->engine.idle << 12) / 60;
        if (value < limit)
            car->engine_speed = limit;
    }
    else
    {
        kind = car->parameters.gearbox.drive;
        value = 0;
        if (kind < 5)
        {
            coefficient = params->gearbox.speed_ratio[car->gear];
            value = forces_fixed((sint64)coefficient * ((sint32)car->axle_speed[kind == 1 || kind == 2 ? 0 : 1]));
        }
        if (!car->gear)
            value = 0u - value;
        if (car->shift_mode == 1)
            commit = 1;
        else if (car->shift_mode - 2u < 2)
        {
            if (((sint32)forces->target_speed) >= ((sint32)forces->engine_speed) && (sint32)car->engine_speed >= value)
                commit = 1;
            else
            {
                if (((sint32)forces->engine_speed) >= ((sint32)forces->target_speed) && value >= (sint32)car->engine_speed)
                    commit = 1;
            }
            if (commit)
                car->shift_mode = 1;
        }
        if (commit)
            car->engine_speed = value;
        if ((sint32)car->engine_speed < 0)
            car->engine_speed = 0;
        else
        {
            limit = ((params->engine.cutoff + 10u) << 12) / 60;
            if ((sint32)car->engine_speed >= limit)
                car->engine_speed = limit;
        }
    }
    selected = race_gear_select(car, &race_session.gears[index]);
    if (selected != -1)
    {
        if (car->shift_mode)
            car->shift_mode = 3;
        car->gear = (uint8)selected;
    }
}

/* GTMAIN.EXE 8005D114 */
void race_yaw_integrate(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, sint32 time_step)
{
    sint32 forward, rear, value, left;

    left = forces_fixed((sint64)(sint16)forces->cosine * (sint32)(car->lateral_drag[0] + car->lateral_force[0]));
    rear = car->lateral_drag[1] + car->lateral_force[1];

    forward = left + (uint32)forces_fixed((sint64)(sint16)forces->sine * (sint32)(car->drive_force[0] + car->brake_force[0]));
    if (car->motion_locked)
    {
        car->lateral_acceleration = 0;
        return;
    }
    left = forces_fixed((sint64)forward * (sint16)car->parameters.front_distance);
    value = left - (uint32)forces_fixed((sint64)rear * (sint16)car->parameters.rear_distance);
    value = forces_fixed((sint64)value * ((sint32)car->parameters.yaw_inertia));
    value = forces_time(time_step, value);
    value += car->yaw_velocity;
    car->yaw_velocity = value;
    if (value > 4096)
        car->yaw_velocity = 4096;
    else if ((sint32)car->yaw_velocity < -4096)
        car->yaw_velocity = -4096;
    car->lateral_acceleration = 0u - forward - rear - car->lateral_impulse;
    car->lateral_acceleration = forces_fixed((sint64)(sint32)car->lateral_acceleration * ((sint32)car->parameters.inverse_mass));
}

/* GTMAIN.EXE 8005D478 */
void race_world_velocity_integrate(VEHICLE_DYNAMICS *car, sint32 time_step)
{
    sint32 forward;
    sint32 lateral;
    uint32 first;
    uint32 second;
    sint32 value;
    uint32 i;
    if (car->countdown || car->control_delay || car->behavior == 7)
    {
        car->traction[1] = 0;
        car->yaw_velocity = 0;
        car->velocity[0] = 0;
        car->velocity[1] = 0;
        return;
    }
    if (!(sint8)car->motion_locked)
    {
        if (!car->slip_scale[0] && !car->slip_scale[1] && car->forward_speed + 1137 < 2275 && (car->axle_flags[0] | car->axle_flags[1]) & 2)
        {
            car->yaw_velocity = 0;
            car->velocity[0] = 0;
            car->velocity[1] = 0;
            car->traction[1] = 0;
            car->forward_acceleration = 0;
            car->lateral_acceleration = 0;
            car->forward_speed = 0;
            car->lateral_speed = 0;
        }
        else
        {
            forward = forces_time(time_step, car->forward_acceleration);
            lateral = forces_time(time_step, car->lateral_acceleration);
            for (i = 0; i < 2; ++i)
            {
                first = forces_low(forward, ((sint16)car->body.forward[i]));
                second = forces_low(lateral, ((sint16)car->body.lateral[i]));
                car->velocity[i] = first + second + car->velocity[i];
            }
        }
    }
    if (!car->collision_impulse[0] && !car->collision_impulse[1])
        return;
    for (i = 0; i < 2; ++i)
    {
        value = car->collision_impulse[i];
        value = forces_fixed((sint64)value * ((sint32)car->parameters.inverse_mass));
        value = forces_time(time_step, value);
        car->velocity[i] += value;
    }
}

/* GTMAIN.EXE 8002DD70 */
void race_split_header_clear(void)
{
    memset(race_session.timing.split_times, 0, sizeof(race_session.timing.split_times));
}

/* GTMAIN.EXE 8005142C */
sint32 race_wheel_state_init(VEHICLE_DYNAMICS *car)
{
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        WHEEL_STATE *wheel = &car->wheels[i];
        wheel->active = 1;
        wheel->effect = 0;
        wheel->effect_phase = 0x1000;
        wheel->intensity = 0;
        wheel->slip_level = 0;
        wheel->rotation = 0;
        wheel->speed_scale = 0;
        wheel->slip = 0;
        wheel->slip_limit = 0;
        wheel->slope_response = 0;
        wheel->compression_velocity = 0;
        wheel->spring_force = 0;
        wheel->damping = 0;
    }
    return 0;
}

/* GTMAIN.EXE 800517EC */
uint32 race_gear_reset(VEHICLE_DYNAMICS *car)
{
    uint32 gear = car->yaw;
    car->filtered_yaw_velocity = 0;
    car->yaw_error = 0;
    car->filtered_yaw = (uint16)gear;
    return gear;
}

/* GTMAIN.EXE 8004EEE8 */
void race_car_kind_set(VEHICLE_PARAMETERS *car, uint8 kind)
{
    car->kind = kind;
}

/* GTMAIN.EXE 8004EEF0 */
sint32 race_car_mode_set(VEHICLE_DYNAMICS *car, sint8 mode)
{
    sint32 result;
    car->mode = mode;
    result = mode < 3;
    if (mode == 2 || mode == 0)
    {
        car->behavior = 0;
        return result;
    }
    if (mode < 3)
        return result;
    if (mode == 4)
        car->behavior = 7;
    return 7;
}
