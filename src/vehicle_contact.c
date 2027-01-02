#include "game_state.h"
#include "game_services.h"

static uint32 pair_wide(sint32 a, sint32 b)
{
    return (uint32)((sint64)a * b / 4096);
}

static uint32 pair_low(uint32 a, uint32 b, sint32 divisor)
{
    return (uint32)((sint32)(a * b) / divisor);
}

/* GTMAIN.EXE 80062D18 */
void race_pair_response(RACE_VEHICLE *cars, sint32 count)
{
    sint32 outer, inner;
    sint16 normal[3];
    for (outer = 1; outer < count; ++outer)
    {
        for (inner = 0; inner < outer; ++inner)
        {
            const CAR_CONTACT *forward = &collision_cache.pairs[inner][outer - 1];
            const CAR_CONTACT *reverse = &collision_cache.pairs[outer][inner];
            const CAR_CONTACT *hit;
            sint16 first = forward->fraction, second = reverse->fraction;
            VEHICLE_DYNAMICS *a, *b;
            uint32 weight_a = 4096, weight_b = 4096, sum = 0;
            uint32 impulse[3], magnitude, intensity, axis;
            sint16 delta[3];
            sint32 side, selector, quotient;
            if (first == 4096 && second == 4096)
                continue;
            if (first < second)
            {
                a = &cars[inner].dynamics;
                b = &cars[outer].dynamics;
                hit = forward;
            }
            else
            {
                a = &cars[outer].dynamics;
                b = &cars[inner].dynamics;
                hit = reverse;
                first = second;
            }
            side = hit->corner;
            selector = hit->side;
            if ((uint32)selector > 3)
                game_failure("collision edge", (uint32)selector);
            {
                const uint16 *vector = selector < 2 ? a->body.forward : a->body.lateral;
                for (axis = 0; axis < 3; ++axis)
                {
                    uint32 component = vector[axis];
                    if (selector == 1 || selector == 2)
                        component = 0 - component;
                    normal[axis] = (sint16)component;
                }
            }
            for (axis = 0; axis < 3; ++axis)
            {
                uint32 va = pair_wide((sint16)a->speed_scale, a->velocity[axis]);
                uint32 vb = pair_wide((sint16)b->speed_scale, b->velocity[axis]);
                sum += pair_wide(normal[axis], va - vb);
            }
            quotient = (sint32)int64_divide((sint64)(sint32)sum * 4096, ((sint16)a->speed_scale) + (sint16)b->speed_scale, 0x800631D0);
            for (axis = 0; axis < 3; ++axis)
            {
                impulse[axis] = pair_wide(normal[axis], quotient);
            }
            magnitude = quotient < 0 ? 0u - quotient : (uint32)quotient;
            intensity = pair_low(magnitude, (sint8)a->mode == 4 || (sint8)b->mode == 4 ? 41 : 164, 4096);
            a->impact = (uint16)(a->impact + intensity);
            b->impact = (uint16)(b->impact + intensity);
            if ((sint8)a->mode == 4)
            {
                b->contact_normal[0] = normal[1];
                b->contact_impulse = 0;
                b->contact_flags = (uint8)side;
                b->contact_normal[1] = (uint16)-normal[0];
                race_contact_response(b);
                weight_a = 0;
                weight_b = 8192;
                a->collision_flags = (uint8)(a->collision_flags | 2);
                b->collision_flags = (uint8)(b->collision_flags | 1);
            }
            else
            {
                if ((sint8)b->mode == 4)
                {
                    weight_a = 8192;
                    weight_b = 0;
                    a->collision_flags = (uint8)(a->collision_flags | 1);
                }
                else
                    a->collision_flags = (uint8)(a->collision_flags | 2);
                b->collision_flags = (uint8)(b->collision_flags | 2);
            }
            for (axis = 0; axis < 3; ++axis)
            {
                a->velocity[axis] = a->velocity[axis] - pair_wide((sint16)weight_a, impulse[axis]);
                b->velocity[axis] = b->velocity[axis] + pair_wide((sint16)weight_b, impulse[axis]);
            }
            for (axis = 0; axis < 3; ++axis)
            {
                sint32 shove = pair_low(normal[axis], 5690, 4096);
                a->velocity[axis] = a->velocity[axis] - pair_wide((sint16)weight_a, shove);
                b->velocity[axis] = b->velocity[axis] + pair_wide((sint16)weight_b, shove);
            }
            {
                uint32 rate = race_session.tick_seconds_q16;
                for (axis = 0; axis < 3; ++axis)
                {
                    uint32 displacement = pair_wide(((sint16)(4096 - first)), impulse[axis]);
                    delta[axis] = (sint16)pair_low(rate, displacement, 65536);
                }
            }
            if ((sint8)a->mode == 4 || (sint8)b->mode == 4)
            {
                for (axis = 0; axis < 3; ++axis)
                {
                    a->body.position[axis] = a->body.position[axis] - pair_wide((sint16)weight_a, delta[axis]);
                    b->body.position[axis] = b->body.position[axis] + pair_wide((sint16)weight_b, delta[axis]);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    uint32 shove = normal[axis] >> 5;

                    a->body.position[axis] = a->body.position[axis] - pair_low(weight_a, shove, 4096);
                    b->body.position[axis] = b->body.position[axis] + pair_low(weight_b, shove, 4096);
                }
            }
            else
            {
                CAR_MOTION motion_a, motion_b;
                uint32 fraction_a, fraction_b, result_a, result_b;
                for (axis = 0; axis < 3; ++axis)
                {
                    motion_a.translation[axis] = 0 - pair_wide((sint16)weight_a, delta[axis]);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    motion_b.translation[axis] = pair_wide((sint16)weight_b, delta[axis]);
                }
                motion_a.yaw = 0;
                motion_b.yaw = 0;
                for (axis = 0; axis < 3; ++axis)
                {
                    sint32 shove = normal[axis] >> 3;
                    motion_a.translation[axis] = motion_a.translation[axis] - pair_wide((sint16)weight_a, shove);
                    motion_b.translation[axis] = motion_b.translation[axis] + pair_wide((sint16)weight_b, shove);
                }
                result_a = race_controls_query(a, &motion_a, &fraction_a, 2);
                result_b = race_controls_query(b, &motion_b, &fraction_b, 2);
                if (result_a && !result_b)
                {
                    sint32 scale = pair_low(weight_a, fraction_a, 4096);
                    for (axis = 0; axis < 3; ++axis)
                    {
                        b->body.position[axis] = b->body.position[axis] + pair_wide(scale, delta[axis]);
                    }
                }
                else if (!result_a && result_b)
                {
                    sint32 scale = pair_low(weight_b, fraction_b, 4096);
                    for (axis = 0; axis < 3; ++axis)
                    {
                        a->body.position[axis] = a->body.position[axis] - pair_wide(scale, delta[axis]);
                    }
                }
            }
        }
    }
}

static uint32 cw_mul(sint32 a, sint32 b)
{
    return (uint32)((sint64)a * b / 4096);
}

static uint32 cw_abs(uint32 a)
{
    return (sint32)a < 0 ? 0 - a : a;
}

static uint32 cw_low(uint32 a, uint32 b, sint32 divisor)
{
    return (uint32)((sint32)(a * b) / divisor);
}

/* GTMAIN.EXE 8006161C */
uint32 race_contact_query(VEHICLE_DYNAMICS *car, uint32 *fraction, uint32 *corner)
{
    CONTACT_PROBE probes[4];
    uint32 toggle = car->bounds_index, i;
    for (i = 0; i < 4; ++i)
    {
        const VEHICLE_CORNER *p = &car->bounds[1 - toggle][i], *q = &car->bounds[toggle][i];
        probes[i].old_x = p->x << 4;
        uint32 z = p->z;
        probes[i].old_z = z << 4;
        probes[i].new_x = q->x << 4;
        z = q->z;
        probes[i].new_z = z << 4;
    }
    collision_probes_update(car->segment, probes);
    uint32 mask = 0, selected = 0;
    sint16 minimum = 4096;
    for (i = 0; i < 4; ++i)
    {
        sint16 value = (sint16)probes[i].fraction;
        if (value != 4096)
        {
            mask |= 1u << i;
            if (value < minimum)
            {
                selected = i;
                minimum = value;
            }
        }
    }
    *corner = selected;
    *fraction = minimum;
    if (!mask)
        return 0;
    car->contact_normal[0] = probes[selected].sine;
    car->contact_normal[1] = probes[selected].cosine;
    return mask;
}

/* GTMAIN.EXE 80066BE4 */
uint32 race_contact_response(VEHICLE_DYNAMICS *car)
{
    uint32 toggle = car->bounds_index, corner = car->contact_flags;
    sint32 c = (sint16)car->contact_normal[1];
    const VEHICLE_CORNER *p = &car->bounds[toggle][corner], *q = &car->bounds[1 - toggle][corner];
    sint32 x = p->x - q->x;
    sint32 s = (sint16)car->contact_normal[0];
    sint32 z = p->z - q->z;
    uint32 projection = cw_mul(-c, x) + cw_mul(s, z);
    if ((sint32)projection > 0)
        return projection;
    uint32 tangent = cw_mul(s, x) + cw_mul(c, z);
    sint32 rate = race_session.tick_rate;
    sint32 product = tangent * rate;
    if (!rate)
        arithmetic_failure(7);
    sint32 threshold = 4096 / rate, impulse = product / 2048;
    if (impulse >= 65)
        impulse = 64;
    else if (impulse < -64)
        impulse = -64;
    uint32 result = 0u - threshold;
    if (threshold < (sint32)tangent)
        car->contact_impulse = (uint8)impulse;
    else
    {
        result = (sint32)tangent < (sint32)result;
        car->contact_impulse = (uint8)(result ? (uint8)impulse : 0);
    }
    return result;
}

/* GTMAIN.EXE 80065E40 */
uint32 race_controls_impulse(VEHICLE_DYNAMICS *car, CAR_MOTION *motion, uint32 fraction)
{
    uint32 i, result = 0;
    for (i = 0; i < 4; ++i)
    {
        uint32 scaled = cw_low(fraction, (i < 3 ? car->velocity[i] : car->yaw_velocity), 4096);
        result = cw_low(scaled, race_session.physics_step, 65536);
        if (i < 3)
            motion->translation[i] = result;
        else
            motion->yaw = result;
    }
    return result;
}

/* GTMAIN.EXE 800664E4 */
uint32 race_wheel_effects_update(VEHICLE_DYNAMICS *c)
{
    uint32 slow = c->forward_speed + 2275 < 0x11C7 && c->lateral_speed + 2275 < 0x11C7;
    uint32 friction = 0;
    sint32 spin = 0;
    sint32 skid = 0;
    sint32 brake = 0;
    uint32 i;
    uint32 value = cw_mul(cw_mul((sint16)c->wheels[0].slip, (sint16)c->wheels[0].slip) + 409, c->drive_force[0]);
    sint32 first = (sint32)(cw_abs(value) << 1) / 3;
    if (first >= 1366)
        first = 1365;
    sint32 rotation = (sint32)c->brake_force[0] / 12;
    sint32 second = cw_mul(rotation, rotation);
    if (second >= 1366)
        second = 1365;
    if (slow)
        second = 0;
    sint32 combined = first + (uint32)second;
    if ((sint16)c->impact_ticks == (sint32)race_session.tick_rate || c->peak_impact < (sint16)c->impact)
        c->peak_impact = c->impact;
    else if ((sint16)c->impact_ticks < (sint32)((sint32)race_session.tick_rate * 3u) / 5)
        c->peak_impact = 0;
    if (c->peak_impact)
        brake = c->peak_impact * 8 + 1024;
    uint32 angle = c->steering & 4095;
    uint32 projected = cw_mul(angle_cos(angle), c->axle_lateral[0]);
    angle = c->steering & 4095;
    projected += cw_mul(angle_sin(angle), c->forward_speed);
    uint32 velocities[4] = {projected, projected, c->axle_lateral[1], c->axle_lateral[1]};
    for (i = 0; i < 4; ++i)
    {
        WHEEL_STATE *w = &c->wheels[i];
        if (!c->countdown)
        {
#if 0
            // continuous suspension rumble on ordinary asphalt
            sint32 load = w->damping;
#else
            sint32 load = w->material == 0 ? 0 : w->damping;
#endif
            if (load > 0)
            {
                load /= 12;
                if (load >= 4097)
                    load = 4096;
                spin += ((uint32)load);
            }
            if (i < 2 && w->material == 1)
            {
                uint32 v = cw_abs(cw_mul((sint32)w->load / 8, (sint32)c->forward_speed / 64));
                if ((sint32)v >= 1025)
                    v = 1024;
                skid += v;
            }
        }
        if (!w->active)
        {
            w->intensity = 0;
            w->slip_level = 0;
            w->effect = 0;
        }
        else
        {
            sint32 velocity = (sint32)(velocities[i] * 80) / 4096;
            sint32 square = (sint32)(velocity * (uint32)velocity) / 4096;
            if (square >= 129)
                square = 128;
            sint32 intensity, slip = (sint8)w->slip_level;
            if (slip == 127)
                intensity = slow ? 0 : 192;
            else if (slip <= 0)
            {
                intensity = square - slip * 2 + 48;
                if (intensity >= 193)
                    intensity = 192;
            }
            else
            {
                intensity = square + slip + 48;
                if (intensity >= 193)
                    intensity = 192;
                if (slow)
                    intensity = 0;
            }
            if ((uint32)w->material < 2 || (uint32)w->material >= 6)
            {
                if (intensity >= 256)
                    intensity = 255;
                else if (intensity < 96)
                    intensity = 0;
                w->effect = (uint8)(intensity * 3 / 4);
                w->intensity = (uint8)intensity;
            }
            else
            {
                sint32 roughness = intensity + (sint16)w->speed_scale / 256;
                sint32 output = intensity + 24 + roughness;
                if (roughness < 64)
                    roughness = 0;
                friction += roughness;
                if (output >= 256)
                    output = 255;
                else if (output < 96)
                    output = 0;
                w->effect = (uint8)output;
                w->intensity = 0;
            }
        }
        if (w->effect)
        {
            uint32 increment = cw_low(((sint16)w->speed_scale), race_session.physics_step, 65536);
            w->effect_phase = (uint16)(w->effect_phase + increment);
            if ((sint16)w->effect_phase < 34)
                w->effect = 0;
            else
                w->effect_phase = 0;
        }
        else
            w->effect_phase = 34;
    }
    sint32 maximum = spin + (uint32)skid;
    if (maximum < combined)
        maximum = combined;
    if (maximum < brake)
        maximum = brake;
    sint32 intensity = maximum >> 4;
    if (intensity >= 256)
        intensity = 255;
    c->rumble_large = (uint8)intensity;
    c->rumble_small = 0;
    if ((sint32)(race_session.tick_rate * 4) / 5 < (sint16)c->impact_ticks)
        c->rumble_small = 1;
    sint32 speed = cw_abs(c->forward_speed);
    uint32 result = cw_low(friction * 8 + (speed >> 10), race_session.physics_step, 65536) + c->wear;
    c->wear = result;
    if ((sint32)result < 0)
        c->wear = 0x7FFFFFFF;
    return result;
}

/* GTMAIN.EXE 80065F64 */
void race_wheel_rotation_update(RACE_VEHICLE *cars, sint32 count)
{
    sint32 i;
    for (i = 0; i < count; ++i)
    {
        RACE_VEHICLE *base = &cars[i];
        VEHICLE_DYNAMICS *c = &base->dynamics;
        VEHICLE_PARAMETERS *spec = &base->dynamics.parameters;
        uint32 first = cw_mul(base->dynamics.velocity[0], (sint16)base->dynamics.body.forward[0]);
        uint32 second = cw_mul(base->dynamics.velocity[1], (sint16)base->dynamics.body.forward[1]);
        c->forward_speed = first + second + cw_mul(base->dynamics.velocity[2], (sint16)base->dynamics.body.forward[2]);
        const uint32 velocity[3] = {c->velocity[0], c->velocity[1], c->velocity[2]};
        const sint16 normal[3] = {(sint16)base->dynamics.body.lateral[0], (sint16)base->dynamics.body.lateral[1], (sint16)base->dynamics.body.lateral[2]};
        uint32 dot = vector_dot_fixed(velocity, normal);
        uint32 flags = c->axle_flags[0];
        c->lateral_speed = dot;
        if (!flags)
            c->axle_speed[0] = c->forward_speed;
        if (!c->axle_flags[1])
            c->axle_speed[1] = c->forward_speed;
        c->speed = (uint16)((sint32)cw_mul(9164, cw_abs(c->forward_speed)) >> 12);
        sint32 rpm = (sint32)(c->engine_speed * 60) / 4096;
        c->rpm = (uint16)rpm;
        if ((sint16)rpm < spec->engine.idle)
            c->rpm = (uint16)(spec->engine.idle - 1);
        uint32 factor = (uint32)((sint64)(sint32)race_session.physics_step * (sint32)c->axle_speed[0] / 65536);
        factor = cw_mul(factor, (sint16)spec->gearbox.inverse_radius[0]);
        factor = cw_mul(652, factor);
        uint32 a = c->wheels[0].rotation, b = c->wheels[1].rotation;
        c->wheels[0].rotation = (uint16)(a + factor);
        c->wheels[1].rotation = (uint16)(b + factor);
        factor = (uint32)((sint64)(sint32)race_session.physics_step * (sint32)c->axle_speed[1] / 65536);
        factor = cw_mul(factor, (sint16)spec->gearbox.inverse_radius[1]);
        factor = cw_mul(652, factor);
        a = c->wheels[2].rotation;
        b = c->wheels[3].rotation;
        c->wheels[2].rotation = (uint16)(a + factor);
        c->wheels[3].rotation = (uint16)(b + factor);
        uint32 wheel;
        for (wheel = 0; wheel < 4; ++wheel)
        {
            uint16 *rotation = &c->wheels[wheel].rotation;
            while ((sint16)*rotation >= 4096)
            {
                *rotation = (uint16)(*rotation - 4096u);
            }
            while ((sint16)*rotation < 0)
            {
                *rotation = (uint16)(*rotation + 4096u);
            }
        }
    }
}
