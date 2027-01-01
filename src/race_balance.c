#include "game_services.h"
#include "game_state.h"

RACE_BALANCE race_balance;
TIRE_WEAR tire_wear;
RACE_OBJECTIVE race_objective;
COLLISION_CACHE collision_cache;

void race_balance_reset(void)
{
    race_objective = (RACE_OBJECTIVE){
        .longitudinal = {0,    0, 4096},
          .lateral = {4096, 0, 0   }
    };
    race_balance = (RACE_BALANCE){.speed = 4096, .pair_gain = 819, .pair_start = 655360, .pair_limit = 1310720, .reduction = 409, .slow_start = 655360, .slow_limit = 3276800, .gain = 409, .boost_start = 3276800, .boost_limit = 6553600, .adjusted_speed = 4096};
    tire_wear = (TIRE_WEAR){.threshold = 4096};
    race_objective = (RACE_OBJECTIVE){0};
}

static sint32 balance_multiply(sint32 left, sint32 right)
{
    return left * (uint32)right;
}

static sint32 balance_shift(sint32 value)
{
    if (value < 0)
        value += 4095u;
    return value >> 12;
}

static sint32 balance_fraction(sint32 numerator, sint32 denominator, uint32 caller_link)
{
    return (sint32)int64_divide((sint64)numerator * 4096, denominator, caller_link);
}

/* GTMAIN.EXE 800617E8 */
sint32 race_speed_percent(sint32 percent)
{
    sint32 value = (sint32)((uint32)percent << 12) / 100;
    race_balance.speed = value;
    return value;
}

/* GTMAIN.EXE 80061814 */
sint32 race_balance_config(uint32 enabled)
{
    sint32 value;
    if (enabled)
    {
        uint32 boost = race_tuning.settings.pair_gain, slow = race_tuning.preset.reduction, gain = race_tuning.preset.gain;
        uint32 slow_limit = 655360 * race_tuning.preset.slow_limit, boost_limit = 655360 * race_tuning.preset.boost_limit;
        uint32 first = race_tuning.settings.pair_start, second = race_tuning.settings.pair_limit;
        sint32 base = race_balance.speed;
        sint32 scale = race_tuning.preset.speed_percent;
        race_balance.pair_start = first << 16;
        race_balance.pair_limit = second << 16;
        race_balance.slow_start = (uint32)race_tuning.preset.slow_start << 16;
        race_balance.slow_limit = slow_limit;
        race_balance.boost_limit = boost_limit;
        race_balance.boost_start = (uint32)race_tuning.preset.boost_start << 16;
        race_balance.pair_gain = (boost << 12) / 100;
        race_balance.reduction = (slow << 12) / 100;
        race_balance.gain = (gain << 12) / 100;
        value = balance_multiply(scale, base) / 100;
    }
    else
    {
        value = race_balance.speed;
        race_balance.pair_start = 0;
        race_balance.pair_limit = 0;
        race_balance.pair_gain = 0;
        race_balance.slow_start = 0;
        race_balance.slow_limit = 0;
        race_balance.reduction = 0;
        race_balance.boost_start = 0;
        race_balance.boost_limit = 0;
        race_balance.gain = 0;
    }
    race_balance.adjusted_speed = value;
    return value;
}

/* GTMAIN.EXE 80061B20 */
sint32 race_balance_boost(VEHICLE_DYNAMICS *car, sint32 lap_delta, sint32 distance_delta)
{
    sint32 value = 4096;
    if (!(car->lap_flags & 16))
    {
        sint32 limit = race_balance.boost_limit;
        if (lap_delta > 0 || distance_delta >= limit)
            value = race_balance.gain + 4096;
        else
        {
            sint32 start = race_balance.boost_start;
            if (start < distance_delta)
            {
                sint32 fraction = balance_fraction(distance_delta - (uint32)start, limit - (uint32)start, 0x80061BC0);
                value = balance_shift(balance_multiply(fraction, race_balance.gain)) + 4096u;
            }
        }
    }
    car->speed_scale = (uint16)value;
    return value;
}

/* GTMAIN.EXE 80061C04 */
sint32 race_balance_slow(VEHICLE_DYNAMICS *car, sint32 lap_delta, sint32 distance_delta)
{
    sint32 limit = race_balance.slow_limit;
    uint32 reduction;
    sint32 value;
    if (lap_delta > 0 || distance_delta >= limit)
        reduction = race_balance.reduction;
    else
    {
        sint32 start = race_balance.slow_start;
        reduction = 0;
        if (start < distance_delta)
        {
            sint32 fraction = balance_fraction(distance_delta - (uint32)start, limit - (uint32)start, 0x80061C8C);
            reduction = balance_shift(balance_multiply(fraction, race_balance.reduction));
        }
    }
    value = 4096 - reduction;
    car->speed_scale = (uint16)value;
    return value;
}

/* GTMAIN.EXE 80065194 */
sint32 race_position_delta(VEHICLE_DYNAMICS *first_car, VEHICLE_DYNAMICS *second_car, sint32 *lap_delta, sint32 *distance_delta)
{
    sint32 first_lap = (sint16)first_car->lap, second_lap = (sint16)second_car->lap;
    sint32 result, laps, distance;
    if (first_car->lap_flags & 2)
        --first_lap;
    if (second_car->lap_flags & 2)
        --second_lap;
    result = second_car->progress;
    laps = first_lap - second_lap;
    distance = first_car->progress - result;
    if (laps > 0 && distance < 0)
    {
        result = course_track.length;
        --laps;
        distance += (uint32)result;
    }
    else if (laps < 0 && distance > 0)
    {
        result = course_track.length;
        ++laps;
        distance -= (uint32)result;
    }
    *lap_delta = laps;
    *distance_delta = distance;
    return result;
}

/* GTMAIN.EXE 80061CD4 */
uint32 race_balance_update(VEHICLE_DYNAMICS *reference_car, VEHICLE_DYNAMICS *car)
{
    sint32 laps, distance, ahead;
    uint32 mode, result = car->finished;
    if (result)
        return result;
    race_position_delta(reference_car, car, &laps, &distance);
    ahead = laps > 0 || !laps && distance > 0;
    mode = race_tuning.preset.mode;
    if (mode > 2)
        return 2;
    if (!(ahead ? race_balance.gain : race_balance.reduction))
    {
        result = (uint16)race_balance.adjusted_speed;
        if (mode == 1)
        {
            car->speed_adjustment = 4096;
            car->speed_scale = (uint16)result;
            return 4096;
        }
        if (mode == 2)
            car->speed_adjustment = 0;
        car->speed_scale = (uint16)result;
        return result;
    }
    if (ahead)
        race_balance_boost(car, laps, distance);
    else
        race_balance_slow(car, 0u - laps, 0u - distance);
    if (!mode)
    {
        uint32 value = balance_shift(balance_multiply((sint16)car->speed_scale, race_balance.adjusted_speed));
        car->speed_scale = (uint16)value;
        return value;
    }
    if (mode == 1)
    {
        result = car->speed_scale;
        car->speed_adjustment = (uint16)result;
        car->speed_scale = (uint16)race_balance.adjusted_speed;
        return result;
    }
    {
        sint64 product = (sint64)((sint16)car->speed_scale - 4096) * 113800;
        if (product < 0)
            product += 4095;
        result = (uint16)race_balance.adjusted_speed;
        car->speed_adjustment = (uint16)(product >> 12);
        car->speed_scale = (uint16)result;
        return result;
    }
}

/* GTMAIN.EXE 80061F78 */
sint32 race_speed_apply(VEHICLE_DYNAMICS *car)
{
    sint32 scale = (sint16)car->speed_scale;
    uint32 first;
    sint32 second;
    if (scale == 4096)
    {
        second = race_session.tick_rate << 12;
        first = race_session.tick_seconds_q16;
    }
    else
    {
        first = balance_shift(balance_multiply(scale, race_session.tick_seconds_q16));
        scale = (sint16)car->speed_scale;
        second = race_session.tick_rate << 24;
        if (!scale)
        {
            arithmetic_failure(7);
            return 0;
        }
        if (scale == -1 && second == -2147483647 - 1)
        {
            arithmetic_failure(6);
            return 0;
        }
        second /= scale;
    }
    car->time_step = first;
    car->inverse_step = second;
    return second;
}

/* GTMAIN.EXE 80065230 */
sint32 race_position_compare(RACE_VEHICLE *cars, sint32 first, sint32 second)
{
    VEHICLE_DYNAMICS *a = &cars[first].dynamics, *b;
    sint32 first_lap, second_lap, first_distance, second_distance;
    if (a->finished)
        return 0;
    b = &cars[second].dynamics;
    first_lap = (sint16)a->lap;
    second_lap = (sint16)b->lap;
    if (a->lap_flags & 2)
        --first_lap;
    if (b->lap_flags & 2)
        --second_lap;
    if (second_lap < first_lap)
        return 1;
    if (first_lap < second_lap)
        return -1;
    first_distance = a->progress;
    second_distance = b->progress;
    if (second_distance < first_distance)
        return 1;
    return -(first_distance < second_distance);
}

/* GTMAIN.EXE 80065300 */
sint32 race_positions_init(RACE_VEHICLE *cars, sint32 count)
{
    sint32 i;
    for (i = 0; i < ROSTER_CAPACITY; ++i)
    {
        race_roster.running_order[i] = -1;
    }
    for (i = 0; i < count; ++i)
    {
        cars[i].dynamics.rank = (uint8)(i + 1);
        race_roster.running_order[i] = (sint8)i;
    }
    return count > 0 ? (sint32)((uint32)count << 1) : 0;
}

/* GTMAIN.EXE 80065380 */
sint32 race_positions_sort(RACE_VEHICLE *cars, sint32 count)
{
    sint32 i;
    for (i = 1; i < count; ++i)
    {
        sint32 selected = race_roster.running_order[i], previous = i - 1;
        if (cars[selected].dynamics.finished)
            continue;
        while (previous >= 0)
        {
            if (race_position_compare(cars, race_roster.running_order[previous], selected) >= 0)
                break;
            race_roster.running_order[previous + 1] = race_roster.running_order[previous];
            --previous;
        }
        race_roster.running_order[previous + 1] = (sint8)selected;
    }
    for (i = 0; i < count; ++i)
    {
        sint32 selected = race_roster.running_order[i];
        cars[selected].dynamics.rank = (uint8)(i + 1);
    }
    return 0;
}

static sint32 product_low(uint32 first, uint32 second)
{
    return first * second;
}

static sint32 fixed_product(uint32 first, uint32 second)
{
    return product_low(first, second) / 4096;
}

static sint32 divide_guarded(sint32 numerator, sint32 denominator, uint32 owner)
{
    if (!denominator)
        game_failure("GTMAIN race tuning BREAK7", owner);
    if ((uint32)numerator == 0x80000000 && denominator == -1)
        game_failure("GTMAIN race tuning BREAK6", owner);
    return numerator / denominator;
}

/* GTMAIN.EXE 80058F98 */
uint32 race_engine_tuning_initialize(void)
{
    race_tuning.aero_scale = 3276;
    race_tuning.aero_blend = 1024;
    static const uint8 speeds[8] = {0, 2, 10, 29, 58, 100, 154, 200};
    static const uint8 resistance[8] = {0, 0, 10, 15, 32, 72, 144, 255};
    race_tuning.rolling.count = 8;
    for (uint32 i = 0; i < 8; ++i)
    {
        race_tuning.rolling.x[i] = 2276 * speeds[i];
        race_tuning.rolling.y[i] = ((uint32)resistance[i] << 12) / 1000;
    }

    static const struct
    {
        uint8 roughness, grip, rolling_drag;
    } factors[8] = {
        {0,   100, 1  },
        {0,   90,  2  },
        {50,  80,  128},
        {50,  80,  255},
        {100, 80,  255},
        {100, 80,  128},
        {0,   80,  128},
        {0,   100, 10 },
    };

    for (uint32 i = 0; i < 8; ++i)
    {
        SURFACE_RESPONSE *surface = &race_tuning.surfaces[i];
        surface->roughness = (sint16)((factors[i].roughness << 12) / 100);
        surface->grip = (sint16)((factors[i].grip << 12) / 100);
        surface->rolling_drag = (factors[i].rolling_drag << 12) / 10;
    }
    race_tuning.steering_gain = 100 << 12;
    race_tuning.steering_damping = 5 << 12;
    race_tuning.steering_return = 50 << 12;
    race_tuning.throttle_base = 4096;
    race_tuning.throttle_gain = 2048;
    race_tuning.brake_limit[0] = 3276;
    race_tuning.brake_limit[1] = 3276;
    return race_tuning.brake_limit[1];
}

/* GTMAIN.EXE 800592D8 */
uint32 race_tuning_initialize(void)
{
    race_engine_tuning_initialize();
    for (uint32 i = 0; i < 4; ++i)
    {
        const AI_PERCENTAGES *settings = &race_tuning.settings.ai[i];
        DRIVING_PROFILE *profile = &race_tuning.profiles[i];
        profile->steering = (sint16)((settings->steering << 12) / 100);
        profile->near_distance = (uint32)settings->near_distance << 16;
        profile->far_distance = (uint32)settings->far_distance << 16;
        profile->speed_scale = (sint16)int64_divide(0x1000000, 2276 * settings->speed_range, 0x800593C0);
        profile->braking = (sint16)((settings->braking << 12) / 100);
        profile->speed = (sint16)((settings->speed << 12) / 100);
        profile->offset = 1138 * (settings->offset - 100);
        profile->throttle_cut = (sint16)((settings->throttle_cut << 12) / 100);
        profile->brake_gain = (sint16)((settings->brake_gain << 12) / 100);
    }
    for (uint32 i = 0; i < 4; ++i)
    {
        DRIVING_PROFILE *profile = &race_tuning.profiles[i];
        uint32 scale = race_tuning.preset.speed[i];
        if (!race_tuning.preset.additive)
        {
            profile->speed = (sint16)(product_low(profile->speed, scale) / 100);
            profile->offset = product_low(scale, profile->offset) / 100;
        }
        else
        {
            profile->offset += 1138 * (scale - 100);
        }
        profile->braking = (sint16)(product_low(profile->braking, race_tuning.preset.braking[i]) / 100);
    }
    if (race_tuning.preset.wear.maximum && race_tuning.preset.wear.transition < (uint32)race_tuning.preset.wear.maximum && race_tuning.preset.wear.transition_grip < race_tuning.preset.wear.grip && race_tuning.preset.wear.threshold < race_tuning.preset.wear.grip)
    {
        uint32 percentage = race_tuning.preset.wear.grip << 12;
        tire_wear.maximum = race_tuning.preset.wear.maximum * 10000;
        sint32 difference = (100u - race_tuning.preset.wear.threshold) << 12;
        uint32 c = race_tuning.preset.wear.loss << 12, d = race_tuning.preset.wear.transition;
        tire_wear.minimum = -race_tuning.preset.wear.minimum * 10000;
        tire_wear.transition = d * 10000;
        uint32 e = race_tuning.preset.wear.transition_grip << 12;
        tire_wear.peak_grip = percentage / 100;
        tire_wear.threshold = difference / 100;
        tire_wear.loss = c / 100;
        tire_wear.transition_grip = e / 100;
    }
    else
    {
        tire_wear = (TIRE_WEAR){0};
    }
    uint32 frequency = race_session.tick_rate;
    for (uint32 row = 0; row < 2; ++row)
    {
        const DRIVER_SETTINGS *driver = &race_tuning.settings.drivers[row];
        for (uint32 column = 0; column < 6; ++column)
        {
            sint32 denominator = product_low(driver->duration[column], frequency);
            sint32 quotient = divide_guarded(409600, denominator, 0x80059870 + column * 76);
            race_tuning.step[row][column] = (uint16)quotient;
        }
        for (uint32 column = 0; column < 6; ++column)
        {
            if ((sint16)race_tuning.step[row][column] >= 4097)
                race_tuning.step[row][column] = 4096;
        }
    }
    return 0;
}

/* GTMAIN.EXE 80051E3C */
void race_assist_preset(uint32 preset)
{
    if (preset == 1)
        race_tuning.preset.wear = (WEAR_PRESET){35, 25, 13, 5, 10, 30, 15};
    else if (preset == 2)
        race_tuning.preset.wear = (WEAR_PRESET){18, 25, 13, 3, 10, 15, 15};
    else
        race_tuning.preset.wear = (WEAR_PRESET){0};
}

/* GTMAIN.EXE 80061428 */
uint32 race_vehicle_bounds_update(VEHICLE_DYNAMICS *car)
{
    uint32 angle = car->yaw;
    uint32 length = car->parameters.front;
    uint32 s = angle_sin(angle);
    uint32 selector = car->bounds_index;
    uint32 c = angle_cos(angle);
    uint32 forward_x = 0u - fixed_product(s, length);
    uint32 forward_z = fixed_product(c, car->parameters.front);
    uint32 rear_length = car->parameters.rear;
    sint32 rear_product = product_low(s, rear_length);
    uint32 rear_x = -(rear_product / 4096);
    if (rear_product < 0)
        rear_length = car->parameters.rear;
    uint32 rear_z = fixed_product(c, rear_length);
    uint32 first_half = fixed_product(((sint16)car->parameters.width), c) / 2;
    uint32 second_half = fixed_product(((sint16)car->parameters.width), s) / 2;
    VEHICLE_CORNER *bounds = car->bounds[selector];
    bounds[0].x = car->body.position[0] - first_half + forward_x;
    bounds[0].z = car->body.position[1] - second_half + forward_z;
    bounds[1].x = first_half + car->body.position[0] + forward_x;
    bounds[1].z = second_half + car->body.position[1] + forward_z;
    bounds[2].x = car->body.position[0] - first_half - rear_x;
    bounds[2].z = car->body.position[1] - second_half - rear_z;
    bounds[3].x = first_half + car->body.position[0] - rear_x;
    uint32 result = car->body.position[1];
    bounds[3].z = second_half + result - rear_z;
    return result;
}

/* GTMAIN.EXE 800615C4 */
uint32 race_vehicle_bounds_copy(VEHICLE_DYNAMICS *car)
{
    uint32 selector = car->bounds_index;
    for (uint32 i = 0; i < 4; ++i)
    {
        car->bounds[1 - selector][i] = car->bounds[selector][i];
    }
    return 0;
}

/* GTMAIN.EXE 80052760 */
sint32 race_vehicle_pose_update(VEHICLE_DYNAMICS *car)
{
    uint32 rear = car->wheels[2].height, front = car->wheels[0].height;
    uint32 first = fixed_product(rear - front, ((sint16)car->parameters.rear_share));
    uint32 second_rear = car->wheels[3].height, second_front = car->wheels[1].height;
    uint32 second = fixed_product(second_rear - second_front, ((sint16)car->parameters.rear_share));
    uint32 first_height = first + car->wheels[0].height;
    uint32 x = car->body.position[0], z = car->body.position[1];
    uint32 front_sum = car->wheels[0].height + car->wheels[1].height;
    car->ground.position[0] = x;
    uint32 second_height = second + car->wheels[1].height;
    car->ground.position[1] = z;
    car->ground.position[2] = (sint32)(first_height + second_height) / 2;
    car->road_pitch = (uint16)angle_atan_wide((sint32)(front_sum - (car->wheels[2].height + car->wheels[3].height)) / 2, ((sint16)car->parameters.wheelbase));
    sint32 roll = angle_atan_wide(first_height - second_height, ((sint16)car->parameters.track));
    car->road_roll = (uint16)roll;
    return race_basis_set(&car->ground, (sint16)car->road_pitch, (sint16)roll, (sint16)car->yaw);
}

/* GTMAIN.EXE 80051D30 */
sint32 race_vehicle_initialization_finish(void)
{
    race_event_tables_reset();
    race_speed_tables_reset();
    race_positions_init(race_session.vehicles, race_roster.active_count);
    race_positions_sort(race_session.vehicles, race_roster.active_count);
    sint32 count = race_roster.active_count;
    if (count <= 0)
        return count;
    uint32 index = 0;
    do
    {
        VEHICLE_DYNAMICS *car = &race_session.vehicles[index].dynamics;
        car->slot = (uint8)index;
        uint32 ai_default = race_ai_default(index);
        sint16 throttle = car->throttle_limit;
        car->pit_slot = (uint8)ai_default;
        if (throttle == -1)
        {
            XASSERT(car->rank >= 1 && car->rank <= ROSTER_CAPACITY);
            car->throttle_limit = 4096;
        }
        count = race_roster.active_count;
        ++index;
    } while ((sint32)index < count);
    return 0;
}
