#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "game_state.h"
#include "hd.h"
#include "game_services.h"
#include "psx_gte.h"
#include "game_format.h"
#include "xport_trace.h"

static uint32 scene_asr(uint32 value, uint32 shift)
{
    return (uint32)((sint32)value >> (shift & 31));
}

static uint32 scene_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 scene_gte_flags_get(void)
{
    uint32 flags;
    gte_stflg(&flags);
    return flags;
}

/* GTMAIN.EXE 80028C48 */
uint32 race_pad_map(RACE_PAD *state, const uint8 *packet, const uint8 *buttons, const uint8 *threshold, const uint8 *first_axis, const uint8 *second_axis, uint32 analog)
{
    uint32 mapping, held, flags, physical, index;
    race_pad_axes_reset(state);
    mapping = buttons[2];
    held = state->held;
    if (mapping < 16)
    {
        uint32 digital = state->buttons.held;
        if (digital & 0x80)
            held |= 1;
        if (digital & 0x20)
            held |= 2;
        if ((held & 3) == 3)
            held &= ~3;
    }
    else
    {
        sint32 deadzone = threshold[1];
        sint32 distance = packet[(mapping & 15) + 4] - threshold[0];
        sint32 negative = distance < 0;
        sint32 span = threshold[2] - deadzone, scaled;
        if (negative)
            distance = -distance;
        distance -= deadzone;
        if (!span)
            span = 1;
        if (distance < 0)
            distance = 0;
        else if (distance >= span)
            distance = span;
        scaled = (sint32)((uint32)distance << 6) / span;
        if (negative)
            scaled = -scaled;
        flags = state->flags;
        state->steering = (uint8)scaled;
        state->flags = (uint8)(flags | 1);
    }
    state->held = (uint16)held;
    state->throttle = (uint8)race_pad_axis_value(buttons[3], packet, first_axis, analog);
    state->brake = (uint8)race_pad_axis_value(buttons[4], packet, second_axis, analog);
    if (buttons[3] >= 16)
        state->flags = (uint8)(state->flags | 2);
    if (buttons[4] >= 16)
        state->flags = (uint8)(state->flags | 4);
    held = state->held;
    physical = state->buttons.held;
    for (index = 0; index < 6; ++index)
    {
        if (physical >> ((uint32)buttons[3 + index] & 31) & 1u)
            held |= 4u << index;
    }
    if (physical >> ((uint32)buttons[0] & 31) & 1u)
        held |= 256;
    mapping = buttons[1];
    if (physical >> (mapping & 31) & 1u)
        held |= 512;
    state->held = (uint16)held;
    return physical >> (mapping & 31) & 1u;
}

/* GTMAIN.EXE 800315A8 */
void race_sound_car_primary(CAR_AUDIO *audio)
{
    race_sound_car_channels_prepare(audio, 0);
}

/* GTMAIN.EXE 800315C8 */
void race_sound_car_secondary(CAR_AUDIO *audio)
{
    race_sound_car_channels_prepare(audio, 2);
}

/* GTMAIN.EXE 8002D9C4 */
uint32 race_lap_time_append(uint32 time)
{
    sint32 index = (sint8)race_session.timing.lap_count;
    uint32 result = (uint32)index << 2;
    if (index < 100)
    {
        race_session.timing.lap_times[index] = time;
        ++index;
    }
    race_session.timing.lap_count = (uint8)index;
    return result;
}

static void race_two_player_balance(VEHICLE_DYNAMICS *first, VEHICLE_DYNAMICS *second)
{
    /* TODO Bind the unselected original two-player pair service */
    race_pair_boost_update(first, second);
}

/* GTMAIN.EXE 80052C48 */
void race_physics_tick(void)
{
    sint32 count = race_roster.active_count, index;
    CAR_MOTION motions[6];
    race_physics_prepare(race_session.vehicles, count, motions);
    count = race_roster.active_count;
    for (index = 0; index < count; ++index)
    {
        race_session.vehicles[index].dynamics.collision_flags = 0;
    }
    if (!(sint16)race_session.countdown_seconds)
        race_collisions_tick(race_session.vehicles, count, motions);
    WHEEL_CONTACTS contacts;
    race_wheel_contacts_prepare(race_session.vehicles, race_roster.active_count, &contacts);
    race_wheel_contacts_query(&contacts, race_roster.active_count);
    race_wheel_contacts_apply(race_session.vehicles, race_roster.active_count, &contacts);
    race_pose_update(race_session.vehicles, race_roster.active_count);
    race_positions_sort(race_session.vehicles, race_roster.active_count);
    race_lap_groups_tick(race_session.vehicles);
    race_clock_tick();
    for (index = 0; index < race_roster.active_count; ++index)
    {
        car_collision_positions(&race_session.vehicles[index]);
    }
    if ((uint32)race_status.launch.run_mode == 0 || (uint32)race_status.launch.run_mode == 3 || (uint32)race_status.launch.run_mode == 5)
    {
        for (index = 0; index < (sint8)race_session.vehicles[0].dynamics.rank - 1; ++index)
        {
            sint32 first = race_roster.running_order[index + 1];
            sint32 second = race_roster.running_order[index];
            race_balance_update(&race_session.vehicles[first].dynamics, &race_session.vehicles[second].dynamics);
        }
        for (index = (sint8)race_session.vehicles[0].dynamics.rank; index < race_roster.active_count; ++index)
        {
            sint32 first = race_roster.running_order[index - 1];
            sint32 second = race_roster.running_order[index];
            race_balance_update(&race_session.vehicles[first].dynamics, &race_session.vehicles[second].dynamics);
        }
    }
    else if ((uint32)race_status.launch.run_mode == 2)
        race_two_player_balance(&race_session.vehicles[0].dynamics, &race_session.vehicles[1].dynamics);
}

/* GTMAIN.EXE 8001E07C */
uint32 race_camera_tick(RACE_CAMERA *camera, const RACE_PAD *pad)
{
    uint32 mode = race_session.replay, previous[3], velocity[3];
    RACE_LISTENER *listener = &camera->listener;
    sint32 kind, shift;
    uint32 dot, speed;
    if (mode == 1 && pad->buttons.pressed & 0xF000)
    {
        kind = camera->mode;
        if (kind == 1)
        {
            if (camera->hide_hud)
                camera->hide_hud = 0;
            else
                camera->mode = 2;
        }
        else if (kind == 2)
        {
            camera->hide_hud = 1;
            camera->mode = 1;
        }
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        previous[axis] = camera->pose.position[axis];
    }
    kind = camera->mode;
    camera->cockpit = 0;
    camera->rear = 0;
    if (kind == 1)
        camera_interval_update(camera, pad);
    else if (kind == 2)
        camera_mode_update(camera, pad);
    model_orientation(&camera->pose, &race_session.reference);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        velocity[axis] = camera->pose.position[axis] - previous[axis];
    }
    shift = vector_narrow(listener->direction, velocity);
    dot = vector_normalize_xyz(listener->direction);
    speed = shift < 0 ? scene_asr(dot, shift) : dot << (shift & 31u);
    speed = scene_asr(speed, 4);
    listener->speed = (sint32)speed < 11605 ? speed : 0;
    for (uint32 i = 0; i < 5; ++i)
    {
        listener->rotation[i] = camera->pose.inverse.word[i];
    }
    return listener->rotation[4];
}

/* GTMAIN.EXE 8001E218 */
uint32 race_split_screen_update(void)
{
    sint32 mode = 1, previous;
    uint16 height = 240, width = 104;
    if (race_session.cameras[0].mode == 1 && race_session.cameras[1].mode == 1 && race_session.cameras[0].hide_hud && race_session.cameras[1].hide_hud)
        mode = 2;
    previous = (sint8)race_session.split_screen;
    race_session.split_screen = (uint8)mode;
    if (mode == previous)
        return previous;
    if (mode == 1)
    {
        height = 120;
        width = 52;
    }
    for (uint32 i = 0; i < 2; ++i)
    {
        race_session.cameras[i].pose.bottom = height;
        race_session.cameras[i].pose.center_y = width;
    }
    view_projection_prepare(&race_session.cameras[0].pose);
    return view_projection_prepare(&race_session.cameras[1].pose);
}

/* GTMAIN.EXE 8002E690 */
uint32 race_effects_draw(void)
{
    uint8 *ordering;
    uint8 *packet;
    uint32 group, bit;
    gte_ctc2(0, 5);
    gte_ctc2(0, 6);
    gte_ctc2(0, 7);
    matrix_bind_negated_axes(&race_session.view_camera->pose.inverse);
    gte_ctc2(0, 28);
    packet = race_frame.cursor;
    ordering = render_layers.race_course.current;
    for (group = 0; group < 4; ++group)
    {
        uint32 active = race_session.wheel_effect_mask[group];
        for (bit = 0; bit < 32; ++bit)
        {
            uint32 ex;
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 ax;
            uint32 ay;
            uint32 az;
            uint32 swap;
            sint32 distance;
            uint32 shift = 0;
            uint32 coefficient;
            uint32 magnitude;
            uint32 leading;
            uint32 rgb;
            uint32 uv;
            uint32 page;
            uint32 screen;
            sint32 flags;
            uint32 radius;
            uint32 depth;
            uint32 lifetime;
            uint8 *link;
            uint32 sx;
            uint32 sy;
            if (!(active >> bit & 1u))
                continue;
            const WHEEL_EFFECT *effect = &race_session.wheel_effects[group][bit];
            ex = effect->x;
            const SCENE_VIEW *camera = &race_session.view_camera->pose;
            x = ex - camera->position[0];
            y = effect->y - camera->position[1];
            z = effect->z - camera->position[2];
            ax = scene_abs(x);
            ay = scene_abs(y);
            az = scene_abs(z);
            if ((sint32)ax < (sint32)ay)
            {
                swap = ax;
                ax = ay;
                ay = swap;
            }
            if ((sint32)ax < (sint32)az)
            {
                swap = ax;
                ax = az;
                az = swap;
            }
            if ((sint32)ay < (sint32)az)
            {
                swap = ay;
                ay = az;
                az = swap;
            }
            distance = ax + scene_asr(ay, 1) + scene_asr(az, 2);
            if (distance > 0x3FFFFF)
                continue;
            coefficient = ((sint16)effect->radius);
            magnitude = scene_abs(x) | scene_abs(y) | scene_abs(z);
            xport_gte_write_data(30, magnitude);
            leading = xport_gte_read_data(31);
            if ((sint32)(31 - leading) >= 13)
            {
                shift = 19 - leading;
                x = scene_asr(x, shift);
                y = scene_asr(y, shift);
                z = scene_asr(z, shift);
            }
            gte_ctc2(coefficient, 27);
            xport_gte_write_data(0, x & 0xFFFF | y << 16);
            xport_gte_write_data(1, z);
            xport_gte_execute(0x180001);
            rgb = effect->uv_clut;
            uv = effect->uv_page;
            page = effect->uv_bottom;
            flags = scene_gte_flags_get();
            screen = xport_gte_read_data(14);
            if (flags < 0)
                continue;
            radius = xport_gte_read_data(24);
            depth = xport_gte_read_data(19);
            radius = scene_asr(radius, shift + 8);
            if ((sint32)radius >= 256)
                continue;
            sy = scene_asr(screen, 16);
            sx = (sint16)screen;
            depth = scene_asr(depth << (shift & 31), 13);
            if ((sint32)depth >= 4096)
                depth = 4095;
            lifetime = effect->lifetime;
            ((uint32 *)packet)[0] = 0x09000000;
            link = ordering + (sint32)depth * 4;
            packet[7] = (uint8)46;
            ((uint32 *)packet)[3] = rgb;
            ((uint32 *)packet)[5] = uv;
            ((uint32 *)packet)[7] = page;
            lifetime = scene_asr(lifetime << 16, 23);
            packet[4] = (uint8)lifetime;
            packet[5] = (uint8)lifetime;
            packet[6] = (uint8)lifetime;
            packet[36] = (uint8)(page >> 16);
            packet[37] = (uint8)(page >> 24);
            ((uint16 *)packet)[5] = (uint16)(sy - radius);
            ((uint16 *)packet)[9] = (uint16)(sy - radius);
            ((uint16 *)packet)[13] = (uint16)(sy + radius);
            ((uint16 *)packet)[17] = (uint16)(sy + radius);
            ((uint16 *)packet)[4] = (uint16)(sx - radius);
            ((uint16 *)packet)[8] = (uint16)(sx + radius);
            ((uint16 *)packet)[12] = (uint16)(sx - radius);
            ((uint16 *)packet)[16] = (uint16)(sx + radius);
            AddPrim(link, packet);
            packet += 40u;
        }
    }
    race_frame.cursor = packet;
    return 0;
}

/* GTMAIN.EXE 8002FFB4 */
uint32 race_player_hud_draw(sint32 player, RACE_VEHICLE *source)
{
    static const sint16 upper_rank[4] = {64, 16, 98, 40};
    static const sint16 lower_rank[4] = {64, 4, 98, 28};
    uint32 top = player == 0 ? 12 : 0, lower = top ^ 12;
    uint8 *link = render_layers.race_hud.current + 4;
    race_status_draw(link, player ? 20 : 8, source);
    const uint8 *first = race_frame.cursor;
    race_lap_counter_draw(link, 16, 16 - top, source);
    race_position_draw(link, 64, 16 - top, player ? upper_rank : lower_rank, source);
    hd_hud_edge(first, -1);
    first = race_frame.cursor;
    race_instruments_draw(link, 238, lower + 30, source);
    hd_hud_edge(first, 1);
    first = race_frame.cursor;
    uint32 result = race_meter_panel_draw(link, 16, lower + 72, source);
    hd_hud_edge(first, -1);
    return result;
}

/* GTMAIN.EXE 8002B6CC */
uint32 race_demo_view_draw(void)
{
    static const sint16 outer_border[4] = {0, 0, 109, 31};
    static const sint16 inner_border[4] = {1, 1, 108, 30};
    static const ROTATION reverse = {
        .v = {4096, 0, 0, 0, 4096, 0, 0, 0, -4096}
    };
    SCENE_VIEW storage = {
        .right = 110, .bottom = 32, .center_x = 55, .center_y = 16, .distance = 55, .margin_x = 8, .margin_y = 8, .position = {0, 13107, 32768}
    };
    uint32 y;
    view_projection_prepare(&storage);
    const SCENE_VIEW *camera = &race_session.view_camera->pose;
    model_rotation(&storage.rotation, 0, -32, 0);
    matrix_multiply(&storage.rotation, &storage.rotation, &reverse);
    matrix_multiply(&storage.rotation, &camera->rotation, &storage.rotation);
    model_rotate_vector(storage.position, &camera->rotation, storage.position);
    vector_add(storage.position, storage.position, camera->position);
    model_orientation(&storage, &race_session.reference);
    render_view_copy(&storage);
    gte_ctc2((uint16)storage.distance, 26);
    gte_ctc2((uint32)(uint16)storage.center_x << 16, 24);
    gte_ctc2((uint32)(uint16)storage.center_y << 16, 25);
    y = race_frame.draw == 0 ? 240 : 0;
    packet_draw_area_set(render_layers.race_secondary.current, y << 11, y << 10, (y + 239) << 10 | 319);
    geometry_workspace.background_ordering = render_layers.race_secondary.current + 16768;
    background_plane_draw();
    hd_rear_view(&storage);
    course_scene_draw(render_layers.race_secondary.current, 1);
    race_cars_secondary_draw(render_layers.race_secondary.current);
    packet_outline_draw(render_layers.race_secondary.current, outer_border, 0);
    packet_outline_draw(render_layers.race_secondary.current, inner_border, 0);
    return packet_draw_area_set(render_layers.race_secondary.current + 16772, (y + 14) << 11 | 105, (y + 14) << 10 | 105, (y + 45) << 10 | 214);
}

/* GTMAIN.EXE 8002ABC0 */
uint32 race_stream_start(sint32 entry, sint32 parameter)
{
    uint32 enabled = race_status.profile.options.music;
    race_session.stream_pending = 0;
    if (enabled && entry >= 0)
    {
        stream_entry_prepare(stream_entry_find(entry), parameter);
        stream_begin_if_loaded();
        race_session.stream_pending = 1;
        race_session.stream_entry = (uint8)(parameter ? entry : -1);
        race_session.stream_parameter = (uint8)parameter;
        return 0xFFFFFFFF;
    }
    return enabled;
}

uint32 race_engine_specification_summary(CAR_SPECIFICATION *specification, ENGINE_SUMMARY *detail)
{
    ENGINE_PARAMETERS engine = {0};
    FUNCTION_MARKER(0x8005EFC4, "GTMAIN.EXE");
    race_engine_curve_initialize(specification, &engine, 0);
    race_engine_curve_summary(&engine, detail);
    return detail->peak_power;
}

uint32 race_course_projection_set(const VEHICLE_POSE *pose)
{
    uint32 index, value;
    FUNCTION_MARKER(0x8005F260, "GTMAIN.EXE");
    for (index = 0; index < 3; ++index)
    {
        value = pose->position[index];
        race_objective.origin[index] = value;
        value = pose->forward[index];
        race_objective.longitudinal[index] = (sint16)value;
        value = pose->lateral[index];
        race_objective.lateral[index] = (sint16)value;
    }
    return 0;
}

uint32 race_route_pose_apply(VEHICLE_DYNAMICS *car, uint32 route)
{
    uint32 next;
    FUNCTION_MARKER(0x80060050, "GTMAIN.EXE");
    next = route + car->ground.position[2];
    if ((sint32)next < (sint32)car->body.position[2])
        return 0;
    car->body.position[2] = next;
    car->tilt_velocity[1] = 0;
    car->tilt_velocity[0] = 0;
    car->tilt[1] = 0;
    car->tilt[0] = 0;
    car->velocity[2] = 0;
    return 1;
}

uint32 race_pair_cache_clear(sint32 car_index, sint32 count)
{
    FUNCTION_MARKER(0x80062138, "GTMAIN.EXE");
    for (uint32 bank = 0; bank < 2; ++bank)
    {
        for (sint32 peer = 0; peer < count; ++peer)
        {
            if (peer == car_index)
                continue;
            CAR_CONTACT *outgoing = &collision_cache.pairs[car_index][peer - (peer > car_index)];
            for (uint32 corner = 0; corner < 4; ++corner)
            {
                outgoing->corners[bank][corner].valid = 0;
            }
        }
        for (sint32 peer = 0; peer < count; ++peer)
        {
            if (peer == car_index)
                continue;
            CAR_CONTACT *incoming = &collision_cache.pairs[peer][car_index - (car_index > peer)];
            for (uint32 corner = 0; corner < 4; ++corner)
            {
                incoming->corners[bank][corner].valid = 0;
            }
        }
    }
    return 0;
}

sint32 race_pair_boost_apply(VEHICLE_DYNAMICS *unused_peer, VEHICLE_DYNAMICS *car, sint32 laps, sint32 distance)
{
    uint32 factor = 4096;
    sint32 lower, fraction, result;
    FUNCTION_MARKER(0x8006199C, "GTMAIN.EXE");
    if (!(car->lap_flags & 0x10) && laps >= 0)
    {
        if (laps > 0)
            factor = race_balance.pair_gain + 4096;
        else
        {
            if (distance >= ((sint32)race_balance.pair_limit))
                factor = race_balance.pair_gain + 4096;
            else
            {
                lower = race_balance.pair_start;
                if (distance > lower)
                {
                    fraction = (sint32)int64_divide((sint64)(sint32)(distance - (uint32)lower) * 4096, (sint32)(race_balance.pair_limit - lower), 0x80061A44);
                    factor = (sint32)(fraction * race_balance.pair_gain) / 4096 + 4096;
                }
            }
        }
    }
    result = (sint32)(factor * race_balance.speed) / 4096;
    car->speed_scale = (uint16)result;
    return result;
}

sint32 race_pair_boost_update(VEHICLE_DYNAMICS *first_car, VEHICLE_DYNAMICS *second_car)
{
    sint32 laps, distance;
    FUNCTION_MARKER(0x80061AAC, "GTMAIN.EXE");
    if (!race_balance.pair_gain)
        return 0;
    race_position_delta(first_car, second_car, &laps, &distance);
    race_pair_boost_apply(first_car, second_car, laps, distance);
    return race_pair_boost_apply(second_car, first_car, 0 - (uint32)laps, 0 - (uint32)distance);
}

uint32 race_tire_wear_update(VEHICLE_DYNAMICS *car, uint32 time_step)
{
    WHEEL_STATE *contact;
    uint32 index, state, axis, combined, increment;
    uint32 wear, threshold, adjustment, flags;
    sint32 fraction, indicator, signed_state;
    FUNCTION_MARKER(0x8005D718, "GTMAIN.EXE");
    for (index = 0; index < 4; ++index)
    {
        contact = &car->wheels[index];
        state = contact->material;
        contact->wear_delta = 0;
        if (state)
            continue;
        if (!contact->load)
            continue;
        axis = index / 2;
        combined = (sint32)(((sint16)contact->slip_magnitude) * ((uint32)(sint16)car->parameters.longitudinal_wear[axis])) / 4096 + (sint32)(((sint16)contact->lateral_slip) * ((uint32)(sint16)car->parameters.lateral_wear[axis])) / 4096;
        combined = (sint32)(combined * ((sint32)(contact->load + car->parameters.axle_weight[1]) / 3)) / 4096;
        increment = (sint32)(combined * time_step) / 65536;
        contact->wear += increment;
        if ((sint32)increment >= 256)
            increment = 255;
        contact->wear_delta = (uint8)increment;
    }
    for (index = 0; index < 4; ++index)
    {
        contact = &car->wheels[index];
        if ((sint32)contact->wear >= (sint32)tire_wear.maximum)
        {
            adjustment = (uint16)tire_wear.peak_grip;
            contact->wear = tire_wear.maximum;
            contact->wear_meter = 127;
            contact->grip_scale = (uint16)(4096 - adjustment);
            continue;
        }
        wear = contact->wear;
        threshold = tire_wear.transition;
        if ((sint32)wear >= (sint32)threshold)
        {
            fraction = (sint32)int64_divide((sint64)(sint32)(wear - threshold) * 4096, (sint32)(tire_wear.maximum - threshold), 0x8005D9FC);
            contact->grip_scale = (uint16)(4096 - ((uint32)((sint64)fraction * (sint32)(tire_wear.peak_grip - tire_wear.transition_grip) / 4096)) - ((uint16)tire_wear.transition_grip));
            indicator = fraction >= 4096 ? 127 : (fraction >> 6) + 64;
        }
        else
        {
            wear = contact->wear;
            if ((sint32)wear >= 0)
            {
                fraction = (sint32)int64_divide((sint64)(sint32)wear * 4096, (sint32)tire_wear.transition, 0x8005DAB0);
                contact->grip_scale = (uint16)(4096 - (uint32)((sint64)fraction * (sint32)tire_wear.transition_grip / 4096));
                indicator = fraction >= 4096 ? 63 : fraction >> 6;
            }
            else
            {
                wear = contact->wear;
                threshold = tire_wear.minimum;
                if ((sint32)wear < (sint32)threshold)
                {
                    contact->grip_scale = 4096;
                    indicator = -128;
                }
                else
                {
                    fraction = (sint32)int64_divide((sint64)(sint32)(0 - wear) * 4096, (sint32)(0 - threshold), 0x8005DB54);
                    contact->grip_scale = (uint16)(4096 - (uint32)((sint64)fraction * (sint32)tire_wear.loss / 4096));
                    indicator = fraction >= 4096 ? -63 : -(fraction >> 6);
                }
            }
        }
        contact->wear_meter = (uint8)indicator;
    }
    flags = (uint32)car->lap_flags << 16 & 0xC0000;
    if (flags)
        return flags;
    for (index = 0; index < 4; ++index)
    {
        contact = &car->wheels[index];
        if ((sint32)contact->wear < 0)
            continue;
        if (((sint16)contact->grip_scale) >= (sint32)tire_wear.threshold)
            continue;
        flags = car->lap_flags;
        signed_state = (sint8)car->mode;
        car->lap_flags = (uint8)(flags | 4);
        if (signed_state)
        {
            car->lap_flags = (uint8)(flags | 12);
            return flags | 12;
        }
        return flags | 4;
    }
    return 64;
}
