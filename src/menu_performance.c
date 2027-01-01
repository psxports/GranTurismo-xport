#include <string.h>

#include "game_state.h"
#include "menu_sound.h"
#include "game_services.h"
#include "xport_trace.h"
#include "psx_spu.h"

uint32 transmission_summary(const MENU_TRANSMISSION *transmission, const MENU_ENGINE *curve, GEAR_SUMMARY *values)
{
    uint32 count, gear, rpm;
    sint32 scaled;
    FUNCTION_MARKER(0x8002D764, "GTMENU.EXE");
    count = transmission->count;
    values->count = count;
    for (gear = 1; gear <= count; ++gear)
    {
        rpm = gear == 1 ? 1000 : transmission->down[gear - 2];
        values->start_rpm[gear - 1] = (uint16)rpm;
        scaled = (uint32)((sint64)(sint32)menu_signed_divide64((sint64)((rpm << 12) / 60) * 4096, ((sint32)transmission->wheel_ratio[gear]), 0x8002D830) * 9164 / 4096);
        values->start_speed[gear - 1] = (uint16)(scaled >> 12);
        rpm = gear == count ? curve->cutoff : transmission->up[gear - 1];
        values->end_rpm[gear - 1] = (uint16)rpm;
        scaled = (uint32)((sint64)(sint32)menu_signed_divide64((sint64)((rpm << 12) / 60) * 4096, ((sint32)transmission->wheel_ratio[gear]), 0x8002D8EC) * 9164 / 4096);
        values->end_speed[gear - 1] = (uint16)(scaled >> 12);
    }
    return count != 0;
}

uint32 specification_gears(CAR_SPECIFICATION *specification, GEAR_SUMMARY *values)
{
    FUNCTION_MARKER(0x8002D964, "GTMENU.EXE");
    MENU_ENGINE curve;
    MENU_TRANSMISSION transmission;
    engine_curve_initialize(specification, &curve);
    transmission_build(specification, &transmission, &curve);
    return transmission_summary(&transmission, &curve, values);
}

uint32 model_stats_build(CAR_SPECIFICATION *specification, ENGINE_SUMMARY *detail)
{
    FUNCTION_MARKER(0x8002D9CC, "GTMENU.EXE");
    MENU_ENGINE curve;
    MENU_TRANSMISSION transmission;
    GEAR_SUMMARY values;
    engine_curve_initialize(specification, &curve);
    transmission_build(specification, &transmission, &curve);
    engine_curve_summary(&curve, detail);
    transmission_summary(&transmission, &curve, &values);
    return detail->peak_power;
}

uint32 transmission_build(const CAR_SPECIFICATION *specification, MENU_TRANSMISSION *transmission, const MENU_ENGINE *curve)
{
    uint32 kind, mode, index, value, rpm;
    sint32 ratio, diameter, radius, inverse_front, friction;
    uint32 factor = 0;
    sint32 maximum = 0;
    sint32 sample;
    sint32 scaled;
    sint64 product;
    FUNCTION_MARKER(0x8002CDF0, "GTMENU.EXE");
    if (specification->drivetrain > 3 || specification->drivetrain == 2 && specification->drive_mode > 3)
        game_failure("preview drivetrain", specification->drivetrain);
    if (specification->gear_count > 7)
        game_failure("gear count", specification->gear_count);
    kind = specification->drivetrain;
    if (kind == 0 || kind == 3)
    {
        transmission->drive = (uint8)0;
        transmission->rear = (uint8)1;
        transmission->split = 0;
    }
    else if (kind == 1)
    {
        transmission->drive = (uint8)1;
        transmission->rear = (uint8)0;
        transmission->split = 0;
    }
    else if (kind == 2)
    {
        mode = specification->drive_mode;
        if (mode == 0)
        {
            transmission->drive = (uint8)2;
            transmission->rear = (uint8)0;
        }
        else if (mode < 3)
        {
            transmission->drive = (uint8)3;
            transmission->rear = (uint8)1;
        }
        else if (mode == 3)
        {
            transmission->drive = (uint8)4;
            transmission->rear = (uint8)1;
        }
        transmission->split = ((uint32)specification->torque_split << 12) / 100;
    }
    transmission->count = specification->gear_count;
    for (index = 0; index <= transmission->count; ++index)
    {
        value = menu_signed_divide64((sint64)specification->gears[index] * specification->final_drive * 4096, 1000000, 0x8002CFB0);
        transmission->ratio[index] = value;
    }
    diameter = (40960 * specification->rim[0] + 20480) / 1000;
    transmission->diameter[0] = (uint16)diameter;
    transmission->radius[0] = (uint16)(1040384 * (uint32)specification->tire_width[0] / 20000 + diameter * 5 * (uint32)specification->aspect[0] / 100);
    radius = transmission->radius[0];
    if (!radius)
        arithmetic_failure(7);
    inverse_front = 16777216 / radius;
    diameter = (40960 * specification->rim[1] + 20480) / 1000;
    transmission->diameter[1] = (uint16)diameter;
    transmission->radius[1] = (uint16)(1040384 * (uint32)specification->tire_width[1] / 20000 + diameter * 5 * (uint32)specification->aspect[1] / 100);
    radius = transmission->radius[1];
    if (!radius)
        arithmetic_failure(7);
    transmission->inverse[0] = (uint16)inverse_front;
    transmission->inverse[1] = (uint16)(16777216 / radius);
    for (index = 0; index < 2; ++index)
    {
        friction = specification->tire_radius[index] - 12;
        if (friction <= 0)
            friction = 1;
        transmission->friction[index] = (uint16)friction;
    }
    value = specification->loss * 4;
    if (!value)
        arithmetic_failure(7);
    value = 267059200 / value;
    kind = transmission->drive;
    transmission->loss = value;
    if (kind == 0 || kind == 3 || kind == 4)
        factor = transmission->friction[1];
    else if (kind == 1 || kind == 2)
        factor = transmission->friction[0];
    factor <<= 10;
    for (index = 0; index <= transmission->count; ++index)
    {
        value = menu_signed_divide64(16777216, (sint32)(factor + (sint32)((sint64)((uint32)specification->loss << 12) * ((sint32)transmission->ratio[index]) / 4096) / 100), 0x8002D2C8);
        transmission->inertia[index] = value;
    }
    for (index = 0; index < 2; ++index)
    {
        radius = transmission->inverse[index];
        product = (sint64)transmission->friction[index] * (sint32)((sint64)radius * radius / 4096);
        transmission->resistance[index] = (uint16)(product / 4096);
    }
    transmission->low = (uint16)(specification->transmission_rate * 10);
    transmission->high = (uint16)(specification->redline * 100);
    for (index = 0; (sint32)index < (sint16)curve->count; ++index)
    {
        sample = curve->speed[index];
        sample = curve_evaluate(curve, sample);
        if (maximum < sample)
            maximum = sample;
    }
    transmission->maximum = (uint16)((sint32)((uint32)maximum * 15) / 10);
    transmission->limit = (uint16)(160564 * specification->torque_limit / 4096);
    for (index = 0; index <= transmission->count; ++index)
    {
        mode = transmission->drive;
        if (mode == 0 || mode == 3 || mode == 4)
        {
            ratio = transmission->ratio[index];
            radius = transmission->radius[1];
        }
        else if (mode == 1 || mode == 2)
        {
            ratio = transmission->ratio[index];
            radius = transmission->radius[0];
        }
        else
            continue;
        value = menu_signed_divide64((sint64)ratio * 4096, radius * 25736 / 4096, 0x8002D5C0);
        transmission->wheel_ratio[index] = value;
    }
    if (curve->idle >= transmission->low - 500)
    {
        transmission->low = (uint16)(curve->idle + 500);
    }
    if (transmission->high >= curve->cutoff - 500)
    {
        transmission->high = (uint16)(curve->cutoff - 500);
    }
    for (index = 1; index < transmission->count; ++index)
    {
        rpm = transmission->high;
        transmission->up[index - 1] = (uint16)rpm;
        rpm = transmission->high;
        value = (sint64)((rpm << 12) / 60) * (sint32)menu_signed_divide64((sint64)(sint32)transmission->ratio[index + 1] * 4096, (sint32)transmission->ratio[index], 0x8002D6A8) / 4096;
        scaled = value * 60;
        scaled /= 4096;
        rpm = transmission->low;
        if ((sint32)(rpm + 1000) < scaled)
        {
            transmission->down[index - 1] = (uint16)((uint32)scaled - 500);
        }
        else
        {
            rpm = transmission->low;
            transmission->down[index - 1] = (uint16)(rpm + 500);
        }
    }
    return 0;
}

sint32 curve_evaluate(const MENU_ENGINE *curve, sint32 position)
{
    const uint32 *xs = curve->speed, *ys = curve->torque;
    uint32 last, first_x, last_x, x0, x1, y0, y1, lower = 0, upper, middle, scaled;
    FUNCTION_MARKER(0x8002DA50, "GTMENU.EXE");
    last = curve->count - 1 & 0xFFFF;
    first_x = xs[0];
    last_x = xs[last];
    if ((sint32)first_x >= position)
    {
        x1 = xs[1];
        y0 = ys[0];
        y1 = ys[1];
        if ((uint32)position == first_x)
            return y0;
        if (!curve->extrapolate_low)
            return y0;
        scaled = (sint64)(sint32)(y0 - y1) * (sint32)(position - x1) / 4096;
        scaled = menu_signed_divide64((sint64)(sint32)scaled * 4096, (sint32)(first_x - x1), 0x8002DB14);
        return y1 + scaled;
    }
    if (position >= (sint32)last_x)
    {
        x0 = xs[last - 1];
        y0 = ys[last - 1];
        y1 = ys[last];
        if ((uint32)position == last_x)
            return y1;
        if (!curve->extrapolate_high)
            return y1;
        scaled = (sint64)(sint32)(y1 - y0) * (sint32)(position - x0) / 4096;
        scaled = menu_signed_divide64((sint64)(sint32)scaled * 4096, (sint32)(last_x - x0), 0x8002DBBC);
        return y0 + scaled;
    }
    upper = last;
    if (last >= 4)
    {
        do
        {
            middle = (upper + lower) >> 1;
            if (position < (sint32)xs[middle])
                upper = middle & 0xFFFF;
            else
            {
                if ((uint32)position == xs[middle])
                {
                    return ys[middle];
                }
                lower = middle & 0xFFFF;
            }
        } while ((sint32)(upper - lower) >= 4);
    }
    if (lower == upper)
    {
        return ys[lower];
    }
    if (lower < upper)
    {
        while (1)
        {
            if (position < (sint32)xs[lower])
                break;
            lower = lower + 1 & 0xFFFF;
            if (lower >= upper)
                break;
        }
    }
    x0 = xs[lower - 1];
    x1 = xs[lower];
    y0 = ys[lower - 1];
    y1 = ys[lower];
    if ((uint32)position == x0)
        return y0;
    scaled = (sint64)(sint32)(position - x0) * (sint32)y1 / 4096;
    scaled += (uint32)((sint64)(sint32)(x1 - position) * (sint32)y0 / 4096);
    return menu_signed_divide64((sint64)(sint32)scaled * 4096, (sint32)(x1 - x0), 0x8002DD7C);
}

void engine_curve_initialize(CAR_SPECIFICATION *specification, MENU_ENGINE *curve)
{
    uint32 value;
    uint32 count;
    uint32 index;
    sint32 result;
    sint32 scaled, ratio, numerator, denominator;
    sint16 rpm;
    sint64 product;
    FUNCTION_MARKER(0x8002E1B0, "GTMENU.EXE");
    if (specification->samples < 2 || specification->samples > 16)
        game_failure("engine samples", specification->samples);
    curve->idle = (uint16)(specification->idle * 10);
    if (!specification->cutoff)
    {
        specification->cutoff = specification->rpm[(uint32)specification->samples - 1];
    }
    curve->cutoff = (uint16)(specification->cutoff * 100);
    count = specification->samples;

    if (!specification->torque[count - 1])
    {
        value = specification->torque[count - 2];
        specification->torque[count - 1] = (uint16)value;
    }
    for (index = 0; index < specification->samples; ++index)
    {
        value = specification->rpm[index];
        curve->speed[index] = 409600 * value / 60;
        scaled = (sint32)(160564 * (uint32)specification->torque[index]) / 4096;
        scaled *= (uint32)specification->engine_scale;
        curve->torque[index] = scaled / 10000;
    }
    count = specification->samples;
    curve->extrapolate_low = (uint8)0;
    curve->extrapolate_high = (uint8)0;
    curve->count = (uint16)count;
    curve->limiter = (uint32)menu_signed_divide64(160564 * specification->engine_limit / 4096 * 4096, ((sint32)curve->speed[(uint32)specification->samples - 1]), 0x8002E3E4);
    engine_boost_initialize(specification, curve);
    result = (sint16)curve->count;
    index = 0;
    while ((sint32)index < result)
    {
        rpm = specification->rpm[index] * 100;
        ratio = engine_boost_limit(curve, rpm, rpm);
        denominator = engine_boost_curve(curve, rpm, rpm);
        numerator = (uint32)ratio << 12;
        if (!denominator)
            arithmetic_failure(7);
        if (denominator == -1 && numerator == -2147483647 - 1)
            arithmetic_failure(6);
        product = (sint64)(numerator / denominator) * ((sint32)curve->torque[index]);
        curve->torque[index] = (uint32)(product / 4096);
        result = (sint16)curve->count;
        ++index;
        if ((sint32)index >= result)
            return;
    }
}

uint32 engine_curve_summary(const MENU_ENGINE *curve, ENGINE_SUMMARY *detail)
{
    sint32 count, index, scaled, rpm, limit, value, torque, quotient, torque_base, power;
    sint32 best_power = 0, best_power_rpm = 0, best_torque = 0, best_torque_rpm = 0;
    uint32 sample = 0;
    FUNCTION_MARKER(0x8002E4F0, "GTMENU.EXE");
    count = (sint16)curve->count;
    detail->count = (uint16)count;
    for (index = 0; index < count; ++index)
    {
        rpm = (sint32)(curve->speed[index] * 60) / 4096;
        rpm = (rpm + 50) / 100 * 100;
        detail->rpm[index] = (uint16)rpm;
    }
    rpm = (sint16)detail->rpm[0];
    limit = curve->cutoff;
    while (limit >= rpm)
    {
        value = curve_evaluate(curve, rpm * 4096 / 60);
        torque_base = (sint32)((uint32)value * 10) / 39;
        quotient = (uint32)menu_signed_divide64((sint64)value * 4096, 40141, 0x8002E654);
        torque = (sint32)((uint32)torque_base * 72329) / 10000;
        scaled = (uint32)((sint64)quotient * rpm / 4096);
        scaled = (uint32)menu_signed_divide64((sint64)scaled * 4096, 2864, 0x8002E6F0) * 1000;
        power = ((sint32)((uint64)((sint64)scaled * 0x2050C9F9) >> 32) >> 7) - (scaled >> 31);
        if (sample < (uint32)count && (sint16)detail->rpm[sample] == rpm)
        {
            detail->power[sample] = (uint16)power;
            detail->torque[sample] = (uint16)torque;
            ++sample;
        }
        if (best_torque < torque)
        {
            best_torque = torque;
            best_torque_rpm = rpm;
        }
        if (best_power < power)
        {
            best_power = power;
            best_power_rpm = rpm;
        }
        limit = curve->cutoff;
        rpm += 100;
    }
    if (detail)
    {
        detail->peak_power = (uint16)best_power;
        detail->power_rpm = (uint16)best_power_rpm;
        detail->peak_torque = (uint16)best_torque;
        detail->torque_rpm = (uint16)best_torque_rpm;
    }
    return 1;
}

sint32 engine_boost_curve(const MENU_ENGINE *curve, sint16 first, sint16 second)
{
    uint32 index, total = 0;
    sint32 amplitude, center, point, delta;
    FUNCTION_MARKER(0x8002DDB4, "GTMENU.EXE");
    for (index = 0; index < 2; ++index)
    {
        amplitude = curve->amplitude[index];
        if (!amplitude)
            continue;
        center = curve->center[index];
        point = index ? second : first;
        if (point >= center * 2)
            continue;
        delta = point - center;
        total += amplitude - (uint32)((sint64)((sint32)(delta * (uint32)delta) / 4096) * curve->coefficient[index] / 4096);
    }
    return total + 4096;
}

sint32 engine_boost_limit(const MENU_ENGINE *curve, sint16 first, sint16 second)
{
    sint32 result, limit;
    FUNCTION_MARKER(0x8002DE74, "GTMENU.EXE");
    result = engine_boost_curve(curve, first, second);
    limit = curve->boost + 4096;
    if (limit < result)
        result = limit;
    return result;
}

uint32 engine_boost_initialize(const CAR_SPECIFICATION *specification, MENU_ENGINE *curve)
{
    uint32 result;
    sint32 amplitude, center;
    FUNCTION_MARKER(0x8002DEC8, "GTMENU.EXE");
    if (!specification->boost)
    {
        curve->boost = (uint16)0;
    }
    else
    {
        curve->boost = (uint16)(((uint32)specification->boost << 12) / 10);
        if (!specification->turbo[0] || !specification->turbo[1] || !specification->turbo[2])
        {
            curve->boost = (uint16)0;
        }
    }
    result = curve->boost;
    if (!result)
    {
        curve->amplitude[0] = (uint16)0;
        curve->width[0] = 0;
        curve->coefficient[0] = 0;
        curve->center[0] = (uint16)0;
        curve->amplitude[1] = (uint16)0;
        curve->width[1] = 0;
        curve->coefficient[1] = 0;
        curve->center[1] = (uint16)0;
        return result;
    }
    curve->amplitude[0] = (uint16)(((uint32)specification->turbo[1] << 12) / 10);
    curve->width[0] = ((uint32)specification->turbo[2] << 12) / 10;
    center = specification->turbo[0] * 100;
    amplitude = curve->amplitude[0];
    curve->center[0] = (uint16)center;
    curve->coefficient[0] = (uint32)menu_signed_divide64((sint64)amplitude * 4096, (sint32)((sint64)center * center / 4096), 0x8002E064);
    curve->amplitude[1] = (uint16)0;
    curve->width[1] = 0;
    curve->center[1] = (uint16)0;
    curve->coefficient[1] = 0;
    result = specification->turbo[4] + specification->turbo[5] + specification->turbo[3];
    if (!result || !specification->turbo[4] || !specification->turbo[3] || !specification->turbo[5])
        return result;
    curve->amplitude[1] = (uint16)(((uint32)specification->turbo[4] << 12) / 10);
    curve->width[1] = ((uint32)specification->turbo[5] << 12) / 10;
    center = specification->turbo[3] * 100;
    amplitude = curve->amplitude[1];
    curve->center[1] = (uint16)center;
    result = menu_signed_divide64((sint64)amplitude * 4096, (sint32)((sint64)center * center / 4096), 0x8002E198);
    curve->coefficient[1] = result;
    return result;
}

uint32 engine_specification_summary(CAR_SPECIFICATION *specification, ENGINE_SUMMARY *detail)
{
    FUNCTION_MARKER(0x8002E7C0, "GTMENU.EXE");
    MENU_ENGINE curve;
    engine_curve_initialize(specification, &curve);
    engine_curve_summary(&curve, detail);
    return detail->peak_power;
}

MENU_MIXER menu_mixer;
