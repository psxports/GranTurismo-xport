#include <string.h>

#include "game_services.h"
#include "game_state.h"
#include "psx_gte.h"

const uint8 course_primitive_strides[8] = {12, 12, 20, 24, 12, 12, 20, 24};

static sint32 collision_sub_checked(sint32 first, sint32 second)
{
    sint64 result = (sint64)first - second;
    if (result < -2147483648LL || result > 2147483647LL)
        game_failure("Original collision SUB overflow", 0x80024398);
    return (sint32)result;
}

/* GTMAIN.EXE 8002445C */
const CAMERA_INTERVAL *course_interval_find(sint32 lap, sint32 progress)
{
    uint32 course_length = course_track.length;
    uint32 count = course_track.interval_count, index;
    if (course_track.lap_count && course_track.lap_count < lap)
        lap = (sint32)(lap - 1u) % course_track.lap_count + 1;
    for (index = 0; index < count; ++index)
    {
        const CAMERA_INTERVAL *record = &course_track.intervals[index];
        sint32 first_lap = record->range.first_lap, last_lap = record->range.last_lap;
        uint32 end;
        sint32 begin;
        sint32 current;
        if (lap < first_lap || last_lap < lap)
            continue;
        end = record->range.end;
        begin = record->range.begin;
        current = progress;
        if ((sint32)end < begin)
            end += course_length;
        if (first_lap < lap)
            current += course_length;
        if (current >= begin && current < (sint32)end)
            return record;
    }
    return 0;
}

/* GTMAIN.EXE 800241DC */
void collision_probe_segment(CONTACT_PROBE probes[4], const COURSE_SEGMENT *segment)
{
    uint32 result, count = segment->edge_count, index;
    const uint32 *edges = segment->edges;
    const COURSE_VERTEX *vertices = segment->meshes[0].vertices;
    CONTACT_PROBE *current;
    uint32 packed_first, packed_second;
    if (!count)
        return;
    {
        uint32 x_origin = segment->header.center[0] & 0xFFF00000;
        uint32 z_origin = segment->header.center[2] & 0xFFF00000;
        for (index = 0; index < 4; ++index)
        {
            CONTACT_PROBE *probe = &probes[index];
            uint32 a = probe->old_x, b = probe->old_z;
            uint32 c = probe->new_x, d = probe->new_z;
            uint32 x1 = (sint32)(a - x_origin) >> 8;
            uint32 z1 = (sint32)(b - z_origin) >> 8;
            uint32 x2 = (sint32)(c - x_origin) >> 8;
            uint32 z2 = (sint32)(d - z_origin) >> 8;
            uint32 dx = x2 - x1, dz = z2 - z1;
            probe->packed_start = (uint16)x1 | z1 << 16;
            probe->packed_end = (uint16)z2 | x2 << 16;
            if (x1 + 32767 > 65534 || x2 + 32767 > 65534 || z1 + 32767 > 65534 || z2 + 32767 > 65534)
                dx = dz = 0;
            probe->packed_normal = (uint16)(0 - dz) | dx << 16;
        }
    }
    gte_lwc2(1, 0);
    gte_lwc2(3, 0);
    gte_ctc2(0, 4);
    gte_ctc2(0, 12);
    current = probes;
    packed_first = current->packed_start;
    packed_second = current->packed_end;
    while (count)
    {
        uint32 pair = edges[0];
        if ((uint16)pair >= segment->meshes[0].vertex_count || pair >> 16 >= segment->meshes[0].vertex_count)
            game_failure("course edge", pair);
        uint32 first = vertices[(uint16)pair].xz;
        uint32 second = vertices[pair >> 16].xz;
        --count;
        gte_lwc2(0, edges[1]);
        gte_ctc2(first, 3);
        gte_ctc2(first, 8);
        gte_ctc2(second, 11);
        for (index = 4; index;)
        {
            CONTACT_PROBE *next;
            sint32 third;
            sint32 a;
            uint32 b;
            sint32 difference;
            gte_ctc2(packed_first, 0);
            gte_ctc2(packed_second, 1);
            gte_ctc2(packed_second, 2);
            --index;
            xport_gte_execute(0x406012);
            gte_ctc2(packed_second, 9);
            gte_ctc2(packed_second, 10);
            gte_lwc2(2, current->packed_normal);
            next = index ? current + 1 : probes;
            packed_first = next->packed_start;
            packed_second = next->packed_end;
            third = xport_gte_read_data(27);
            a = collision_sub_checked(xport_gte_read_data(25), third);
            b = collision_sub_checked(xport_gte_read_data(26), third);
            xport_gte_execute(0x42E012);
            result = a ^ b;
            difference = a - b;
            if ((sint32)result < 0)
            {
                uint32 middle = xport_gte_read_data(26);
                uint32 begin = xport_gte_read_data(25);
                result = begin - middle ^ xport_gte_read_data(27) - middle;
                if ((sint32)result < 0)
                {
                    sint32 previous = current->fraction;
                    result = (uint32)int64_divide((sint64)a * 4096, difference, 0x800243F4);
                    if ((sint32)result < previous)
                    {
                        uint32 normal = xport_gte_read_data(0);
                        current->fraction = result;
                        current->sine = (uint16)(normal >> 16);
                        current->cosine = (uint16) - ((sint16)normal);
                    }
                }
            }
            current = next;
        }
        edges += 2;
    }
}

/* GTMAIN.EXE 80023F30 */
void collision_probes_update(uint32 segment_index, CONTACT_PROBE probes[4])
{
    if (segment_index >= course_track.segment_count)
        game_failure("probe segment", segment_index);
    const COURSE_SEGMENT *segment = &course_track.segments[segment_index];
    for (uint32 index = 0; index < 4; ++index)
    {
        probes[index].fraction = 4096;
    }
    collision_probe_segment(probes, segment);
    collision_probe_segment(probes, &course_track.segments[segment->header.next]);
    collision_probe_segment(probes, &course_track.segments[segment->header.previous]);
}

static sint32 collision_clip(uint32 point, uint32 first, uint32 second)
{
    gte_lwc2(15, point);
    gte_lwc2(15, first);
    gte_lwc2(15, second);
    xport_gte_execute(0x1400006);
    return xport_gte_read_data(24);
}

/* GTMAIN.EXE 80024EF8 */
const uint32 *collision_polygon_find(const COURSE_SEGMENT *segment, const uint32 position[3])
{
    const COLLISION_GRID *grid = &segment->grid;
    uint32 z_origin = segment->header.center[2], z_position = position[2];
    uint32 x = (sint32)(position[0] - (segment->header.center[0] & 0xFFF00000)) >> 8;
    uint32 z = (sint32)(z_position - (z_origin & 0xFFF00000)) >> 8;
    uint32 x_cell = (sint32)(x - (uint32)grid->x) >> (grid->shift_x & 31u);
    uint32 z_cell = (sint32)(z - (uint32)grid->z) >> (grid->shift_z & 31u);
    uint32 cell, count, point;
    const COURSE_MESH *mesh = &segment->meshes[0];
    const COURSE_VERTEX *vertices = mesh->vertices;
    if (x_cell >= 4 || z_cell >= 4)
        return 0;
    point = x & 65535 | z << 16;
    cell = z_cell * 4 + x_cell;
    count = grid->counts[cell];
    const uint32 *list = segment->cells[cell];
    while (count)
    {
        uint32 code = *list++, type = code >> 16 & 7;
        const uint32 *polygon = mesh->primitives[type] + (uint16)code * (course_primitive_strides[type] / 4);
        uint32 flags = polygon[0], flags_second = polygon[1];
        uint32 first = vertices[flags & 511].xz;
        uint32 second = vertices[flags >> 9 & 511].xz;
        uint32 third, fourth;
        sint32 clipped;
        --count;
        clipped = collision_clip(point, first, second);
        third = vertices[flags >> 18 & 511].xz;
        if (clipped >= 0)
        {
            clipped = collision_clip(point, second, third);
            fourth = flags & 0x40000000 ? vertices[flags_second & 511].xz : 0;
            if (clipped >= 0)
            {
                if (!(flags & 0x40000000))
                    clipped = collision_clip(point, third, first);
                else
                {
                    clipped = collision_clip(point, third, fourth);
                    if (clipped >= 0)
                        clipped = collision_clip(point, fourth, first);
                }
                if (clipped >= 0)
                    return polygon;
            }
        }
    }
    return 0;
}

/* GTMAIN.EXE 80025684 */
uint32 collision_polygon_height(const COURSE_SEGMENT *segment, const uint32 *polygon, const uint32 position[3])
{
    uint32 x_origin = segment->header.center[0], x_position = position[0];
    uint32 z_origin = segment->header.center[2], z_position = position[2];
    uint32 x = (sint32)(x_position - (x_origin & 0xFFF00000)) >> 8;
    uint32 z = (sint32)(z_position - (z_origin & 0xFFF00000)) >> 8;
    uint32 y_origin = segment->header.center[1], flags = polygon[0];
    const COURSE_VERTEX *vertices = segment->meshes[0].vertices;
    uint32 flags_second = polygon[1];
    const COURSE_VERTEX *first_address = &vertices[flags & 511];
    const COURSE_VERTEX *second_address = &vertices[flags >> 9 & 511];
    const COURSE_VERTEX *third_address = &vertices[flags >> 18 & 511];
    const COURSE_VERTEX *first, *second;
    sint16 origin[3];
    uint32 quotient = 0;
    if (flags & 0x40000000)
    {
        const COURSE_VERTEX *fourth_address = &vertices[flags_second & 511];
        const COURSE_VERTEX *addresses[4];
        uint32 mask = 0, index;
        uint32 center_x;
        uint32 center_z;
        addresses[0] = first_address;
        addresses[1] = second_address;
        addresses[2] = third_address;
        addresses[3] = fourth_address;
        for (index = 0; index < 3; ++index)
        {
            sint32 sum = 0;
            for (uint32 i = 0; i < 4; ++i)
            {
                const COURSE_VERTEX *v = addresses[i];
                sum += index == 0 ? v->x : index == 1 ? v->z : v->y;
            }
            origin[index] = (sint16)(sum / 4);
        }
        center_x = origin[0];
        center_z = origin[1];
        gte_ctc2(x - center_x, 0);
        gte_ctc2(z - center_z, 2);
        {
            uint32 packed = addresses[0]->xz;
            for (index = 0; index < 4; ++index)
            {
                gte_lwc2(9, ((sint16)packed) - center_x);
                gte_lwc2(10, ((sint32)packed >> 16) - center_z);
                xport_gte_execute(0x170000C);
                if (index < 3)
                    packed = addresses[index + 1]->xz;
                if ((sint32)xport_gte_read_data(27) > 0)
                    mask |= 1u << index;
            }
        }
        switch (mask)
        {
            case 1:
            case 3:
            case 7:
                first_address = fourth_address;
                second_address = addresses[0];
                break;
            case 4:
            case 12:
            case 13:
                first_address = addresses[1];
                second_address = addresses[2];
                break;
            case 8:
            case 9:
            case 11:
                first_address = addresses[2];
                second_address = addresses[3];
                break;
            default:
                first_address = addresses[0];
                second_address = addresses[1];
                break;
        }
    }
    else
    {
        origin[1] = third_address->z;
        origin[0] = third_address->x;
        origin[2] = third_address->y;
    }
    first = first_address;
    second = second_address;
    {
        uint32 b_z = second->z - origin[1];
        uint32 dx = x - origin[0];
        uint32 b_x = second->x - origin[0];
        uint32 dz = z - origin[1];
        uint32 a_x = first->x - origin[0];
        uint32 origin_y = origin[2];
        uint32 a_z = first->z - origin[1];
        uint32 denominator = a_x * b_z - a_z * b_x;
        uint64 sum = (sint64)(sint32)(first->y - origin_y) * (sint32)(b_z * dx - b_x * dz) + (uint64)((sint64)(sint32)(second->y - origin_y) * (sint32)(a_x * dz - a_z * dx));
        if (denominator)
            quotient = (uint32)int64_divide(sum << 8, ((sint32)denominator), 0x80025A38);
        return quotient + (origin_y << 8) + (y_origin & 0xFFF00000);
    }
}

/* GTMAIN.EXE 80025A5C */
uint32 collision_query(GROUND_QUERY *query)
{
    const uint32 *position = query->position;
    uint16 index = (uint16)course_segment_find(query->segment, position);
    const COURSE_SEGMENT *owner, *segment;
    const uint32 *polygon;
    uint32 result;
    query->segment = index;
    owner = &course_track.segments[index];
    segment = owner;
    polygon = collision_polygon_find(segment, position);
    if (!polygon)
    {
        segment = &course_track.segments[owner->header.next];
        polygon = collision_polygon_find(segment, position);
    }
    if (!polygon)
    {
        segment = &course_track.segments[owner->header.previous];
        polygon = collision_polygon_find(segment, position);
    }
    if (polygon)
    {
        uint32 flags = polygon[1];
        query->material = (uint8)(flags >> 28);
        if (query->material >= 8)
            game_failure("course surface index", query->material);
        query->surface = (uint8)(flags >> 23 & 3);
        query->flags = (uint8)(flags >> 25 & 3);
        result = collision_polygon_height(segment, polygon, position);
    }
    else
    {
        result = 0x7FFFFFFF;
        query->material = 7;
        query->surface = 4;
        query->flags = 0;
    }
    query->height = result;
    return result;
}

/* GTMAIN.EXE 80024628 */
void collision_edges_end(COURSE_READER *reader, COURSE_SEGMENT *segment)
{
    memcpy(&segment->edge_count, course_take(reader, 1, 4), 4);
    segment->edges = course_take(reader, segment->edge_count, 8);
}

/* GTMAIN.EXE 800246E8 */
void collision_values_end(COURSE_READER *reader, COURSE_SEGMENT *segment)
{
    memcpy(&segment->visible_count, course_take(reader, 1, 2), 2);
    segment->visible = course_take(reader, segment->visible_count | 1, 2);
    for (uint32 i = 0; i < segment->visible_count; ++i)
    {
        uint32 index = segment->visible[i] & 0x3FFF;
        if (index >= course_track.segment_count)
            game_failure("visible segment", index);
    }
}

/* GTMAIN.EXE 80024640 */
void collision_grid_relocate(COURSE_READER *reader, COURSE_SEGMENT *segment)
{
    memcpy(&segment->grid, course_take(reader, 1, 104), sizeof(segment->grid));
    for (uint32 cell = 0; cell < 16; ++cell)
    {
        uint32 count = segment->grid.counts[cell];
        segment->cells[cell] = course_take(reader, count, 4);
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 code = segment->cells[cell][i];
            if ((uint16)code >= segment->meshes[0].counts[code >> 16 & 7])
                game_failure("collision primitive", code);
            uint32 type = code >> 16 & 7, vertices = segment->meshes[0].vertex_count;
            const uint32 *polygon = segment->meshes[0].primitives[type] + (uint16)code * (course_primitive_strides[type] / 4);
            if ((polygon[0] & 511) >= vertices || (polygon[0] >> 9 & 511) >= vertices || (polygon[0] >> 18 & 511) >= vertices || polygon[0] & 0x40000000 && (polygon[1] & 511) >= vertices)
                game_failure("collision vertex", code);
        }
    }
}

/* GTMAIN.EXE 80024704 */
void course_segments_relocate(COURSE_READER *reader)
{
    const uint8 *header = course_take(reader, 1, 12);
    memcpy(&course_track.length, header, 4);
    memcpy(&course_track.segment_count, header + 4, 2);
    memcpy(&course_track.attribute_count, header + 6, 2);
    uint32 count = course_track.segment_count;
    if (!count || count > 219)
        game_failure("track segments", count);
    course_take(reader, count, 4);
    for (uint32 i = 0; i < count; ++i)
    {
        COURSE_SEGMENT *segment = &course_track.segments[i];
        memcpy(&segment->header, course_take(reader, 1, 164), sizeof(segment->header));
        if (segment->header.previous >= count || segment->header.next >= count)
            game_failure("segment link", i);
        course_mesh_relocate(reader, &segment->meshes[0]);
        course_mesh_relocate(reader, &segment->meshes[1]);
        collision_edges_end(reader, segment);
        collision_grid_relocate(reader, segment);
        collision_values_end(reader, segment);
    }
    course_track.attributes = course_take(reader, course_track.attribute_count, 32);
    uint32 count_extra;
    memcpy(&count_extra, course_take(reader, 1, 4), 4);
    course_take(reader, count_extra, 16);
}

/* GTMAIN.EXE 80024860 */
void distance_groups_relocate(COURSE_READER *reader)
{
    memcpy(&course_track.group_count, course_take(reader, 1, 4), 4);
    if (course_track.group_count > 71)
        game_failure("course groups", course_track.group_count);
    course_take(reader, course_track.group_count, 4);
    for (uint32 i = 0; i < course_track.group_count; ++i)
    {
        COURSE_GROUP *group = &course_track.groups[i];
        memcpy(&group->count, course_take(reader, 1, 2), 2);
        memcpy(&group->flags, course_take(reader, 1, 2), 2);
        if (group->count > 4)
            game_failure("course group levels", group->count);
        for (uint32 j = 0; j < group->count; ++j)
        {
            memcpy(&group->distance[j], course_take(reader, 1, 4), 4);
            memcpy(&group->indices[j], course_take(reader, 1, 4), 4);
        }
    }
}

/* GTMAIN.EXE 800248B4 */
void distance_groups_bind(void)
{
    for (uint32 i = 0; i < course_track.group_count; ++i)
    {
        COURSE_GROUP *group = &course_track.groups[i];
        uint32 indices[4];
        memcpy(indices, group->indices, sizeof(indices));
        for (uint32 j = 0; j < group->count; ++j)
        {
            uint32 index = indices[j];
            if (index != 0xFFFFFFFF && index >= course_track.model_count)
                game_failure("course model index", index);
            uint32 value = (sint32)group->distance[j] >> 14;
            group->distance[j] = value * value;
            group->models[j] = index == 0xFFFFFFFF ? NULL : &course_track.models[index];
        }
    }
}

/* GTMAIN.EXE 800249FC */
void object_tail_end(COURSE_READER *reader, CAMERA_PATH *path)
{
    memcpy(&path->kind, course_take(reader, 1, 2), 2);
    memcpy(&path->count, course_take(reader, 1, 2), 2);
    if (!path->count)
        game_failure("empty camera path", 0);
    if (path->kind == 0)
        path->points = course_take(reader, path->count, sizeof(CAMERA_POINT));
    else if (path->kind == 1)
        path->splines = course_take(reader, path->count, sizeof(CAMERA_SPLINE));
    else
        game_failure("camera path type", path->kind);
}

/* GTMAIN.EXE 80024A50 */
void object_records_relocate(COURSE_READER *reader)
{
    memcpy(&course_track.interval_count, course_take(reader, 1, 2), 2);
    memcpy(&course_track.lap_count, course_take(reader, 1, 2), 2);
    if (course_track.interval_count > 116)
        game_failure("camera intervals", course_track.interval_count);
    course_take(reader, course_track.interval_count, 4);
    for (uint32 i = 0; i < course_track.interval_count; ++i)
    {
        CAMERA_INTERVAL *interval = &course_track.intervals[i];
        memcpy(&interval->range, course_take(reader, 1, sizeof(CAMERA_RANGE)), sizeof(CAMERA_RANGE));
        switch (interval->range.kind)
        {
            case 0:
            case 3:
            {
                const uint8 *parameters = course_take(reader, 1, interval->range.kind ? 12 : 8);
                memcpy(&interval->tracking.first, parameters, 2);
                memcpy(&interval->tracking.second, parameters + 2, 2);
                if (interval->range.kind)
                    memcpy(&interval->tracking.factor, parameters + 4, 2);
                object_tail_end(reader, &interval->tracking.path);
                break;
            }
            case 1:
                memcpy(&interval->fixed, course_take(reader, 1, 24), 24);
                break;
            case 2:
                memcpy(&interval->relative, course_take(reader, 1, 4), 4);
                break;
            default:
                game_failure("camera interval type", interval->range.kind);
        }
    }
}

static sint32 response_neg(sint32 value)
{
    return 0u - value;
}

static sint32 response_add(sint32 first, sint32 second)
{
    return first + (uint32)second;
}

static sint32 response_sub(sint32 first, sint32 second)
{
    return first - (uint32)second;
}

static sint32 response_low(sint32 first, sint32 second)
{
    return (sint32)(first * (uint32)second) / 4096;
}

static sint32 response_wide(sint32 first, sint32 second)
{
    return (sint32)((sint64)first * second / 4096);
}

/* GTMAIN.EXE 80062B84 */
void race_pair_clip_publish(RACE_VEHICLE *cars, sint32 count)
{
    sint32 index, other;
    for (index = 0; index < count; ++index)
    {
        RACE_VEHICLE *car = &cars[index];
        uint32 slot = 0;
        if (car->dynamics.ghost || car->dynamics.route == 4)
            continue;
        for (other = 0; other < count; ++other)
        {
            RACE_VEHICLE *other_car;
            sint32 corner, side, fraction;
            if (other == index)
                continue;
            other_car = &cars[other];
            if (!other_car->dynamics.ghost && other_car->dynamics.route != 4)
            {
                fraction = race_pair_clip(index, slot, &car->dynamics, &corner, &side);
                CAR_CONTACT *contact = &collision_cache.pairs[index][slot];
                contact->fraction = (sint16)fraction;
                contact->corner = (sint8)corner;
                contact->side = (sint8)side;
            }
            ++slot;
        }
    }
}

/* GTMAIN.EXE 8005FDE8 */
sint32 race_suspension_response(VEHICLE_DYNAMICS *car, WHEEL_STATE *contact, sint32 height, SPRING_PARAMETERS *parameters, uint32 *inactive_count)
{
    sint32 limit = (sint16)parameters->maximum, compression, velocity, force, damping, value, sum;
    if (limit < height)
    {
        contact->compression = (uint16)limit;
        contact->active = 0;
        *inactive_count += 1;
        contact->load = 0;
        value = parameters->weight;
        contact->damping = 0;
        contact->spring_force = response_neg(value);
        return response_neg(parameters->weight);
    }
    contact->active = 1;
    limit = (sint16)parameters->minimum;
    compression = height < limit ? limit : height;
    value = (sint16)contact->compression;
    limit = car->inverse_step;
    velocity = response_wide(response_sub(height, value), limit);
    contact->compression_velocity = velocity;
    force = response_neg(response_low(compression, parameters->stiffness));
    if (compression < 0)
    {
        value = response_low(compression, compression);
        value = response_wide(value, parameters->quadratic);
        force = response_add(force, value);
    }
    limit = parameters->limit[1];
    if (velocity >= limit)
        damping = response_neg(parameters->peak[1]);
    else
    {
        limit = parameters->speed[1];
        value = response_sub(velocity, limit);
        if (limit < velocity)
        {
            sint32 coefficient = parameters->slope[1];
            damping = response_neg(parameters->damping[1]);
            damping = response_sub(damping, response_low(value, coefficient));
        }
        else if (velocity > 0)
            damping = response_neg(response_low(velocity, parameters->rate[1]));
        else
        {
            limit = response_neg(parameters->limit[0]);
            if (velocity <= limit)
                damping = parameters->peak[0];
            else
            {
                limit = parameters->speed[0];
                value = response_add(velocity, limit);
                if (velocity < response_neg(limit))
                {
                    value = response_low(value, parameters->slope[0]);
                    damping = response_sub(parameters->damping[0], value);
                }
                else if (velocity < 0)
                    damping = response_neg(response_low(velocity, parameters->rate[0]));
                else
                    damping = 0;
            }
        }
    }
    contact->spring_force = force;
    force = contact->spring_force;
    contact->compression = (uint16)compression;
    contact->damping = damping;
    value = parameters->weight;
    sum = response_add(force, damping);
    value = response_add(sum, value);
    contact->load = value;
    if (value < 0)
        contact->load = 0;
    return sum;
}

static sint32 pair_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

static sint32 pair_sub(sint32 a, sint32 b)
{
    return a - (uint32)b;
}

static sint32 pair_neg(sint32 a)
{
    return 0u - a;
}

static sint32 pair_low(sint32 a, sint32 b)
{
    return (sint32)(a * (uint32)b) / 4096;
}

static sint32 pair_fixed(sint64 value)
{
    return (sint32)(value / 4096);
}

static sint32 pair_projection(const uint16 basis[3], sint32 x, sint32 z, sint32 y, int wide)
{
    sint32 first, second, third, coefficient;
    coefficient = (sint16)basis[0];
    first = wide ? pair_fixed((sint64)coefficient * x) : pair_low(coefficient, x);
    coefficient = (sint16)basis[1];
    second = wide ? pair_fixed((sint64)coefficient * z) : pair_low(coefficient, z);
    coefficient = (sint16)basis[2];
    third = wide ? pair_fixed((sint64)coefficient * y) : pair_low(coefficient, y);
    return pair_add(pair_add(first, second), third);
}

static void pair_regions(VEHICLE_DYNAMICS *car, sint32 forward, sint32 lateral, sint32 front, sint32 back, sint32 width)
{
    sint32 negative_half = pair_neg(width) / 2, positive_half = width / 2;
    if (front < forward)
    {
        if (lateral < negative_half)
        {
            car->proximity[1] = 2;
            return;
        }
        if (positive_half < lateral)
        {
            car->proximity[2] = 2;
            return;
        }
        car->proximity[0] = 2;
        car->proximity[lateral <= 0 ? 1 : 2] = 1;
        return;
    }
    if (forward < pair_neg(back))
    {
        if (lateral < negative_half)
        {
            car->proximity[5] = 2;
            return;
        }
        if (positive_half < lateral)
        {
            car->proximity[6] = 2;
            return;
        }
        car->proximity[7] = 2;
        car->proximity[lateral <= 0 ? 5 : 6] = 1;
        return;
    }
    car->proximity[lateral < 0 ? 3 : 4] = 2;
    if (lateral < 0)
        car->proximity[forward > 0 ? 1 : 5] = 1;
    else
        car->proximity[forward > 0 ? 2 : 6] = 1;
}

static sint32 pair_divide(sint32 numerator, sint32 denominator)
{
    if (!denominator)
    {
        arithmetic_failure(7);
        return 0;
    }
    if (denominator == -1 && (uint32)numerator == 0x80000000)
    {
        arithmetic_failure(6);
        return 0;
    }
    return numerator / denominator;
}

static void pair_braking(VEHICLE_DYNAMICS *car, sint32 gap, sint32 lateral, sint32 width, sint32 dx, sint32 dz, sint32 dy, int reverse)
{
    sint32 velocity, quotient, numerator;
    if (!(sint8)car->mode && !car->behavior)
        return;
    if (gap <= 0 || !(pair_neg(width) < lateral && lateral < width))
        return;
    velocity = pair_projection(car->body.forward, dx, dz, dy, 1);
    if (reverse)
        velocity = pair_neg(velocity);
    if (velocity < -40968)
        car->braking_distance = 4096;
    else if (velocity < -1138)
    {
        numerator = (uint32)gap << 12;
        quotient = reverse ? pair_neg(pair_divide(numerator, velocity)) : pair_divide(numerator, pair_neg(velocity));
        if (quotient < 12288)
            car->braking_distance = 2048;
    }
    if (!car->braking_distance && gap < 4096)
        car->braking_distance = 1024;
}

static void pair_wake(VEHICLE_DYNAMICS *car, VEHICLE_DYNAMICS *other, sint32 forward, sint32 lateral, sint32 width, uint32 caller)
{
    sint32 attenuation = (sint16)car->wake, speed, value;
    if (attenuation == 4096)
        return;
    speed = other->forward_speed;
    if (speed <= 113800 || forward >= 0 || !(pair_neg(speed) < forward) || !(pair_neg(width) < lateral && lateral < width))
        return;
    value = pair_add(forward, speed);
    value = (sint32)int64_divide((sint64)value * 4096, speed, caller);
    value = pair_add(value, attenuation);
    car->wake = (uint16)value;
    if ((sint16)value > 4096)
        car->wake = 4096;
}

/* GTMAIN.EXE 80068150 */
void race_pair_proximity_update(VEHICLE_DYNAMICS *first_car, VEHICLE_DYNAMICS *second_car)
{
    VEHICLE_DYNAMICS *a = first_car, *b = second_car;
    sint32 az, ay, by, dx, dz, dy, distance, temporary, vertical;
    sint32 forward_a, side_a, forward_b, side_b, front_a, back_a, width_a, front_b, back_b, width_b;
    sint32 avx, avz, avy, bvx, bvz, bvy, vx, vz, vy, width;
    if (a->ghost)
        return;
    if (b->ghost)
        return;
    if (a->route == 4)
        return;
    if (b->route == 4)
        return;

    if ((a->lap_flags & 16u) != (b->lap_flags & 16u))
        return;
    az = a->body.position[1];
    ay = a->body.position[2];
    dx = pair_sub(a->body.position[0], b->body.position[0]);
    by = b->body.position[2];
    dz = pair_sub(az, b->body.position[1]);
    dy = pair_sub(ay, by);
    if (dx < 0)
        dx = pair_neg(dx);
    if (dz < 0)
        dz = pair_neg(dz);
    if (dy < 0)
        dy = pair_neg(dy);
    if (dx < dz)
    {
        temporary = dx;
        dx = dz;
        dz = temporary;
    }
    if (dx < dy)
    {
        temporary = dx;
        dx = dy;
        dy = temporary;
    }
    distance = pair_add(dx, pair_add(dz, dy) >> 2);
    if (distance > 409600)
        return;
    temporary = (sint16)b->parameters.height;
    vertical = pair_sub(b->body.position[2], a->body.position[2]);
    width_a = (sint16)a->parameters.height;
    if (vertical < pair_neg(pair_add(temporary, 20480)))
        return;
    if (pair_add(width_a, 20480) < vertical)
        return;
    dx = pair_sub(b->body.position[0], a->body.position[0]);
    dz = pair_sub(b->body.position[1], a->body.position[1]);
    dy = vertical;
    forward_a = pair_projection(a->body.forward, dx, dz, dy, 0);
    side_a = pair_projection(a->body.lateral, dx, dz, dy, 0);
    forward_b = pair_neg(pair_projection(b->body.forward, dx, dz, dy, 0));
    side_b = pair_neg(pair_projection(b->body.lateral, dx, dz, dy, 0));
    avx = a->velocity[0];
    front_a = a->parameters.front;
    back_a = a->parameters.rear;
    width_a = (sint16)a->parameters.width;
    front_b = b->parameters.front;
    back_b = b->parameters.rear;
    width_b = (sint16)b->parameters.width;
    avz = a->velocity[1];
    avy = a->velocity[2];
    bvx = b->velocity[0];
    bvz = b->velocity[1];
    bvy = b->velocity[2];
    if (distance <= 81920)
    {
        vx = pair_sub(bvx, avx);
        vz = pair_sub(bvz, avz);
        vy = pair_sub(bvy, avy);
        width = pair_add(width_a, width_b);
        pair_regions(a, forward_a, side_a, pair_add(back_b, front_a), pair_add(front_b, back_a), width);
        pair_regions(b, forward_b, side_b, pair_add(back_a, front_b), pair_add(front_a, back_b), width);
        pair_braking(a, pair_sub(pair_sub(forward_a, back_b), front_a), side_a, width, vx, vz, vy, 0);
        pair_braking(b, pair_sub(pair_sub(forward_b, back_a), front_b), side_b, width, vx, vz, vy, 1);
    }
    pair_wake(a, b, forward_b, side_b, width_b, 0x80068BC8);
    pair_wake(b, a, forward_a, side_a, width_a, 0x80068C60);
}

static uint32 pc_mul(sint32 a, sint32 b)
{
    return (uint32)((sint64)a * b / 4096);
}

static uint32 pc_abs(uint32 a)
{
    return (sint32)a < 0 ? 0 - a : a;
}

static sint32 pc_div(uint32 a, uint32 b)
{
    if (!b)
        arithmetic_failure(7);
    if (a == 0x80000000 && b == 0xFFFFFFFF)
        arithmetic_failure(6);
    return (sint32)a / (sint32)b;
}

static sint32 pc_range(uint32 a, uint32 radius)
{
    return 0 - radius - a ^ radius - (a + 1);
}

static void pc_cache_car(RACE_VEHICLE *cars, sint32 count, uint32 owner, uint32 toggle)
{
    VEHICLE_DYNAMICS *car = &cars[owner].dynamics;
    uint32 slot = 0;
    uint32 angle = car->yaw & 4095;
    sint32 s = angle_sin(angle), c = angle_cos(angle);
    sint32 other;
    for (other = 0; other < count; ++other)
    {
        if ((uint32)other == owner)
            continue;
        VEHICLE_DYNAMICS *peer = &cars[other].dynamics;
        COLLISION_POINT *points = collision_cache.pairs[owner][slot].corners[toggle];
        if (!peer->ghost && peer->route != 4)
        {
            uint32 position[3], axis;
            for (axis = 0; axis < 3; ++axis)
            {
                position[axis] = car->body.position[axis];
            }
            uint32 vertical = peer->body.position[2] - position[2];
            if ((sint32)(0xFFFFE000 - vertical ^ 8192 - vertical) > 0)
            {
                for (axis = 0; axis < 4; ++axis)
                {
                    points[axis].valid = 0;
                }
            }
            else
                for (axis = 0; axis < 4; ++axis)
                {
                    uint32 x = peer->bounds[peer->bounds_index][axis].x - position[0];
                    uint32 z = peer->bounds[peer->bounds_index][axis].z - position[1];
                    uint32 radius = ((sint8)car->mode == 4 || (sint8)peer->mode == 4) ? 147456 : 65536;
                    if (pc_range(x, radius) <= 0 && pc_range(z, radius) <= 0)
                    {
                        points[axis].valid = 1;
                        points[axis].x = pc_mul(c, x) + pc_mul(s, z);
                        points[axis].z = pc_mul(-s, x) + pc_mul(c, z);
                    }
                    else
                        points[axis].valid = 0;
                }
        }
        ++slot;
    }
}

/* GTMAIN.EXE 80062234 */
uint32 race_pair_cache_update(RACE_VEHICLE *cars, sint32 count)
{
    uint32 toggle = 1 - collision_cache.bank;
    collision_cache.bank = toggle;
    if (count <= 0)
        return toggle;
    sint32 i;
    for (i = 0; i < count; ++i)
    {
        VEHICLE_DYNAMICS *car = &cars[i].dynamics;
        toggle = collision_cache.bank;
        if (!car->ghost && car->route != 4)
            pc_cache_car(cars, count, i, toggle);
    }
    return count * 2u;
}

/* GTMAIN.EXE 80064524 */
void race_pair_cache_refresh(RACE_VEHICLE *cars, sint32 count)
{
    sint32 i;
    for (i = 0; i < count; ++i)
    {
        VEHICLE_DYNAMICS *car = &cars[i].dynamics;
        if (!(car->collision_flags & 2))
            continue;
        race_vehicle_bounds_update(car);
        uint32 toggle = collision_cache.bank;
        if (!car->ghost && car->route != 4)
            pc_cache_car(cars, count, i, toggle);
    }
}

static uint32 pc_code(sint32 x, sint32 z, sint32 half, sint32 front, sint32 back)
{
    uint32 code = z >= front ? 8 : 0;
    if (back >= z)
        code |= 4;
    if (-half >= x)
        code |= 2;
    if (x >= half)
        code |= 1;
    return code;
}

/* GTMAIN.EXE 800626A0 */
sint32 race_pair_clip(uint32 car_index, uint32 other_slot, VEHICLE_DYNAMICS *car, sint32 *corner, sint32 *side)
{
    sint32 minimum = 4096, chosen_corner = -1, chosen_side = -1;
    sint32 front = car->parameters.front;
    uint32 toggle = collision_cache.bank;
    sint32 back = 0 - car->parameters.rear, half = (sint16)car->parameters.width / 2;
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        const CAR_CONTACT *contact = &collision_cache.pairs[car_index][other_slot];
        const COLLISION_POINT *previous = &contact->corners[1 - toggle][i];
        const COLLISION_POINT *current = &contact->corners[toggle][i];
        if (!previous->valid || !current->valid)
            continue;
        sint32 z0 = previous->z, x0 = previous->x;
        uint32 a = pc_code(x0, z0, half, front, back);
        if (!a)
            continue;
        sint32 z1 = current->z, x1 = current->x;
        uint32 b = pc_code(x1, z1, half, front, back);
        if (a & b)
            continue;
        uint32 different = a ^ b, edge;
        for (edge = 0; edge < 4; ++edge)
        {
            if (!(different & 8u >> edge))
                continue;
            sint32 numerator;
            sint32 denominator;
            uint32 origin;
            uint32 delta;
            sint32 lower;
            sint32 upper;
            uint32 link;
            if (edge < 2)
            {
                numerator = (edge == 0 ? front : back) - (uint32)z0;
                denominator = z1 - (uint32)z0;
                origin = x0;
                delta = x1 - (uint32)x0;
                lower = -half;
                upper = half;
                link = edge == 0 ? 0x80062930 : 0x800629BC;
            }
            else
            {
                numerator = (edge == 2 ? -half : half) - (uint32)x0;
                denominator = x1 - (uint32)x0;
                origin = z0;
                delta = z1 - (uint32)z0;
                lower = back;
                upper = front;
                link = edge == 2 ? 0x80062A40 : 0x80062ACC;
            }
            sint32 fraction = (sint32)int64_divide((sint64)numerator * 4096, denominator, link);
            if (fraction >= minimum)
                continue;
            uint32 position = origin + (sint32)(fraction * delta) / 4096;
            if ((sint32)(lower - position ^ upper - position) < 0)
            {
                minimum = fraction;
                chosen_corner = i;
                chosen_side = edge;
            }
        }
    }
    *corner = chosen_corner;
    *side = chosen_side;
    return minimum;
}

/* GTMAIN.EXE 800649A4 */
void race_pair_impulses_update(RACE_VEHICLE *cars, sint32 count)
{
    if (count <= 0)
        return;
    uint32 toggle = collision_cache.bank;
    sint32 i, j;
    for (i = 0; i < count; ++i)
    {
        VEHICLE_DYNAMICS *car = &cars[i].dynamics;
        sint32 front = (sint32)(car->parameters.front * 15) / 16;
        uint32 back = (sint32)(car->parameters.rear * 15) / 16;
        sint32 half = (sint16)car->parameters.width * 15 / 32;
        car->collision_impulse[0] = 0;
        car->collision_impulse[1] = 0;
        if (car->ghost || car->route == 4)
            continue;
        uint32 slot = 0;
        for (j = 0; j < count; ++j)
        {
            if (j == i)
                continue;
            VEHICLE_DYNAMICS *peer = &cars[j].dynamics;
            if (peer->ghost || peer->route == 4)
            {
                ++slot;
                continue;
            }
            uint32 x[4], z[4], valid[4], any = 0, k;
            for (k = 0; k < 4; ++k)
            {
                valid[k] = 0;
                const COLLISION_POINT *point = &collision_cache.pairs[i][slot].corners[toggle][k];
                if (!point->valid)
                    continue;
                uint32 px = point->x;
                if ((sint32)px >= half || -half >= (sint32)px)
                    continue;
                uint32 pz = point->z;
                if ((sint32)pz >= front || (sint32)(0 - back) >= (sint32)pz)
                    continue;
                any = 1;
                x[k] = px;
                z[k] = pz;
                valid[k] = 1;
            }
            if (!any)
            {
                ++slot;
                continue;
            }
            sint32 dx = peer->body.position[0] - car->body.position[0];
            uint32 angle = car->yaw & 4095;
            sint32 c = angle_cos(angle), s = angle_sin(angle);
            sint32 dz = peer->body.position[1] - car->body.position[1];
            uint32 longitudinal = pc_mul(c, dx) + pc_mul(s, dz);
            dx = peer->body.position[0] - car->body.position[0];
            uint32 lateral = 0 - pc_mul(s, dx);
            dz = peer->body.position[1] - car->body.position[1];
            lateral += pc_mul(c, dz);
            uint32 penetration = 0;
            sint32 side = -1;
            if ((sint32)pc_abs(lateral) < (sint32)pc_abs(longitudinal))
            {
                uint32 denominator = half * 2;
                for (k = 0; k < 4; ++k)
                {
                    if (valid[k])
                    {
                        sint32 fraction = pc_div(((sint32)longitudinal > 0 ? half - x[k] : half + x[k]) << 12, denominator);
                        if ((sint32)penetration < fraction)
                        {
                            penetration = fraction;
                            side = (sint32)longitudinal > 0 ? 3 : 2;
                        }
                    }
                }
            }
            else
            {
                uint32 denominator = front + back;
                for (k = 0; k < 4; ++k)
                {
                    if (valid[k])
                    {
                        sint32 fraction = pc_div(((sint32)lateral > 0 ? front - z[k] : back + z[k]) << 12, denominator);
                        if ((sint32)penetration < fraction)
                        {
                            penetration = fraction;
                            side = (sint32)lateral < 1;
                        }
                    }
                }
            }
            if (!penetration)
            {
                ++slot;
                continue;
            }
            sint32 normal[2];
            /* Nonzero penetration selects exactly one of sides 0 through 3 */
            if (side == 0)
            {
                normal[0] = -s;
                normal[1] = c;
            }
            else if (side == 1)
            {
                normal[0] = s;
                normal[1] = -c;
            }
            else if (side == 2)
            {
                normal[0] = -c;
                normal[1] = -s;
            }
            else
            {
                normal[0] = c;
                normal[1] = s;
            }
            sint32 magnitude = penetration + 2048;
            if (magnitude >= 4097)
                magnitude = 4096;
            magnitude = pc_mul(313601, magnitude);
            for (k = 0; k < 2; ++k)
            {
                uint32 impulse = pc_mul(magnitude, normal[k]);
                if ((sint8)peer->mode == 4)
                    car->collision_impulse[k] -= impulse * 2;
                else if ((sint8)car->mode == 4)
                    peer->collision_impulse[k] += impulse * 2;
                else
                {
                    peer->collision_impulse[k] += impulse;
                    car->collision_impulse[k] -= impulse;
                }
            }
            ++slot;
        }
    }
}
