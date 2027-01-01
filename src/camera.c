#include <string.h>

#include "game_state.h"
#include "game_services.h"
#include "psx_gte.h"

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8001DB0C */
uint32 camera_pose_prepare(RACE_CAMERA *camera, uint32 mode, sint32 distance)
{
    RACE_VEHICLE *car = camera->car;
    const MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    uint32 pitch, roll, base_yaw, table_yaw, table_pitch, yaw, first_yaw, result;
    /* R33 consumes only low16; initialize the unused matrix padding */
    ROTATION rotation = {0};

    static const struct
    {
        sint16 yaw, pitch;
        uint32 offset[3];
    } presets[6] = {
        {0,    0,    {0, 0, 0}                },
        {2048, -227, {0, 131072, 327680}      },
        {125,  0,    {-131072, 65536, -327680}},
        {-125, 0,    {131072, 65536, -327680} },
        {0,    0,    {-98304, 32768, 0}       },
        {0,    0,    {98304, 32768, 0}        },
    };

    uint32 vector[3];
    if (mode >= 6)
        game_failure("camera preset", mode);

    camera_projection_set(camera, distance);
    camera->segment = (sint16)car->segment;
    pitch = (uint16)pose->angles[0];
    roll = (uint16)pose->angles[2];
    base_yaw = car->dynamics.yaw_error;
    table_yaw = (uint16)presets[mode].yaw;
    table_pitch = (uint16)presets[mode].pitch;
    yaw = (uint16)pose->angles[1];
    switch (mode)
    {
        case 0u:
            camera->follow = 0;
            camera->cockpit = 1;
            camera->projection = (sint16)distance;
            return camera_follow_update(camera);
        case 1u:
        case 2u:
        case 3u:
            roll = 0;
            pitch = 0;
            break;
        case 4u:
        case 5u:
            base_yaw = 0;
            break;
        default:
            break;
    }
    first_yaw = yaw + base_yaw;
    model_rotation(&rotation, (sint16)first_yaw, (sint16)pitch, (sint16)roll);
    model_rotation(&camera->pose.rotation, (sint16)(first_yaw + table_yaw), (sint16)(pitch + table_pitch), (sint16)roll);
    memcpy(vector, presets[mode].offset, sizeof(vector));
    model_rotate_vector(vector, &rotation, vector);
    camera->pose.position[0] = pose->position[0] + vector[0];
    camera->pose.position[1] = pose->position[1] + vector[1];
    result = pose->position[2] + vector[2];
    camera->pose.position[2] = result;
    return result;
}

/* GTMAIN.EXE 8001D8A0 */
uint32 camera_follow_update(RACE_CAMERA *camera)
{
    RACE_VEHICLE *car = camera->car;
    uint32 yaw, result;
    const MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    sint32 mode, next;
    uint32 pitch, roll, base_yaw, first_pitch, first_roll;
    static const uint32 offsets[3][3] = {
        {0, 52428,  0      },
        {0, 104857, -314572},
        {0, 117964, -445644},
    };
    ROTATION rotation = {0};
    uint32 vector[3];
    camera_projection_set(camera, camera->projection);
    mode = camera->follow;
    camera->segment = (sint16)car->segment;
    if ((uint32)mode >= 3)
        game_failure("camera follow mode", (uint32)mode);
    next = mode == 2 ? 2 : mode + 1;
    base_yaw = car->dynamics.yaw_error;
    if (!mode)
    {
        pitch = (uint16)pose->angles[0];
        roll = (uint16)pose->angles[2];
        if (camera->rear)
        {
            pitch = 0 - pitch;
            roll = 0 - roll;
        }
        first_pitch = pitch;
        first_roll = roll;
        base_yaw = 0;
    }
    else
    {
        pitch = 0;
        roll = 0;
        first_pitch = first_roll = 0;
    }
    yaw = base_yaw + (uint16)pose->angles[1];
    if (camera->rear)
        yaw += 2048;
    model_rotation(&rotation, (sint16)yaw, (sint16)first_pitch, (sint16)first_roll);
    model_rotation(&camera->pose.rotation, (sint16)yaw, (sint16)pitch, (sint16)roll);
    vector_lerp(vector, offsets[mode], offsets[next], 0);
    model_rotate_vector(vector, &rotation, vector);
    camera->pose.position[0] = pose->position[0] + vector[0];
    camera->pose.position[1] = pose->position[1] + vector[1];
    result = pose->position[2] + vector[2];
    camera->pose.position[2] = result;
    return result;
}

/* GTMAIN.EXE 8001C7F4 */
void camera_car_select(RACE_CAMERA *camera, uint32 buttons)
{
    sint32 step = 0;
    if (race_status.launch.run_mode == 2)
        return;
    if (buttons & 0x10)
        step = -1;
    if (buttons & 0x40)
        ++step;
    if (step)
    {
        RACE_VEHICLE *selected = race_car_by_rank((sint8)camera->car->dynamics.rank + step);
        if (selected)
            camera->car = selected;
    }
}

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8001DCA0 */
uint32 camera_selected_pose_prepare(RACE_CAMERA *camera)
{
    return camera_pose_prepare(camera, camera->preset, 164);
}

/* GTMAIN.EXE 8001DCC8 */
uint32 camera_follow_controls(RACE_CAMERA *camera, const RACE_PAD *pad)
{
    uint32 buttons = pad->buttons.pressed;
    uint32 held = pad->held, pressed = pad->pressed;
    sint32 mode;
    if (race_session.replay == 1)
        camera_car_select(camera, buttons);
    if (held & 0x100)
        camera->rear = 1;
    mode = camera->preference;
    if (pressed & 0x200)
        mode = mode < 2 ? mode + 1 : 0;
    camera->preference = (sint16)mode;
    camera->follow = (sint16)mode;
    if (mode <= 0)
        camera->cockpit = 1;
    camera->projection = race_status.profile.options.camera_scale;
    return camera_follow_update(camera);
}

/* GTMAIN.EXE 8001CCD4 */
uint32 vector_length10(const uint32 vector[3])
{
    uint32 x = (sint32)vector[0] >> 10;
    uint32 y = (sint32)vector[1] >> 10;
    uint32 z = (sint32)vector[2] >> 10;
    return fixed_sqrt(x * x + y * y + z * z, 0);
}

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8001D308 */
void vector_path_dispatch(uint32 output[3], const CAMERA_PATH *path)
{
    if (path->kind == 0)
        vector_path_sample(path, output);
    else
        camera_spline_position(path, output);
}

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8001CD38 */
void vector_path_sample(const CAMERA_PATH *path, uint32 output[3])
{
    uint32 count = path->count;
    uint32 sum = 0, index, segment = 0, remaining, length;
    sint32 fraction = 0;
    for (index = 0; index < count; ++index)
    {
        sum += path->points[index].duration;
    }
    if (!sum || count < 2)
    {
        for (index = 0; index < 3; ++index)
        {
            output[index] = path->points[0].position[index];
        }
        return;
    }
    remaining = (uint32)(((sint64)(sint32)sum * (sint32)race_session.camera_phase) >> 12);
    do
    {
        uint32 next = segment + 1;
        length = path->points[next].duration;
        if ((sint32)remaining < (sint32)length)
            break;
        segment = next;
        remaining -= length;
    } while (segment < count - 1);
    if (length)
        fraction = (sint32)int64_divide((sint64)(sint32)remaining * 4096, (sint32)length, 0x8001CE3C);
    if (fraction < 0)
        fraction = 0;
    else if (fraction >= 4096)
        fraction = 4096;
    if (segment + 1 >= count)
        game_failure("camera point index", segment);
    vector_lerp(output, path->points[segment].position, path->points[segment + 1].position, fraction);
}

/* Unverified drafts adapted from existing camera translations */
/* GTMAIN.EXE 8001D4DC */
uint32 camera_path_distance_update(RACE_CAMERA *camera)
{
    RACE_VEHICLE *car = camera->car;
    const MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    const CAMERA_INTERVAL *config = race_session.camera_interval;
    const CAR_MESH *params = &race_session.models[car->slot]->levels[0];
    uint32 vector[3], position[3];
    uint32 length, scaled;
    sint32 shift, divisor, distance;

    vector_path_dispatch(position, &config->tracking.path);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera->pose.position[axis] = position[axis];
    }
    camera->segment = (sint16)course_segment_find(config->range.segment, position);
    vector[0] = pose->position[0] - position[0];
    vector[1] = pose->position[1] - position[1] + 52428;
    vector[2] = pose->position[2] - position[2];
    camera_direction_matrix(&camera->pose.rotation, vector);
    length = vector_length10(vector);
    shift = params->exponent - 16;
    scaled = length * 10496;
    scaled = shift < 0 ? scaled << ((0u - shift) & 31) : (uint32)((sint32)scaled >> (shift & 31u));
    divisor = params->radius;
    if (!divisor)
        arithmetic_failure(7);
    if (scaled == 0x80000000 && divisor == -1)
        arithmetic_failure(6);
    distance = (sint32)((sint32)scaled / divisor * (uint32)config->tracking.factor) >> 12;
    if (config->tracking.first < distance)
        distance = config->tracking.first;
    else if (distance < config->tracking.second)
        distance = config->tracking.second;
    return camera_projection_set(camera, distance);
}

/* GTMAIN.EXE 8001D654 */
uint32 camera_countdown_update(RACE_CAMERA *camera)
{
    static const uint32 positions[2][3][3] = {
        {{0, 65536, -89128},   {0, 117964, -445644}, {0, 170393, -1310720}},
        {{0, 104857, -314572}, {0, 117964, -445644}, {0, 170393, -1310720}},
    };
    static const sint16 angles[2][3][3] = {
        {{-128, 0, 0}, {-128, 0, 0}, {0, 2048, 0}},
        {{0, 0, 0},    {0, 0, 0},    {0, 2048, 0}},
    };
    static const sint32 intervals[2][2] = {
        {108, 336},
        {-1,  443},
    };
    RACE_VEHICLE *car = camera->car;
    uint32 kind, index = 0, result, vector[3];
    const MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    sint32 time, duration, fraction;
    sint16 current[3], next[3], interpolated[3];
    camera_projection_set(camera, camera->projection);
    time = (sint16)race_session.countdown_ticks;
    kind = race_session.frame_interval;
    camera->segment = (sint16)car->segment;
    if (kind != 1)
        time *= 2;
    time -= 120;
    if (time < 0)
        time = 0;
    kind = race_status.profile.options.camera;
    const uint32(*path)[3] = positions[kind == 1];
    const sint16(*rotation)[3] = angles[kind == 1 || kind == 2];
    const sint32 *durations = intervals[kind == 2];
    if (time > 420)
        game_failure("countdown time", (uint32)time);
    if (time >= durations[0])
    {
        time -= durations[0];
        index = 1;
    }
    duration = durations[index];
    result = (uint32)time << 12;
    if (!duration)
    {
        arithmetic_failure(7);
        return 0;
    }
    if (duration == -1 && result == 0x80000000)
    {
        arithmetic_failure(6);
        return 0;
    }
    fraction = (sint32)result / duration;
    memcpy(current, rotation[index], sizeof(current));
    memcpy(next, rotation[index + 1], sizeof(next));
    uint16 yaw = pose->angles[1];
    current[1] = (sint16)(current[1] + yaw);
    next[1] = (sint16)(next[1] + yaw);
    angles_lerp(interpolated, current, next, fraction);
    model_rotation(&camera->pose.rotation, interpolated[1], interpolated[0], interpolated[2]);
    vector_lerp(vector, path[index], path[index + 1], fraction);
    model_rotate_vector(vector, &camera->pose.rotation, vector);
    camera->pose.position[0] = pose->position[0] + vector[0];
    camera->pose.position[1] = pose->position[1] + vector[1];
    result = pose->position[2] + vector[2];
    camera->pose.position[2] = result;
    return result;
}

/* GTMAIN.EXE 8001DD9C */
uint32 camera_countdown_mode(RACE_CAMERA *camera)
{
    if ((sint16)race_session.countdown_seconds < 2)
        camera->sequence = 0;
    return camera_countdown_update(camera);
}

/* GTMAIN.EXE 8001DDD0 */
uint32 camera_orbit_update(RACE_CAMERA *camera)
{
    RACE_VEHICLE *car = camera->car;
    uint32 angle = (uint16)camera->orbit_yaw, yaw = (uint16)car->segment, result;
    const MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    uint32 vector[3];
    camera->orbit_yaw = (sint16)(angle + 16);
    camera->orbit_pitch = -64;
    camera->orbit_offset = 0xFFFA8000;
    camera->orbit_projection = 214;
    camera->segment = (sint16)yaw;
    camera_projection_set(camera, 214);
    vector[0] = 0;
    vector[1] = 0x10000;
    vector[2] = camera->orbit_offset;
    model_rotation(&camera->pose.rotation, camera->orbit_yaw, camera->orbit_pitch, 0);
    model_rotate_vector(vector, &camera->pose.rotation, vector);
    camera->pose.position[0] = pose->position[0] + vector[0];
    camera->pose.position[1] = pose->position[1] + vector[1];
    result = pose->position[2] + vector[2];
    camera->pose.position[2] = result;
    return result;
}

static uint32 direction_scale(uint32 value, sint32 shift)
{
    if (shift < 0)
        return value << ((0u - shift) & 31);
    return (uint32)((sint32)value >> (shift & 31u));
}

static uint32 direction_divide(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        arithmetic_failure(7);
    if (denominator == 0xFFFFFFFF && numerator == 0x80000000)
        arithmetic_failure(6);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8001C870 */
uint32 camera_direction_matrix(ROTATION *matrix, const uint32 vector[3])
{
    uint32 x = vector[0];
    uint32 y = vector[1];
    uint32 z = vector[2];
    uint32 ax = (sint32)x < 0 ? 0 - x : x;
    uint32 ay = (sint32)y < 0 ? 0 - y : y;
    uint32 az = (sint32)z < 0 ? 0 - z : z;
    uint32 sx, sy, sz, square_x, square_y, square_z, root, horizontal;
    uint32 pitch_sine = 0, pitch_cosine = 4096;
    uint32 yaw_sine = 0, yaw_cosine = 4096, result;
    sint32 shift;

    xport_gte_write_data(30, ax | ay | az);
    shift = 17 - xport_gte_read_data(31);
    sx = direction_scale(x, shift);
    sy = direction_scale(y, shift);
    sz = direction_scale(z, shift);
    gte_lwc2(9, sx);
    gte_lwc2(10, sy);
    gte_lwc2(11, sz);
    xport_gte_execute(0xA00428);
    square_x = xport_gte_read_data(25);
    square_y = xport_gte_read_data(26);
    square_z = xport_gte_read_data(27);
    root = fixed_sqrt(square_x + square_y + square_z, 0);
    if (root)
    {
        horizontal = fixed_sqrt(square_x + square_z, 0);
        pitch_sine = direction_divide(sy << 12, root);
        pitch_cosine = direction_divide(horizontal << 12, root);
    }
    xport_gte_write_data(30, ax | az);
    shift = 17 - xport_gte_read_data(31);
    sz = direction_scale(z, shift);
    sx = direction_scale(x, shift);
    gte_lwc2(9, sx);
    gte_lwc2(10, sz);
    /* The second SQ leaves IR3 from the first operation unchanged */
    xport_gte_execute(0xA00428);
    square_x = xport_gte_read_data(25);
    square_z = xport_gte_read_data(26);
    root = fixed_sqrt(square_x + square_z, 0);
    if (root)
    {
        yaw_sine = direction_divide(sx << 12, root);
        yaw_cosine = direction_divide(sz << 12, root);
    }
    matrix->v[0] = (uint16)yaw_cosine;
    matrix->v[3] = 0;
    matrix->v[4] = (uint16)pitch_cosine;
    matrix->v[5] = (uint16)pitch_sine;
    matrix->v[6] = (uint16)(0 - yaw_sine);
    matrix->v[1] = (uint16) - ((sint32)(yaw_sine * pitch_sine) >> 12);
    matrix->v[2] = (uint16)((sint32)(yaw_sine * pitch_cosine) >> 12);
    matrix->v[7] = (uint16) - ((sint32)(yaw_cosine * pitch_sine) >> 12);
    result = (sint32)(yaw_cosine * pitch_cosine) >> 12;
    matrix->v[8] = (uint16)result;
    return result;
}

/* Unverified translation from complete pseudocode and original MIPS */
/* GTMAIN.EXE 8001D360 */
uint32 camera_path_phase_update(RACE_CAMERA *camera)
{
    const CAMERA_INTERVAL *config = race_session.camera_interval;
    RACE_VEHICLE *car = camera->car;
    const MODEL_POSE *pose = &race_session.visibility[car->slot].pose;
    uint32 vector[3], position[3];
    uint32 lower;

    vector_path_dispatch(position, &config->tracking.path);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        camera->pose.position[axis] = position[axis];
    }
    camera->segment = (sint16)course_segment_find(config->range.segment, position);
    vector[0] = pose->position[0] - position[0];
    vector[1] = pose->position[1] - position[1] + 52428;
    vector[2] = pose->position[2] - position[2];
    camera_direction_matrix(&camera->pose.rotation, vector);
    lower = config->tracking.first;
    return camera_projection_set(camera, ((sint32)((config->tracking.second - lower) * race_session.camera_phase) >> 12) + lower);
}
