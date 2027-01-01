#include "game_state.h"
#include "game_services.h"

static sint32 boost_fixed(sint64 value)
{
    return (sint32)(value / 4096);
}

/* GTMAIN.EXE 8005E6CC */
void race_engine_boost_initialize(CAR_SPECIFICATION *specification, ENGINE_PARAMETERS *engine_curve)
{
    CAR_SPECIFICATION *s = specification;
    ENGINE_PARAMETERS *d = engine_curve;
    uint32 first;
    sint32 center;
    sint32 amplitude;
    sint32 divisor;
    if (!s->boost)
        d->boost = 0;
    else
    {
        d->boost = (uint16)(((uint32)s->boost << 12) / 10);
        if (!s->turbo[0] || !s->turbo[1] || !s->turbo[2])
            d->boost = 0;
    }
    if (!(sint16)d->boost)
    {
        d->amplitude[0] = 0;
        d->response[0] = 0;
        d->curvature[0] = 0;
        d->center[0] = 0;
        d->amplitude[1] = 0;
        d->response[1] = 0;
        d->curvature[1] = 0;
        d->center[1] = 0;
        return;
    }
    d->amplitude[0] = (uint16)(((uint32)s->turbo[1] << 12) / 10);
    d->response[0] = ((uint32)s->turbo[2] << 12) / 10;
    first = 100 * s->turbo[0];
    center = (sint16)first;
    amplitude = (sint16)d->amplitude[0];
    d->center[0] = (uint16)first;
    divisor = boost_fixed((sint64)center * center);
    d->curvature[0] = (uint32)int64_divide((sint64)amplitude * 4096, divisor, 0x8005E868);
    d->amplitude[1] = 0;
    d->response[1] = 0;
    d->center[1] = 0;
    d->curvature[1] = 0;
    first = s->turbo[4];
    if (!(first + s->turbo[5] + s->turbo[3]) || !first || !s->turbo[3] || !s->turbo[5])
        return;
    d->amplitude[1] = (uint16)((first << 12) / 10);
    d->response[1] = ((uint32)s->turbo[5] << 12) / 10;
    first = 100 * s->turbo[3];
    center = (sint16)first;
    amplitude = (sint16)d->amplitude[1];
    d->center[1] = (uint16)first;
    divisor = boost_fixed((sint64)center * center);
    d->curvature[1] = (uint32)int64_divide((sint64)amplitude * 4096, divisor, 0x8005E99C);
}

/* GTMAIN.EXE 8005E5B8 */
sint32 race_engine_boost_curve(ENGINE_PARAMETERS *engine_curve, sint16 first, sint16 second)
{
    sint16 arguments[2] = {first, second};
    uint32 sum = 0, i;
    sint32 amplitude, center, difference;
    for (i = 0; i < 2; ++i)
    {
        amplitude = (sint16)engine_curve->amplitude[i];
        if (!amplitude)
            continue;
        center = (sint16)engine_curve->center[i];
        if (arguments[i] >= 2 * center)
            continue;
        difference = arguments[i] - center;
        sum += amplitude - (uint32)boost_fixed((sint64)((sint32)(difference * (uint32)difference) / 4096) * ((sint32)engine_curve->curvature[i]));
    }
    return sum + 4096;
}

/* GTMAIN.EXE 8005E678 */
sint32 race_engine_boost_limit(ENGINE_PARAMETERS *engine_curve, sint16 first, sint16 second)
{
    sint32 result = race_engine_boost_curve(engine_curve, first, second);
    sint32 limit = (sint16)engine_curve->boost + 4096;
    return limit < result ? limit : result;
}

/* GTMAIN.EXE 8005BE34 */
sint32 race_steering_curve(const CURVE16 *curve, sint32 angle)
{
    sint32 wrapped = race_angle_wrap(angle), value, sign;
    if (wrapped < -1024)
    {
        value = wrapped + 2048u;
        sign = -1;
    }
    else if (wrapped < 0)
    {
        value = 0u - wrapped;
        sign = -1;
    }
    else
    {
        value = wrapped >= 1024 ? (sint32)(2048u - wrapped) : wrapped;
        sign = 1;
    }
    return sign * (sint16)race_curve16(curve, NULL, (sint16)value);
}

/* GTMAIN.EXE 8004E730 */
void race_top_speed_initialize(VEHICLE_PARAMETERS *parameters)
{
    VEHICLE_PARAMETERS *d = parameters;
    uint32 gear = 1, i, speed;
    sint32 bound = boost_fixed((sint64)(sint32)d->top_speed * 14745) >> 12;
    sint32 value, rpm, torque, limit, first, second, force, coefficient;
    for (i = 0; (sint32)i < bound; ++i)
    {
        speed = 1138 * i;
        value = d->gearbox.speed_ratio[gear];
        value = boost_fixed((sint64)(sint32)speed * value);
        rpm = (sint32)(value * 60u) / 4096;
        torque = race_curve32(&d->engine.torque, value);
        value = boost_fixed((sint64)(sint32)d->gearbox.speed_ratio[gear] * 25736);
        limit = boost_fixed((sint64)torque * value);
        race_aero_components(d, speed, &first, &second);
        value = race_curve32(&race_tuning.rolling, speed);
        coefficient = race_tuning.surfaces[0].rolling_drag;
        coefficient = boost_fixed((sint64)value * coefficient);
        force = boost_fixed((sint64)(sint32)(d->weight + first + second) * coefficient);
        force = force - (uint32)race_aero_force(d, speed);
        if (force < limit)
            d->top_speed = speed;
        if (gear < d->gearbox.count && d->gearbox.shift_rpm[gear] < rpm)
            ++gear;
    }
}

/* GTMAIN.EXE 8005BECC */
sint32 race_lateral_drag_curve(const CURVE16 *curve, sint32 speed)
{
    uint32 magnitude;
    sint32 value;
    if (!speed)
        return 0;
    magnitude = (speed < 0 ? 0u - speed : (uint32)speed) >> 3;
    if (magnitude > 32767)
        magnitude = 32767;
    value = (sint16)race_curve16(curve, NULL, magnitude);
    return speed < 0 ? -value : value;
}

/* GTMAIN.EXE 8005CC9C */
sint32 race_lateral_low_speed(sint32 axle_speed, sint32 projected_speed)
{
    sint32 scale, product;
    if (!projected_speed)
        return 0;
    if (projected_speed >= 2276)
        scale = 8192;
    else if (projected_speed < -2275)
        scale = -8192;
    else
    {
        scale = ((sint32)(projected_speed * 117u * 126)) / 4096;
    }
    product = (5690 - (axle_speed < 0 ? 0u - axle_speed : (uint32)axle_speed)) * 2948;
    product = product / 4096 * (uint32)scale;
    return (sint16)(product / 4096);
}

static sint32 dt_div(sint32 a, sint32 b, uint32 owner)
{
    if (!b)
        game_failure("GTMAIN drivetrain BREAK7", owner);
    if ((uint32)a == 0x80000000 && b == -1)
        game_failure("GTMAIN drivetrain BREAK6", owner);
    return a / b;
}

static uint32 dt_mul(sint32 a, sint32 b)
{
    return (uint32)((sint64)a * b / 4096);
}

static uint32 dt_low(sint32 a, sint32 b)
{
    return (sint32)(a * (uint32)b) / 4096;
}

/* GTMAIN.EXE 800675A8 */
sint32 race_engine_torque(VEHICLE_DYNAMICS *c, sint32 time_step)
{
    VEHICLE_PARAMETERS *s = &c->parameters;
    uint32 a;
    if (!(sint16)c->parameters.engine.boost)
        a = ((sint16)c->drive_throttle);
    else
    {
        uint32 target = dt_low((sint16)c->boost_drive, (sint16)c->rpm);
        uint32 i;
        for (i = 0; i < 2; ++i)
        {
            if (s->engine.amplitude[i])
            {
                sint32 value = dt_mul(target - ((sint16)c->turbine[i]), s->engine.response[i]);
                sint32 delta = (sint32)((sint64)value * time_step / 65536);
                c->turbine[i] = (uint16)(c->turbine[i] + (uint32)delta);
                if (delta > 0 && (sint16)c->rpm < (sint16)c->turbine[i] || delta < 0 && (sint16)c->turbine[i] < (sint16)c->rpm)
                    c->turbine[i] = c->rpm;
            }
        }
        sint32 torque = dt_low((sint16)c->drive_throttle, race_engine_boost_limit(&s->engine, c->turbine[0], c->turbine[1]));
        c->boost_torque = (uint16)torque;
        sint32 denominator = race_engine_boost_limit(&s->engine, c->rpm, c->rpm);
        a = dt_div((uint32)torque << 12, denominator, 0x800675A8);
        c->boost_drive = (uint16)a;
        if (!(sint16)c->boost_latch)
        {
            if ((sint16)c->drive_throttle < 2048)
            {
                c->boost_latch = (uint16)torque;
                if ((sint16)torque <= 0)
                    c->boost_latch = 1;
            }
        }
        else if ((sint16)c->boost_latch != -1)
            c->boost_latch = 0xFFFF;
        else if ((sint16)c->drive_throttle >= 3073)
            c->boost_latch = 0;
        c->boost_rpm = c->turbine[0];
        if (c->boost_rpm < (sint16)c->turbine[1])
            c->boost_rpm = c->turbine[1];
    }
    if (!c->rev_limit)
    {
        if ((sint16)c->rpm >= s->engine.cutoff)
            c->rev_limit = 1;
    }
    else if ((sint16)c->rpm < s->engine.cutoff - 500)
        c->rev_limit = 0;
    if (c->rev_limit)
        return 0 - c->engine_drag;
    return dt_mul(a, c->engine_torque + c->engine_drag) - c->engine_drag;
}

/* GTMAIN.EXE 800678DC */
sint32 race_gear_select(VEHICLE_DYNAMICS *c, const GEAR_INPUT *controls)
{
    VEHICLE_PARAMETERS *s = &c->parameters;
    uint32 gear = c->gear, mode;
    if (c->control_delay)
        return gear == 1 ? -1 : 1;
    mode = c->behavior ? 0 : c->parameters.gearbox.variant;
    if (!mode)
    {
        if (controls->reverse)
            return gear == 0 ? -1 : 0;
        if ((sint32)c->forward_speed >= 1139 && !gear)
            return 1;
        if ((sint16)c->drive_throttle && (sint32)c->forward_speed < 1138)
            return gear == 1 ? -1 : 1;
        if (gear && gear < c->parameters.gearbox.count)
        {
            sint32 limit = (sint32)int64_divide((sint64)(((c->parameters.engine.cutoff + 1000u) << 12) / 60) * 4096, (sint32)s->gearbox.speed_ratio[gear], 0x80067A48);
            if (limit < (sint32)c->forward_speed)
                return gear + 1;
        }
        if (c->shift_mode == 1 && gear)
        {
            sint32 low, high;
            if (gear == 1)
            {
                if (c->parameters.gearbox.count == 1)
                    return -1;
                low = 0x80000001;
                high = c->parameters.gearbox.shift_rpm[1];
            }
            else
            {
                high = gear < c->parameters.gearbox.count ? s->gearbox.shift_rpm[gear] : 0x7FFFFFFF;
                low = s->gearbox.shift_rpm[5 + gear];
            }
            if ((sint16)c->rpm < low)
            {
                if ((sint8)c->mode == 2 || c->behavior)
                {
                    if (c->shift_delay)
                        return -1;
                }
                return gear - 1;
            }
            if ((sint16)c->rpm <= high)
                return -1;
            if ((uint32)s->gearbox.drive == 0 || (uint32)s->gearbox.drive == 3 || (uint32)s->gearbox.drive == 4)
            {
                sint32 rpm = (sint16)c->parameters.traction[1].drive_peak;
                if (c->wheels[2].active && rpm < (sint16)c->wheels[2].slip)
                    return gear + 1;
                if (c->wheels[3].active && rpm < (sint16)c->wheels[3].slip)
                    return gear + 1;
                if ((uint32)s->gearbox.drive != 3)
                    return -1;
            }
            if ((uint32)s->gearbox.drive == 1 || (uint32)s->gearbox.drive == 2 || (uint32)s->gearbox.drive == 3)
            {
                sint32 rpm = (sint16)c->parameters.traction[0].drive_peak;
                if (c->wheels[0].active && rpm < (sint16)c->wheels[0].slip)
                    return gear + 1;
                if (c->wheels[1].active && rpm < (sint16)c->wheels[1].slip)
                    return gear + 1;
            }
        }
        return -1;
    }
    if (mode != 1)
        return -1;
    if (controls->reverse)
        return gear == 0 ? -1 : 0;
    if (!gear && (sint16)c->throttle)
        return 1;
    if (c->shift_delay)
    {
        c->shift_delay = (uint8)(c->shift_delay - 1);
        if (!c->shift_delay && controls->shift)
            c->shift_delay = 1;
        return -1;
    }
    if (controls->shift > 0 && gear < s->gearbox.count)
    {
        c->shift_delay = 1;
        return c->gear + 1;
    }
    if (controls->shift < 0 && gear >= 2)
    {
        c->shift_delay = 1;
        return c->gear - 1;
    }
    return -1;
}

/* GTMAIN.EXE 80068124 */
void race_controls_reset(VEHICLE_DYNAMICS *c)
{
    uint32 i;
    c->wake = 0;
    c->braking_distance = 0;
    for (i = 0; i < 8; ++i)
    {
        c->proximity[i] = 0;
    }
}

/* GTMAIN.EXE 800672FC */
uint32 race_controls_apply_basic(VEHICLE_DYNAMICS *c, CAR_MOTION *motion)
{
    uint32 output, result = race_controls_query(c, motion, &output, 0);
    c->contact_mask = (uint8)result;
    result &= 255;
    if (!result)
    {
        c->impact = 0;
        return result;
    }
    c->collision_flags = (uint8)(c->collision_flags | 1);
    return race_controls_commit(c, motion, output, 0);
}

static void dt_split(VEHICLE_DYNAMICS *c, VEHICLE_FORCES *forces, uint32 force, uint32 differential, uint32 kind)
{
    switch (kind)
    {
        case 0:
        case 4:
            forces->axles[0].drive = 0;
            forces->axles[1].drive = force;
            break;
        case 1:
            forces->axles[0].drive = force;
            forces->axles[1].drive = 0;
            break;
        case 2:
            forces->axles[0].drive = force - differential;
            forces->axles[1].drive = differential;
            break;
        case 3:
            forces->axles[0].drive = dt_mul(force, c->parameters.gearbox.split);
            forces->axles[1].drive = force - forces->axles[0].drive;
            break;
    }
}

/* GTMAIN.EXE 80059D30 */
void race_drive_forces_update(VEHICLE_DYNAMICS *c, uint32 index, VEHICLE_FORCES *forces, sint32 time_step)
{
    VEHICLE_PARAMETERS *s = &c->parameters;
    uint32 kind, differential = 0, force;
    forces->target_speed = 0;
    forces->engine_speed = 0;
    if (c->shift_mode)
    {
        if ((uint32)c->shift_mode == 1 && !race_session.gears[index].clutch)
            c->shift_mode = 0;
    }
    else if (race_session.gears[index].clutch == 1)
    {
        c->shift_mode = (uint8)((c->forward_speed + 11380 < 0x58E9) ? 2 : 3);
    }
    forces->axles[0].brake = dt_low((sint16)c->front_brake, c->parameters.braking[0]);
    forces->axles[1].brake = dt_low((sint16)c->rear_brake, c->parameters.braking[1]) + dt_low((sint16)c->handbrake, c->parameters.handbrake);
    if (!c->shift_mode)
    {
        forces->axles[0].drive = 0;
        forces->axles[1].drive = 0;
        c->axle_flags[0] = 0;
        c->axle_flags[1] = 0;
        goto flags;
    }
    kind = c->parameters.gearbox.drive;
    if (kind == 2)
    {
        uint32 value = dt_mul(dt_low((sint16)c->parameters.gearbox.radius[1], (sint16)c->parameters.gearbox.inverse_radius[0]), c->axle_speed[0]);
        differential = dt_mul(value - c->axle_speed[1], c->parameters.gearbox.split);
        kind = c->parameters.gearbox.drive;
    }
    switch (kind)
    {
        case 0:
        case 4:
            c->axle_flags[0] = 0;
            c->axle_flags[1] = 8;
            break;
        case 1:
            c->axle_flags[0] = 8;
            c->axle_flags[1] = 0;
            break;
        case 2:
            c->axle_flags[0] = 8;
            c->axle_flags[1] = 4;
            break;
        case 3:
            c->axle_flags[0] = 4;
            c->axle_flags[1] = 8;
            break;
    }
    if (c->shift_mode == 1)
    {
        sint32 torque = race_engine_torque(c, time_step);
        force = dt_low(torque, s->gearbox.ratio[c->gear]);
        if (!c->gear)
            force = 0 - force;
        kind = s->gearbox.drive;
        if (kind == 4)
        {
            uint32 speed = c->axle_speed[1], magnitude = speed;
            uint32 difference = speed - c->axle_speed[0];
            if ((sint32)speed < 0)
            {
                difference = 0 - difference;
                magnitude = 0 - magnitude;
            }
            if ((sint32)difference <= 0)
                dt_split(c, forces, force, differential, 0);
            else
            {
                sint32 weight = (sint32)magnitude > 45519 ? 4096 : (sint32)(magnitude << 12) / 45520;
                weight = (sint32)dt_mul(weight, difference) / 16;
                if (weight >= 2049)
                    weight = 2048;
                forces->axles[0].drive = dt_mul(weight, force);
                forces->axles[1].drive = force - forces->axles[0].drive;
                c->axle_flags[0] = 4;
            }
        }
        else
            dt_split(c, forces, force, differential, kind);
    }
    else if (c->shift_mode - 2u < 2)
    {
        forces->engine_speed = c->engine_speed;
        kind = c->parameters.gearbox.drive;
        if (kind < 5)
        {
            forces->target_speed = dt_mul(s->gearbox.speed_ratio[c->gear], c->axle_speed[kind == 1 || kind == 2 ? 0 : 1]);
        }
        if (!c->gear)
            forces->target_speed = 0 - forces->target_speed;
        if (c->shift_mode == 3)
            c->drive_throttle = (uint16)((sint32)forces->target_speed >= (sint32)forces->engine_speed ? 4096 : 0);
        sint32 torque = race_engine_torque(c, time_step);
        uint32 resistance = ((sint16)(c->shift_mode == 3 ? s->gearbox.torque_limit : s->gearbox.peak_torque));
        if ((sint32)forces->engine_speed < (sint32)forces->target_speed)
            resistance = 0 - resistance;
        uint32 delta = dt_mul(torque - resistance, s->gearbox.inverse_loss);
        delta = (uint32)((sint64)time_step * (sint32)delta / 65536);
        c->engine_speed += delta;
        if (!c->gear)
            resistance = 0 - resistance;
        force = dt_mul(resistance, s->gearbox.ratio[c->gear]);
        dt_split(c, forces, force, differential, s->gearbox.drive);
    }
flags:
    if (forces->axles[0].brake)
        c->axle_flags[0] = (uint8)(c->axle_flags[0] | 2);
    if (forces->axles[1].brake)
        c->axle_flags[1] = (uint8)(c->axle_flags[1] | 2);
    if (!c->wheels[0].load && !c->wheels[1].load)
        c->axle_flags[0] = (uint8)(c->axle_flags[0] | 1);
    if (!c->wheels[2].load && !c->wheels[3].load)
        c->axle_flags[1] = (uint8)(c->axle_flags[1] | 1);
    uint32 denominator = (uint16)s->mass;
    if (!(c->axle_flags[0] & 1) && !(c->axle_flags[0] & 12))
        denominator += ((sint16)s->gearbox.rotating_mass[0]);
    if (!(c->axle_flags[1] & 1) && !(c->axle_flags[1] & 12))
        denominator += ((sint16)s->gearbox.rotating_mass[1]);
    forces->inverse_mass = dt_div(0x1000000, (sint16)denominator, 0x80059D30);
}

/* GTMAIN.EXE 8005B794 */
uint32 race_traction_apply(VEHICLE_DYNAMICS *c, uint32 index, const VEHICLE_FORCES *forces)
{
    uint32 result = c->collision_flags & 1;
    if (!result)
        return result;
    result = ((sint8)c->contact_impulse);
    if (!result)
        return result;
    if (c->lap_flags & 16)
        return index * 4;
    sint32 cosine = (sint16)forces->cosine, sine = (sint16)forces->sine;
    sint32 total = c->drive_force[0] + c->brake_force[0];
    sint32 first = c->drive_force[1] + c->brake_force[1] + dt_mul(cosine, total) - dt_mul(sine, c->lateral_drag[0]);
    sint32 second = c->lateral_drag[1] + dt_mul(cosine, c->lateral_drag[0]) + dt_mul(sine, total);
    sint32 direction = -(sint16)c->contact_normal[0], scale = (sint16)c->contact_normal[1];
    sint32 ax = dt_low((sint16)c->body.forward[0], scale) + dt_low((sint16)c->body.forward[1], direction);
    sint32 az = dt_low((sint16)c->body.lateral[0], scale) + dt_low((sint16)c->body.lateral[1], direction);
    result = (sint32)c->parameters.weight >> 1;
    uint32 force = dt_mul(ax, first) - dt_mul(az, second) + result;
    if ((sint32)force <= 0)
        return result;
    sint32 impulse = 0 - dt_mul((uint32)(sint8)c->contact_impulse << 6, (uint32)((sint32)(force * race_session.tick_rate) / 30) << 3);
    ax = dt_low((sint16)c->contact_normal[0], (sint16)c->body.forward[0]) + dt_low((sint16)c->contact_normal[1], (sint16)c->body.forward[1]);
    az = dt_low((sint16)c->contact_normal[0], (sint16)c->body.lateral[0]) + dt_low((sint16)c->contact_normal[1], (sint16)c->body.lateral[1]);
    sint32 dx = dt_mul(ax, impulse);
    uint32 dz = dt_mul(az, impulse);
    uint32 half = dx / 2;
    uint32 left = c->traction[0], right = c->traction[1], center = c->lateral_impulse;
    c->traction[0] = left + half;
    c->traction[1] = right + half;
    c->lateral_impulse = center - dz;
    return dz;
}
