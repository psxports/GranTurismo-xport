#include "game_state.h"
#include "game_services.h"

static sint32 specification_fp64(sint64 product)
{
    return (sint32)(product / 4096);
}

static sint32 specification_fp32(uint32 first, uint32 second)
{
    return (sint32)(first * second) / 4096;
}

static sint32 specification_magic(uint32 input, uint32 multiplier, uint32 shift, uint32 add_input, uint32 correct_sign)
{
    uint32 high = (uint32)((uint64)((sint64)(sint32)input * (sint32)multiplier) >> 32);
    if (add_input)
        high += input;
    return (sint32)((uint32)((sint32)high >> shift) - (correct_sign ? (uint32)((sint32)input >> 31) : 0));
}

static sint32 specification_div32(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        arithmetic_failure(7);
    if (denominator == -1 && numerator == 0x80000000)
        arithmetic_failure(6);
    return (sint32)numerator / denominator;
}

static void specification_suspension_curve(SPRING_PARAMETERS *destination, const uint8 *source, uint32 original_link)
{
    uint32 a;
    uint32 b;
    sint32 delta;
    sint64 product;
    destination->stiffness = specification_fp64((sint64)source[0] * 16056400);
    destination->speed[0] = ((uint32)source[4] << 12) / 100;
    destination->speed[1] = ((uint32)source[8] << 12) / 100;
    destination->limit[0] = ((uint32)source[6] << 12) / 100;
    destination->limit[1] = ((uint32)source[10] << 12) / 100;
    destination->damping[0] = specification_fp32(802820, source[5]);
    destination->damping[1] = specification_fp32(802820, source[9]);
    destination->peak[0] = specification_fp32(802820, source[7]);
    a = destination->damping[0];
    destination->peak[1] = specification_fp32(802820, source[11]);
    b = (uint32)int64_divide((sint64)(sint32)a * 4096, (sint32)destination->speed[0], original_link);
    a = destination->damping[1];
    destination->rate[0] = b;
    b = (uint32)int64_divide((sint64)(sint32)a * 4096, (sint32)destination->speed[1], original_link + 48);
    product = (sint64)(sint32)destination->rate[0] * (sint32)destination->speed[0];
    destination->rate[1] = b;
    a = specification_fp64(product);
    product = (sint64)(sint32)destination->rate[1] * (sint32)destination->speed[1];
    destination->damping[0] = a;
    a = destination->peak[0];
    b = destination->damping[0];
    destination->damping[1] = specification_fp64(product);

    b = (uint32)int64_divide((sint64)(sint32)(a - b) * 4096, (sint32)(destination->limit[0] - destination->speed[0]), original_link + 232);
    delta = destination->peak[1] - destination->damping[1];
    destination->slope[0] = b;
    b = (uint32)int64_divide((sint64)delta * 4096, (sint32)(destination->limit[1] - destination->speed[1]), original_link + 296);
    product = (sint64)(sint32)(destination->limit[0] - destination->speed[0]) * (sint32)destination->slope[0];
    destination->slope[1] = b;
    a = specification_fp64(product);
    product = (sint64)(sint32)(destination->limit[1] - destination->speed[1]) * (sint32)destination->slope[1];
    destination->peak[0] = destination->damping[0] + a;
    destination->peak[1] = destination->damping[1] + specification_fp64(product);
    destination->anti_roll = specification_fp32(1605640, source[1]);
    destination->quadratic = specification_fp32(16056400, source[2]);
    destination->mass = source[3];
    destination->weight = 160564 * source[3] / 16384;
}

/* GTMAIN.EXE 8004F030 */
void race_specification_initialize(VEHICLE_PARAMETERS *destination, CAR_SPECIFICATION *specification, sint32 body, uint32 enabled, uint8 transmission)
{
    CAR_SPECIFICATION *s = specification;
    uint8 *source;
    VEHICLE_PARAMETERS *d = destination;
    uint32 i;
    uint32 j;
    uint32 count;
    uint32 old;
    uint32 first_weight;
    uint32 second_weight;
    sint32 sum;
    sint32 value;
    sint32 other;
    sint32 half;
    sint32 weight;
    sint32 strength;
    sint32 slope;
    sint32 axle;
    uint32 numerator;
    sint64 product;
    race_car_kind_set(d, transmission);
    if (body != 4)
    {
        d->front = s->marker_z * 4096 / 1000;
        d->rear = s->marker_x * 4096 / 1000;
        value = s->wheelbase * 4096 / 1000;
        d->wheelbase = (uint16)value;
        half = (sint16)value * s->distribution / 100;
        old = d->wheelbase;
        d->rear_distance = (uint16)half;
        d->front_distance = (uint16)(old - half);
        weight = (uint32)s->distribution << 12;
        first_weight = d->rear;
        half = (((sint16)d->rear_distance) - ((sint16)d->front_distance)) / 2;
        old = d->front;
        d->center_shift = half;
        second_weight = d->center_shift;
        d->front = old - half;
        d->rear = first_weight + second_weight;
        d->front_share = (uint16)(weight / 100);
        d->rear_share = (uint16)(4096 - weight / 100);
        d->width = (uint16)(s->width * 4096 / 1000);
        d->half_track[0] = (uint16)(s->track[0] * 4096 / 2000);
        value = s->track[1] * 4096 / 2000;
        d->half_track[1] = (uint16)value;
        d->track = (uint16)(d->half_track[0] + (uint32)value);
        d->height = (uint16)(s->height * 4096 / 1000);
    }
    else
    {
        d->front = 40960;
        d->rear = 40960;
        d->wheelbase = 16384;
        old = d->wheelbase;
        d->rear_distance = 8192;
        d->front_share = 2048;
        d->rear_share = 2048;
        d->width = 14745;
        d->half_track[0] = 7372;
        d->half_track[1] = 7372;
        d->center_shift = 0;
        d->height = 8192;
        value = (sint16)old / 2;
        old = d->half_track[0];
        d->front_distance = (uint16)value;
        d->track = (uint16)(old + 7372);
    }
    race_engine_curve_initialize(s, &d->engine, enabled);
    race_transmission_initialize(s, &d->gearbox, &d->engine);
    for (j = 0; j < 2; ++j)
    {
        source = s->steering[j];
        CURVE16 *output = &d->cornering[j];
        if (source[0] > 8)
            game_failure("cornering samples", source[0]);

        count = source[0];
        source[1] = 0;
        source[9] = 0;
        for (i = 0; i < count; ++i)
        {
            value = specification_magic((uint32)source[1 + i] << 10, 0x80808081, 7, 1, 0);
            output->x[i] = (uint16)value;
            value = specification_magic((uint32)source[9 + i] << 12, 0x51EB851F, 6, 0, 0);
            output->y[i] = (uint16)value;
            count = source[0];
        }
        output->count = source[0];
    }
    value = (sint16)race_steering_peak(d);
    d->steering_peak = (uint16)value;
    if (value >= 342)
        d->steering_peak = 341;
    race_specification_curves_build(s->traction[0] + 1, s->traction[0] + 7, s->traction[0] + 13, s->traction_extra[0], s->traction[0][0], s->traction[1] + 1, s->traction[1] + 7, s->traction[1] + 13, s->traction_extra[1], s->traction[1][0], &d->traction[0]);
    race_specification_curves_build(s->traction[2] + 1, s->traction[2] + 7, s->traction[2] + 13, s->traction_extra[2], s->traction[2][0], s->traction[3] + 1, s->traction[3] + 7, s->traction[3] + 13, s->traction_extra[3], s->traction[3][0], &d->traction[1]);
    for (j = 0; j < 2; ++j)
    {
        source = s->slip[j];
        CURVE16 *output = &d->slip[j];
        if (source[0] > 6)
            game_failure("slip samples", source[0]);

        count = source[0];
        source[1] = 0;
        source[7] = 0;
        for (i = 0; i < count; ++i)
        {
            value = 1138 * source[1 + i] / 8;
            if (value > 32767)
                value = 32767;
            output->x[i] = (uint16)value;
            old = s->tire_scale[j];
            old *= source[7 + i];
            value = specification_magic(old << 12, 0xDB4F5D05, 16, 1, 0);
            output->y[i] = (uint16)value;
            count = source[0];
        }
        output->count = source[0];
    }
    first_weight = s->grip[0];
    second_weight = s->grip[1];
    value = first_weight - 175;
    strength = specification_magic((uint32)value << 12, 0x51EB851F, first_weight >= 175 ? 4 : 5, 0, 1) + 4096;
    if (strength < 512)
        strength = 512;
    d->lateral_wear[0] = (uint16)(strength * 8 / 100);
    d->longitudinal_wear[0] = (uint16)(strength * 35 / 100);
    old = s->grip[1];
    value = old - 175;
    strength = specification_magic((uint32)value << 12, 0x51EB851F, old >= 175 ? 4 : 5, 0, 1) + 4096;
    if (strength < 512)
        strength = 512;
    d->lateral_wear[1] = (uint16)(strength * 8 / 100);
    d->longitudinal_wear[1] = (uint16)(strength * 35 / 100);
    old = s->grip_scale[0];
    count = s->grip_scale[1];
    if (!old)
        old = 100;
    if (!count)
        count = 100;
    first_weight = (sint32)((first_weight << 12) / 100 * old) / 100;
    second_weight = (sint32)((second_weight << 12) / 100 * count) / 100;
    sum = first_weight + second_weight;
    if (body == 2)
    {
        old = s->drivetrain;
        if (old >= 4)
            game_failure("drivetrain weight index", old);
        first_weight = (sint32)(first_weight * race_tuning.preset.front[old]) / 100;
        second_weight = (sint32)(second_weight * race_tuning.preset.rear[old]) / 100;
        sum = first_weight + second_weight;
    }
    d->grip_acceleration = specification_fp64((sint64)(sum / 2) * 40141);
    value = specification_magic(((uint32)s->tire_scale[0] + s->tire_scale[1]) << 12, 0x1B4E81B5, 6, 0, 0);
    d->tire_acceleration = specification_fp64((sint64)value * 40141);
    for (j = 0; j < 2; ++j)
    {
        source = s->response[j];
        CURVE32 *output = &d->response[j];
        if (source[0] > 4)
            game_failure("response samples", source[0]);
        count = source[0];
        source[1] = 0;
        for (i = 0; i < count; ++i)
        {
            value = specification_fp32(1605640, source[1 + i]);
            product = (sint64)(sint32)(j ? second_weight : first_weight) * value;
            output->x[i] = value;
            value = specification_magic((uint32)source[5 + i] << 12, 0x51EB851F, 6, 0, 0);
            output->y[i] = specification_fp64((sint64)value * specification_fp64(product));
            count = source[0];
        }
        output->count = source[0];
    }
    for (j = 0; j < 2; ++j)
    {
        source = s->damping[j];
        CURVE16 *output = &d->damping[j];
        if (source[0] > 4)
            game_failure("damping samples", source[0]);
        count = source[0];
        source[1] = 0;
        for (i = 0; i < count; ++i)
        {
            value = specification_magic(227 * source[1 + i], 0x80808081, 7, 1, 1);
            output->x[i] = (uint16)value;
            value = specification_magic((uint32)source[5 + i] << 12, 0x51EB851F, 6, 0, 0);
            output->y[i] = (uint16)value;
            count = source[0];
        }
        output->count = source[0];
    }
    axle = specification_fp64(((sint16)d->width) * (sint16)d->height);
    for (i = 0; i < 3; ++i)
    {
        value = specification_magic((uint32)(uint8)(i ? s->clutch[i - 1] : s->resistance[2]) << 12, 0x51EB851F, 5, 0, 0);
        value = specification_fp64((sint64)((sint32)race_tuning.aero_scale / 2) * value);
        d->aero[i] = specification_fp64((sint64)axle * value);
    }
    d->aero[0] += (sint32)(d->aero[2] + d->aero[1]) / 10;
    d->braking[0] = specification_fp32(1605640, s->resistance[0]);
    d->braking[1] = specification_fp32(1605640, s->resistance[1]);
    d->handbrake = specification_fp32(1605640, s->resistance[3]);
    d->brake_assist[0] = ((uint32)s->brakes[0] ? (sint32)(160 - (uint32)s->brakes[0]) : 70) * 4096 / 10;
    d->brake_assist[1] = ((uint32)s->brakes[1] ? (sint32)(160 - (uint32)s->brakes[1]) : 70) * 4096 / 10;
    d->alignment[0] = (uint16)specification_magic((uint32)s->alignment[0] << 12, 0xB60B60B7, 8, 1, 0);
    d->alignment[1] = (uint16)specification_magic((uint32)s->alignment[1] << 12, 0xB60B60B7, 8, 1, 0);
    d->axle_angle = (uint16)specification_magic(40960 * s->axle_mode, 0xB60B60B7, 8, 1, 0);
    if (s->steering_count > 6)
        game_failure("steering samples", s->steering_count);
    for (i = 0; i < s->steering_count; ++i)
    {
        d->steering.x[i] = (uint16)((uint32)s->steering_input[i] << 7);
        d->steering.y[i] = (uint16)specification_magic((uint32)s->steering_output[i] << 12, 0x91A2B3C5, 10, 1, 0);
    }
    d->steering.count = s->steering_count;
    value = specification_magic((uint32)s->camber[0] << 12, 0xB60B60B7, 8, 1, 1);
    d->camber[0] = (uint16)(-value / 10);
    value = specification_magic((uint32)s->camber[1] << 12, 0xB60B60B7, 8, 1, 1);
    d->camber[1] = (uint16)(-value / 10);
    old = (uint32)int64_divide(2670592, 400 * s->inertia[0], 0x800502E0);
    half = (sint16)d->front_distance;
    d->yaw_inertia = old;
    old = (uint32)int64_divide((sint64)half * 4096, 400 * s->inertia[1], 0x80050328);
    half = (sint16)d->rear_distance;
    d->inertia[0][0] = old;
    old = (uint32)int64_divide((sint64)half * 4096, 400 * s->inertia[1], 0x80050370);
    half = (sint16)d->half_track[0];
    d->inertia[0][1] = old;
    old = (uint32)int64_divide((sint64)half * 4096, 400 * s->inertia[2], 0x800503B8);
    half = (sint16)d->half_track[1];
    d->inertia[1][0] = old;
    d->inertia[1][1] = (uint32)int64_divide((sint64)half * 4096, 400 * s->inertia[2], 0x80050400);
    specification_suspension_curve(&d->spring[0], s->suspension[0], 0x800505F4);
    specification_suspension_curve(&d->spring[1], s->suspension[1], 0x80050A6C);
    value = specification_magic((uint32)s->ride_height[0] << 12, 0x10624DD3, 6, 0, 0);
    d->ride_height[0] = (uint16)value;
    value = (sint16)d->ride_height[0] * (sint16)d->front_share;
    d->ride_height[1] = (uint16)specification_magic((uint32)s->ride_height[1] << 12, 0x10624DD3, 6, 0, 0);
    d->ground_clearance = (uint16)(value / 4096 + (sint16)d->ride_height[1] * (sint16)d->rear_share / 4096);
    value = (5 * s->balance - 150) * 4096 / 1000;
    if (value & 32768)
        value = 0;
    numerator = (sint32)(((uint32)value + d->ground_clearance) << 16) >> 4;
    half = specification_div32(numerator, ((sint16)d->track));
    other = specification_div32(numerator, ((sint16)d->wheelbase));
    d->roll_transfer = (uint16)(half / 2);
    d->pitch_transfer = (uint16)(other / 2);
    d->mass = s->mass * 4;
    old = (uint32)int64_divide(16777216, (sint32)d->mass, 0x80050E6C);
    product = (sint64)(sint32)d->mass * 40141;
    d->inverse_mass = old;
    first_weight = d->spring[0].mass;
    second_weight = d->spring[1].mass;
    d->weight = specification_fp64(product);
    axle = d->mass - 2 * (first_weight + second_weight);
    d->inverse_sprung_mass = ((uint32)int64_divide(16777216, axle, 0x80050ED4));
    value = specification_fp64((sint64)axle * 40141);
    d->axle_weight[0] = specification_fp64((sint64)value * ((sint16)d->front_share));
    value = specification_fp64((sint64)axle * 40141);
    product = (sint64)value * ((sint16)d->rear_share);
    weight = specification_div32((uint32)axle << 12, d->mass);
    value = specification_fp32(weight, ((sint16)d->roll_transfer));
    d->axle_weight[1] = specification_fp64(product);
    other = specification_fp32(weight, ((sint16)d->pitch_transfer));
    d->roll_transfer = (uint16)value;
    value = d->axle_weight[0];
    d->pitch_transfer = (uint16)other;
    old = (uint32)int64_divide((sint64)(value / 2) * 4096, (sint32)d->spring[0].stiffness, 0x800510E4);
    value = d->axle_weight[1];
    d->spring[0].compression = (uint16)(0 - old);
    old = (uint32)int64_divide((sint64)(value / 2) * 4096, (sint32)d->spring[1].stiffness, 0x80051124);
    slope = d->spring[0].quadratic;
    d->spring[1].compression = (uint16)(0 - old);
    for (j = 0; j < 2; ++j)
    {
        SPRING_PARAMETERS *spring = &d->spring[j];
        if (j)
            slope = spring->quadratic;
        if (slope)
        {
            strength = spring->stiffness;
            value = 0 - d->axle_weight[j];
            value /= 2;
            numerator = specification_fp64((sint64)strength * strength);
            old = numerator - 4u * specification_fp64((sint64)slope * value);
            /* Use the canonical square root with the existing shared LZ binding */
            old = fixed_sqrt(old, 6);
            old -= strength;
            old = (uint32)int64_divide((sint64)old * 4096, (sint32)(slope * 2u), j ? 0x800512B4 : 0x800511E8);
            spring->compression = (uint16)(0 - old);
        }
    }
    value = d->spring[0].weight;
    half = d->spring[0].stiffness;
    old = d->ride_height[0];
    first_weight = d->spring[0].compression;
    other = d->gearbox.radius[1];
    d->spring[0].hub_height = (uint16)(d->gearbox.radius[0] - old + first_weight);
    d->spring[1].hub_height = (uint16)(d->gearbox.radius[1] - d->ride_height[1] + d->spring[1].compression);
    second_weight = d->spring[1].hub_height - (uint32)other;
    d->spring[0].minimum = (uint16)(d->spring[0].hub_height - d->gearbox.radius[0]);
    d->spring[1].minimum = (uint16)second_weight;
    old = (uint32)int64_divide((sint64)value * 4096, half, 0x80051338);
    value = d->spring[1].weight;
    d->spring[0].maximum = (uint16)old;
    d->spring[1].maximum = (uint16)int64_divide((sint64)value * 4096, (sint32)d->spring[1].stiffness, 0x80051368);
    race_force_parameters_initialize(d, enabled);
}

static sint32 parameters_fp64(sint64 value)
{
    return (sint32)(value / 4096);
}

static sint32 parameters_magic(uint32 input, uint32 multiplier, uint32 shift, uint32 add, uint32 correction)
{
    uint32 high = (uint32)((uint64)((sint64)(sint32)input * (sint32)multiplier) >> 32);
    if (add)
        high += input;
    return (sint32)((uint32)((sint32)high >> shift) - (correction ? (uint32)((sint32)input >> 31) : 0));
}

static sint32 parameters_div(uint32 numerator, sint32 denominator)
{
    if (!denominator)
        arithmetic_failure(7);
    if (denominator == -1 && numerator == 0x80000000)
        arithmetic_failure(6);
    return (sint32)numerator / denominator;
}

/* GTMAIN.EXE 8004EBE8 */
void race_specification_curves_build(uint8 *source_x, uint8 *source_y, uint8 *source_z, uint8 *source_extra, sint32 count, uint8 *source_a, uint8 *source_b, uint8 *source_c, uint8 *source_d, sint32 secondary_count, TRACTION_PARAMETERS *traction)
{
    sint32 i, maximum = 0, position, value;
    if (count < 1 || count > 6 || secondary_count < 1 || secondary_count > 6)
        game_failure("traction samples", (uint32)count);
    CURVE16 *grip = &traction->grip;
    source_x[0] = 0;
    source_y[0] = 0;
    source_a[0] = 0;
    source_b[0] = 0;
    traction->drive_peak = 0;
    for (i = 0; i < count; ++i)
    {
        position = count - (uint32)i - 1;
        value = parameters_magic((0u - source_x[i]) << 12, 0x80808081, 7, 1, 1);
        grip->x[position] = (uint16)value;
        value = parameters_magic((uint32)source_y[i] << 12, 0x51EB851F, 6, 0, 1);
        grip->y[position] = (uint16)value;
        value = (sint16)value;
        if (maximum < value)
        {
            maximum = value;
            traction->drive_peak = grip->x[position];
        }
        value = parameters_magic((uint32)source_z[i] << 12, 0x51EB851F, 6, 0, 0);
        traction->slip_limit[position] = (uint16)value;
        value = parameters_magic((uint32)source_extra[i] << 12, 0x51EB851F, 6, 0, 0);
        traction->drag[position] = (uint16)value;
    }
    if (count > 0)
        maximum = 0;
    traction->brake_peak = 0;
    for (i = 0; i < secondary_count; ++i)
    {
        position = count + (uint32)i - 1;
        value = parameters_magic((uint32)source_a[i] << 12, 0x80808081, 7, 1, 0);
        grip->x[position] = (uint16)value;
        value = parameters_magic((uint32)source_b[i] << 12, 0x51EB851F, 6, 0, 1);
        grip->y[position] = (uint16)value;
        value = (sint16)value;
        if (maximum < value)
        {
            maximum = value;
            traction->brake_peak = grip->x[position];
        }
        value = parameters_magic((uint32)source_c[i] << 12, 0x51EB851F, 6, 0, 0);
        traction->slip_limit[position] = (uint16)value;
        value = parameters_magic((uint32)source_d[i] << 12, 0x51EB851F, 6, 0, 0);
        traction->drag[position] = (uint16)value;
    }
    grip->count = (uint16)(count + secondary_count - 1);
}

/* GTMAIN.EXE 8005BF54 */
sint32 race_steering_peak(VEHICLE_PARAMETERS *parameters)
{
    sint32 maximum = 0, best = 90, degree, angle, value;
    for (degree = -45; degree < 46; ++degree)
    {
        angle = degree * 4096 / 360;
        value = race_steering_curve(&parameters->cornering[0], angle);
        value = parameters_fp64((sint64)angle_cos(angle) * value);
        if (maximum < value)
        {
            maximum = value;
            best = degree;
        }
    }
    return best * 4096 / 360;
}

/* GTMAIN.EXE 8005E9B4 */
void race_engine_curve_initialize(CAR_SPECIFICATION *specification, ENGINE_PARAMETERS *curve, uint32 enabled)
{
    CAR_SPECIFICATION *s = specification;
    ENGINE_PARAMETERS *d = curve;
    uint32 old, i;
    sint32 value;
    uint32 numerator;
    sint32 denominator;
    sint32 argument;
    d->idle = (uint16)(10 * s->idle);
    if (s->samples < 2 || s->samples > 16)
        game_failure("engine samples", s->samples);
    if (!s->cutoff)
        s->cutoff = s->rpm[s->samples - 1];
    d->cutoff = (uint16)(100 * s->cutoff);
    if (!s->torque[s->samples - 1])
        s->torque[s->samples - 1] = s->torque[s->samples - 2];
    for (i = 0; i < s->samples; ++i)
    {
        old = 409600 * s->rpm[i];
        d->torque.x[i] = parameters_magic(old, 0x88888889, 5, 1, 1);
        old = (sint32)(160564u * s->torque[i]) / 4096 * s->engine_scale;
        d->torque.y[i] = parameters_magic(old, 0x68DB8BAD, 12, 0, 1);
    }
    d->torque.count = s->samples;
    d->drag = ((uint32)int64_divide(160564 * s->engine_limit / 4096 * 4096, ((sint32)d->torque.x[s->samples - 1]), 0x8005EBE8));
    race_engine_boost_initialize(s, d);
    for (i = 0; (sint32)i < (sint16)d->torque.count; ++i)
    {
        argument = (sint16)(100 * s->rpm[i]);
        numerator = race_engine_boost_limit(d, (sint16)argument, (sint16)argument);
        denominator = race_engine_boost_curve(d, (sint16)argument, (sint16)argument);
        value = parameters_div(numerator << 12, denominator);
        d->torque.y[i] = parameters_fp64((sint64)value * (sint32)d->torque.y[i]);
    }
}

/* GTMAIN.EXE 8004E9D8 */
void race_force_parameters_initialize(VEHICLE_PARAMETERS *parameters, uint32 enabled)
{
    VEHICLE_PARAMETERS *d = parameters;
    uint32 old;
    sint32 speed, value, first, second;
    speed = parameters_magic((uint32)d->engine.cutoff << 12, 0x88888889, 5, 1, 1);
    old = (uint32)int64_divide((sint64)speed * 4096, ((sint32)d->gearbox.speed_ratio[d->gearbox.count]), 0x8004EA54);
    speed = d->mass;
    value = d->gearbox.drive;
    d->top_speed = old;
    if (!value)
        speed += (uint32)(sint16)d->gearbox.rotating_mass[0];
    else if (value == 1)
        speed += (uint32)(sint16)d->gearbox.rotating_mass[1];
    first = parameters_fp64((sint64)((sint32)d->braking[0]) * (sint16)d->gearbox.inverse_radius[0]);
    second = parameters_fp64((sint64)((sint32)d->braking[1]) * (sint16)d->gearbox.inverse_radius[1]);
    d->stopping_scale = (uint32)int64_divide((sint64)speed * 4096, ((sint32)(2 * (first + (uint32)second))), 0x8004EBC4);
    if (enabled)
        race_top_speed_initialize(d);
}

/* GTMAIN.EXE 80057FD4 */
void race_transmission_initialize(CAR_SPECIFICATION *specification, GEARBOX *transmission, ENGINE_PARAMETERS *engine_curve)
{
    CAR_SPECIFICATION *s = specification;
    GEARBOX *d = transmission;
    ENGINE_PARAMETERS *e = engine_curve;
    uint32 kind, mode, i;
    sint32 value;
    sint32 first;
    sint32 inverse_first;
    sint32 inverse_second;
    uint32 factor = 0;
    sint32 maximum;
    sint32 denominator;
    sint32 result;
    sint64 product;
    if (!s->gear_count || s->gear_count > 7)
        game_failure("transmission gears", s->gear_count);
    kind = s->drivetrain;
    if (!kind || kind == 3)
    {
        d->drive = 0;
        d->rear_drive = 1;
        d->split = 0;
    }
    else if (kind == 1)
    {
        d->drive = 1;
        d->rear_drive = 0;
        d->split = 0;
    }
    else if (kind == 2)
    {
        mode = s->drive_mode;
        if (!mode)
        {
            d->drive = 2;
            d->rear_drive = 0;
        }
        else if (mode < 3)
        {
            d->drive = 3;
            d->rear_drive = 1;
        }
        else if (mode == 3)
        {
            d->drive = 4;
            d->rear_drive = 1;
        }
        /* Other original modes retain the incoming destination bytes */
        d->split = ((uint32)s->torque_split << 12) / 100;
    }
    d->count = s->gear_count;
    for (i = 0; i <= d->count; ++i)
    {
        product = (sint64)s->gears[i] * s->final_drive * 4096;
        d->ratio[i] = (uint32)int64_divide(product, 1000000, 0x80058194);
    }
    value = (40960 * s->rim[0] + 20480) / 1000;
    d->rim[0] = (uint16)value;
    d->radius[0] = (uint16)(1040384 * s->tire_width[0] / 20000 + (sint16)value * 5 * s->aspect[0] / 100);
    inverse_first = parameters_div(16777216, (sint16)d->radius[0]);
    value = (40960 * s->rim[1] + 20480) / 1000;
    d->rim[1] = (uint16)value;
    d->radius[1] = (uint16)(1040384 * s->tire_width[1] / 20000 + (sint16)value * 5 * s->aspect[1] / 100);
    inverse_second = parameters_div(16777216, (sint16)d->radius[1]);
    d->inverse_radius[0] = (uint16)inverse_first;
    d->inverse_radius[1] = (uint16)inverse_second;
    for (i = 0; i < 2; ++i)
    {
        value = s->tire_radius[i] - 12;
        if (value <= 0)
            value = 1;
        d->inertia[i] = (uint16)value;
    }
    kind = d->drive;
    d->inverse_loss = parameters_div(267059200, 4 * s->loss);
    if (kind == 0 || kind == 3 || kind == 4)
        factor = (sint16)d->inertia[1];
    else if (kind == 1 || kind == 2)
        factor = (sint16)d->inertia[0];
    factor <<= 10;
    for (i = 0; i <= d->count; ++i)
    {
        value = d->ratio[i];
        value = parameters_fp64((sint64)((uint32)s->loss << 12) * value);
        denominator = factor + value / 100;
        d->inverse_inertia[i] = (uint32)int64_divide(16777216, denominator, 0x800584AC);
    }
    for (i = 0; i < 2; ++i)
    {
        value = (sint16)d->inverse_radius[i];
        first = (sint16)d->inertia[i];
        value = parameters_fp64((sint64)value * value);
        d->rotating_mass[i] = (uint16)parameters_fp64((sint64)first * value);
    }
    d->launch_rpm = (uint16)(10 * s->transmission_rate);
    d->shift_rpm[0] = (uint16)(100 * s->redline);
    maximum = 0;
    for (i = 0; (sint32)i < (sint16)e->torque.count; ++i)
    {
        value = e->torque.x[i];
        value = race_curve32(&e->torque, value);
        if (maximum < value)
            maximum = value;
    }
    d->peak_torque = (uint16)((sint32)(maximum * 15u) / 10);
    d->torque_limit = (uint16)(160564 * s->torque_limit / 4096);
    for (i = 0; i <= d->count; ++i)
    {
        mode = d->drive;
        if (mode == 0 || mode == 3 || mode == 4)
            first = (sint16)d->radius[1];
        else if (mode == 1 || mode == 2)
            first = (sint16)d->radius[0];
        else
            continue;
        value = d->ratio[i];
        denominator = (sint32)(first * 25736u) / 4096;
        d->speed_ratio[i] = (uint32)int64_divide((sint64)value * 4096, denominator, 0x800587A4);
    }

    if (e->idle >= (sint32)(d->launch_rpm - 500u))
        d->launch_rpm = (uint16)(e->idle + 500);

    if (d->shift_rpm[0] >= (sint32)(e->cutoff - 500u))
        d->shift_rpm[0] = (uint16)(e->cutoff - 500);
    for (i = 1; i < d->count; ++i)
    {
        d->shift_rpm[i] = d->shift_rpm[0];
        value = ((uint32)d->shift_rpm[0] << 12) / 60;

        result = (sint32)int64_divide((sint64)((sint32)d->ratio[i + 1]) * 4096, ((sint32)d->ratio[i]), 0x8005888C);
        value = parameters_fp64((sint64)value * result);
        value = (sint32)(value * 60u) / 4096;
        if (d->launch_rpm + 1000 >= value)
            d->shift_rpm[6 + i] = (uint16)(d->launch_rpm + 500);
        else
            d->shift_rpm[6 + i] = (uint16)(value - 500u);
    }
}
