#include <string.h>
#include "game_draft_registry.h"
#include "game_first2_registry.h"

/* Unverified drafts adapted from existing camera translations */
/* TODO Buffer adapters must expose native arrays to raw guest address callees */

uint32 gt_draft_8001DDD0(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7)
{
    return gtmain_camera_orbit_update(a0);
}

/* Original: GTMAIN.EXE:sub_8001D4DC. */ uint32 gtmain_camera_path_distance_update(uint32 camera)
{
    uint32 car = r_u32(camera + 180u);
    uint32 config = r_u32(0x800B6400u);
    uint32 params = r_u32(r_u32(car + 2336u) + 68u);
    uint8 vector[12];
    uint32 first, second, z_first, z_second, length, scaled, quotient, factor;
    sint32 shift, divisor, distance, upper, lower;

    gtmain_vector_path_dispatch(camera + 120u, config + 28u);
    w_u16(camera + 244u, (uint16)gtmain_course_segment_find(r_u16(config + 6u), xport_guest_ref(camera + 120u)));
    first = r_u32(car + 2228u);
    second = r_u32(camera + 120u);
    memcpy((vector), &(uint32){(first - second)}, sizeof(uint32));
    first = r_u32(car + 2232u);
    second = r_u32(camera + 124u);
    memcpy((vector + 4u), &(uint32){(first - second)}, sizeof(uint32));
    z_first = r_u32(car + 2236u);
    z_second = r_u32(camera + 128u);
    memcpy((vector + 4u), &(uint32){(first - second + 52428u)}, sizeof(uint32));
    memcpy((vector + 8u), &(uint32){(z_first - z_second)}, sizeof(uint32));
    gtmain_camera_direction_matrix(camera + 140u, vector);
    length = gtmain_vector_length10(vector);
    shift = r_s16(params + 76u) - 16;
    scaled = length * 10496u;
    scaled = shift < 0 ? scaled << ((0u - (uint32)shift) & 31u) : (uint32)((sint32)scaled >> ((uint32)shift & 31u));
    divisor = r_s16(params + 78u);
    if (!divisor)
        gt_draft_exception(7u);
    if (scaled == 0x80000000u && divisor == -1)
        gt_draft_exception(6u);
    quotient = (uint32)((sint32)scaled / divisor);
    factor = r_u16(config + 20u);
    upper = r_u16(config + 16u);
    lower = r_u16(config + 18u);
    distance = (sint32)(quotient * factor) >> 12;
    if (upper < distance)
        distance = upper;
    else if (distance < lower)
        distance = lower;
    return gtmain_camera_projection_set(camera, distance);
}

uint32 gt_draft_8001D654(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7)
{
    return gtmain_camera_countdown_update(a0);
}

/* Original: GTMAIN.EXE:sub_8001D654. */ uint32 gtmain_camera_countdown_update(uint32 camera)
{
    uint32 car = r_u32(camera + 180u), positions, angles, intervals, kind, index = 0, table, result;
    sint32 time, duration, fraction;
    uint8 current[6], next[6], interpolated[6], vector[12];
    gtmain_camera_projection_set(camera, r_s16(camera + 262u));
    time = r_s16(0x800B6312u);
    result = r_u16(car + 20u);
    kind = r_u32(0x800B6318u);
    w_u16(camera + 244u, result);
    if (kind != 1u)
        time *= 2;
    time -= 120;
    if (time < 0)
        time = 0;
    kind = r_u8(0x800CB75Du);
    positions = kind == 1u ? 0x8008F278u : 0x8008F254u;
    angles = kind == 1u || kind == 2u ? 0x8008F2B4u : 0x8008F29Cu;
    intervals = kind == 2u ? 0x8008F2D4u : 0x8008F2CCu;
    for (;;)
    {
        duration = r_s32(intervals + 4u * index);
        if (time < duration)
            break;
        ++index;
        time = (sint32)((uint32)time - (uint32)duration);
        if (index >= 3u)
            break;
    }
    result = (uint32)time << 12;
    if (!duration)
    {
        gt_draft_exception(7u);
        return 0;
    }
    if (duration == -1 && result == 0x80000000u)
    {
        gt_draft_exception(6u);
        return 0;
    }
    fraction = (sint32)result / duration;
    table = angles + 8u * index;
    memcpy((current + 2u), &(uint16){(uint32)((uint16)(r_u16(car + 2242u) + r_u16(table + 2u)))}, sizeof(uint16));
    memcpy((current), &(uint16){(uint32)(r_u16(table))}, sizeof(uint16));
    memcpy((current + 4u), &(uint16){(uint32)(r_u16(table + 4u))}, sizeof(uint16));
    memcpy((next + 2u), &(uint16){(uint32)((uint16)(r_u16(car + 2242u) + r_u16(table + 10u)))}, sizeof(uint16));
    memcpy((next), &(uint16){(uint32)(r_u16(table + 8u))}, sizeof(uint16));
    memcpy((next + 4u), &(uint16){(uint32)(r_u16(table + 12u))}, sizeof(uint16));
    gtmain_angles_lerp(interpolated, current, next, fraction);
    gtmain_model_rotation(xport_guest_ref(camera + 140u), (sint16)(*(uint16 *)memcpy(&(uint16){0}, (interpolated + 2u), sizeof(uint16))), (sint16)(*(uint16 *)memcpy(&(uint16){0}, (interpolated), sizeof(uint16))), (sint16)(*(uint16 *)memcpy(&(uint16){0}, (interpolated + 4u), sizeof(uint16))));
    gtmain_vector_lerp(xport_host_ref(vector), positions + 12u * index, positions + 12u * index + 12u, fraction);
    gtmain_model_rotate_vector(xport_host_ref(vector), xport_guest_ref(camera + 140u), xport_host_ref(vector));
    w_u32(camera + 120u, r_u32(car + 2228u) + (*(uint32 *)memcpy(&(uint32){0}, (vector), sizeof(uint32))));
    w_u32(camera + 124u, r_u32(car + 2232u) + (*(uint32 *)memcpy(&(uint32){0}, (vector + 4u), sizeof(uint32))));
    result = r_u32(car + 2236u) + (*(uint32 *)memcpy(&(uint32){0}, (vector + 8u), sizeof(uint32)));
    w_u32(camera + 128u, result);
    return result;
}

/* Original: GTMAIN.EXE:sub_8001DD9C. */ uint32 gtmain_camera_countdown_mode(uint32 camera)
{
    if (r_s16(0x800B63DEu) < 2)
        w_u8(camera + 253u, 0);
    return gtmain_camera_countdown_update(camera);
}

/* Original: GTMAIN.EXE:sub_8001DDD0. */ uint32 gtmain_camera_orbit_update(uint32 camera)
{
    uint32 car = r_u32(camera + 180u), angle = r_u16(camera + 264u), yaw = r_u16(car + 20u), result;
    uint8 vector[12];
    w_u16(camera + 264u, angle + 16u);
    w_u16(camera + 266u, (uint16)-64);
    w_u32(camera + 268u, 0xFFFA8000u);
    w_u32(camera + 272u, 214u);
    w_u16(camera + 244u, yaw);
    gtmain_camera_projection_set(camera, 214);
    memcpy((vector), &(uint32){(0)}, sizeof(uint32));
    memcpy((vector + 4u), &(uint32){(0x10000u)}, sizeof(uint32));
    memcpy((vector + 8u), &(uint32){(r_u32(camera + 268u))}, sizeof(uint32));
    gtmain_model_rotation(xport_guest_ref(camera + 140u), r_s16(camera + 264u), r_s16(camera + 266u), 0);
    gtmain_model_rotate_vector(xport_host_ref(vector), xport_guest_ref(camera + 140u), xport_host_ref(vector));
    w_u32(camera + 120u, r_u32(car + 2228u) + (*(uint32 *)memcpy(&(uint32){0}, (vector), sizeof(uint32))));
    w_u32(camera + 124u, r_u32(car + 2232u) + (*(uint32 *)memcpy(&(uint32){0}, (vector + 4u), sizeof(uint32))));
    result = r_u32(car + 2236u) + (*(uint32 *)memcpy(&(uint32){0}, (vector + 8u), sizeof(uint32)));
    w_u32(camera + 128u, result);
    return result;
}
