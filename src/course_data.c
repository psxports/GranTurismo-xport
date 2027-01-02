#include <string.h>
#include <stdlib.h>

#include "game_services.h"
#include "game_state.h"
#include "hd.h"

/* GTMAIN.EXE 800245A0 */
void course_mesh_relocate(COURSE_READER *reader, COURSE_MESH *mesh)
{
    const uint8 *header = course_take(reader, 1, 68);
    memcpy(&mesh->vertex_count, header + 44, 4);
    memcpy(mesh->counts, header + 48, sizeof(mesh->counts));
    mesh->vertices = course_take(reader, mesh->vertex_count, sizeof(COURSE_VERTEX));
    for (uint32 i = 0; i < 8; ++i)
    {
        mesh->primitives[i] = course_take(reader, mesh->counts[i], course_primitive_strides[i]);
        for (uint32 j = 0; j < mesh->counts[i]; ++j)
        {
            const uint32 *record = mesh->primitives[i] + j * (course_primitive_strides[i] / 4);
            uint32 word = record[0], count = mesh->vertex_count;
            if ((word & 511) >= count || (word >> 9 & 511) >= count || (word >> 18 & 511) >= count || i & 1 && (record[1] & 511) >= count)
                game_failure("course vertex", j);
            if (i >= 4 && (record[1] >> 9 & 16383) >= course_track.attribute_count)
                game_failure("course attribute", j);
        }
    }
    mesh->primitives[8] = course_take(reader, mesh->counts[8], 16);
    mesh->primitives[9] = course_take(reader, mesh->counts[9], 20);
}

COURSE_TRACK course_track;

_Static_assert(sizeof(COURSE_OBJECT) == 28 && sizeof(COURSE_VERTEX) == 8, "course geometry");
_Static_assert(sizeof(SEGMENT_HEADER) == 148 && sizeof(COLLISION_GRID) == 40, "course segment");
_Static_assert(sizeof(CAMERA_RANGE) == 16 && sizeof(CAMERA_POINT) == 16 && sizeof(CAMERA_SPLINE) == 56, "camera track");
_Static_assert(sizeof(ROUTE_POINT) == 40, "route point");

const void *course_take(COURSE_READER *reader, uint32 count, uint32 stride)
{
    if (!stride || count > reader->remaining / stride)
        game_failure("course record span", count);
    const uint8 *data = reader->cursor;
    reader->cursor += count * stride;
    reader->remaining -= count * stride;
    return data;
}

void course_release(void)
{
    hd_course_release();
    free(course_track.data);
    memset(&course_track, 0, sizeof(course_track));
    race_session.camera_interval = 0;
}

/* GTMAIN.EXE 8002455C */
void course_headers_relocate(COURSE_READER *reader)
{
    const uint8 *header = course_take(reader, 1, 404);
    memcpy(&course_track.checkpoint_count, header + 28, 4);
    if (course_track.checkpoint_count >= 8)
        game_failure("checkpoint count", course_track.checkpoint_count);
    memcpy(course_track.checkpoints, header + 32, sizeof(course_track.checkpoints));
    memcpy(course_track.start, header + 64, sizeof(course_track.start));
    memcpy(&course_track.start_angle, header + 76, 2);
    memcpy(course_track.grid, header + 80, sizeof(course_track.grid));
    for (uint32 i = 0; i < 33; ++i)
    {
        COURSE_OBJECT_LIST *list = &course_track.objects[i];
        memcpy(&list->count, course_take(reader, 1, 4), 4);
        list->objects = course_take(reader, list->count, sizeof(COURSE_OBJECT));
    }
}

/* GTMAIN.EXE 8002F81C */
void model_resource_relocate(COURSE_READER *reader, COURSE_MODEL *model)
{
    static const uint8 strides[] = {12, 12, 20, 24, 24, 24, 32, 36, 28, 20};
    const uint8 *header = course_take(reader, 1, 88);
    COURSE_MESH *mesh = &model->mesh;
    uint16 count;
    memcpy(&count, header + 44, 2);
    mesh->vertex_count = count;
    memcpy(mesh->counts, header + 48, sizeof(mesh->counts));
    memcpy(model->bounds, header + 68, sizeof(model->bounds));
    memcpy(&model->exponent, header + 84, 2);
    memcpy(&model->parameter, header + 86, 2);
    mesh->vertices = course_take(reader, count, sizeof(COURSE_VERTEX));
    for (uint32 i = 0; i < 10; ++i)
    {
        mesh->primitives[i] = course_take(reader, mesh->counts[i], strides[i]);
        if (i >= 8)
            continue;
        for (uint32 j = 0; j < mesh->counts[i]; ++j)
        {
            const uint32 *record = mesh->primitives[i] + j * (strides[i] / 4);
            if ((record[0] & 1023) >= count || (record[0] >> 10 & 1023) >= count || (record[0] >> 20 & 1023) >= count || i & 1 && (record[1] & 1023) >= count)
                game_failure("scenery vertex", j);
        }
    }
}

/* GTMAIN.EXE 80024980 */
void course_models_relocate(COURSE_READER *reader)
{
    memcpy(&course_track.model_count, course_take(reader, 1, 4), 4);
    if (course_track.model_count > 95)
        game_failure("course models", course_track.model_count);
    course_take(reader, course_track.model_count, 4);
    for (uint32 i = 0; i < course_track.model_count; ++i)
    {
        COURSE_MODEL *model = &course_track.models[i];
        model_resource_relocate(reader, model);
        course_sprites_read(reader, model);
    }
}

/* GTMAIN.EXE 80024B44 */
sint32 course_resource_bind(uint8 *data, uint32 size)
{
    course_release();
    course_track.data = data;
    COURSE_READER reader = {data, size};
    course_headers_relocate(&reader);
    course_segments_relocate(&reader);
    distance_groups_relocate(&reader);
    course_models_relocate(&reader);
    distance_groups_bind();
    object_records_relocate(&reader);
    return race_ai_routes_relocate(&reader);
}

/* GTMAIN.EXE 80022AA4 */
sint32 course_selection_apply(sint32 mode)
{
    const RACE_EVENT *event = current_race_event();
    uint32 race = race_status.launch.race;
    sint32 course;
    race_session.single_course = event->races == 1;
    if (race >= event->races)
        return 1;
    const char *name = event->courses[race];
    course = course_name_find(name);
    if (course >= 0)
        race_arcade_track(course);
    else
        course = 0;
    race_session.solo_trial = 0;
    race_session.course = (uint8)course;
    race_status.launch.variant = (uint8)mode;
    if (mode == 1)
    {
        race_cars_invalidate();
        race_roster.configured_count = ROSTER_CAPACITY;
        race_session.laps = event->laps;
    }
    else if (mode == 2)
    {
        race_session.solo_trial = 1;
        race_roster.configured_count = 1;
        race_session.laps = (uint16)0;
    }
    else if (mode == 0)
    {
        race_roster.configured_count = 1;
        race_session.laps = (uint16)1;
    }
    return 0;
}

static sint32 course_dot_delta(const uint32 position[3], const SEGMENT_HEADER *segment, uint32 reverse)
{
    uint32 delta[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 origin = segment->origin[axis];
        delta[axis] = reverse ? origin - position[axis] : position[axis] - origin;
    }
    return vector_dot_fixed(delta, segment->normal);
}

/* GTMAIN.EXE 80023DCC */
sint32 course_segment_find(uint32 index, const uint32 position[3])
{
    if (index >= course_track.segment_count)
        game_failure("course segment", index);
    const SEGMENT_HEADER *segment = &course_track.segments[index].header;
    while (course_dot_delta(position, segment, 0) < 0)
    {
        index = segment->previous;
        segment = &course_track.segments[index].header;
    }
    for (;;)
    {
        uint32 next = segment->next;
        segment = &course_track.segments[next].header;
        if (course_dot_delta(position, segment, 0) < 0)
            return index;
        index = next;
    }
}

/* GTMAIN.EXE 80023CE8 */
sint32 course_nearest_segment(const uint32 position[3])
{
    uint32 count = course_track.segment_count;
    sint32 selected = -1, minimum = 0x7FFFFFFF;
    uint32 index;
    if (count)
    {
        uint32 x, y, z;
        x = position[0];
        y = position[1];
        z = position[2];
        for (index = 0; index < count; ++index)
        {
            const uint32 *center = course_track.segments[index].header.center;
            sint32 dx = (sint32)(center[0] - x) >> 16;
            sint32 dy = (sint32)(center[1] - y) >> 16;
            sint32 dz = (sint32)(center[2] - z) >> 16;
            sint32 distance = dx * dx + dy * (uint32)dy + dz * dz;
            if (distance < minimum)
            {
                minimum = distance;
                selected = index;
            }
        }
    }
    if (selected != -1)
        return course_segment_find(selected, position);
    return selected;
}

/* GTMAIN.EXE 80023C8C */
const uint32 *course_start_position(void)
{
    return course_track.start;
}

/* GTMAIN.EXE 80023C9C */
sint32 course_start_angle(void)
{
    return course_track.start_angle;
}

/* GTMAIN.EXE 80023C44 */
sint32 course_start_segment(void)
{
    return course_nearest_segment(course_start_position());
}

/* GTMAIN.EXE 80023C6C */
const uint32 *course_grid_position(uint32 index)
{
    if (index >= 16)
        game_failure("grid position", index);
    return course_track.grid[index];
}

/* GTMAIN.EXE 80023FA4 */
sint32 course_progress(uint32 index, const uint32 position[3])
{
    uint32 owner = course_segment_find(index, position);
    const SEGMENT_HEADER *segment = &course_track.segments[owner].header;
    const SEGMENT_HEADER *next = &course_track.segments[segment->next].header;
    sint32 dot = course_dot_delta(position, segment, 0);
    sint32 first = (sint32)((uint64)((sint64)dot * segment->end_scale) >> 12);
    sint32 denominator;
    sint32 factor;
    uint32 start, course_length, difference, value;
    dot = course_dot_delta(position, next, 1);
    denominator = first + (uint32)((uint64)((sint64)dot * segment->start_scale) >> 12);
    factor = denominator ? (sint32)int64_divide((sint64)first * 4096, denominator, 0x80024138) : 0;
    start = segment->progress;
    course_length = course_track.length;
    difference = next->progress - start;
    if ((sint32)course_length < (sint32)difference)
        difference -= course_length;
    else if ((sint32)difference < 0)
        difference += course_length;
    value = (uint32)((uint64)((sint64)(sint32)difference * factor) >> 12) + start;
    if ((sint32)course_length < (sint32)value)
        value -= course_length;
    else if ((sint32)value < 0)
        value += course_length;
    return value;
}

/* GTMAIN.EXE 8006B798 */
sint32 race_car_record_find_variant(const char *name, uint32 section)
{
    sint32 result = race_car_record_find(name, section, 0);
    if (result < 0 && name[4] == 'r')
    {
        char alternate[6];
        memcpy(alternate, name, sizeof(alternate));
        alternate[4] = 'n';
        result = race_car_record_find(alternate, section, 1);
    }
    return result;
}

/* GTMAIN.EXE 8001E580 */
CAR_SETUP car_selected_record(uint32 index, uint32 section)
{
    const char *name = race_car_name_get(index);
    sint32 record = race_car_record_find_variant(name, section);
    CAR_SETUP setup;
    if (record < 0)
        record = 0;
    memcpy(&setup, part_record(&car_info.sections[section], (uint32)record + 1), sizeof(setup));
    return setup;
}

/* GTMAIN.EXE 8001E8DC */
sint32 opponent_configurations(uint32 section)
{
    uint32 index;
    for (index = 1; index < 6; ++index)
    {
        CAR_SETUP setup = car_selected_record(race_roster.selections[index - 1] & 0x1FF, section);
        car_config_build(&race_roster.specs[index], &setup);
    }
    return 0;
}

/* GTMAIN.EXE 8001E6D4 */
uint32 car_selection_bind(uint32 index)
{
    char name[6];
    if (index >= 2)
        game_failure("driver selection", index);
    const CAR_SETUP *setup = &race_roster.setup[index];
    uint32 id = setup->equipment[0] & 0xFFF;
    const char *source = car_model_code(id);
    sint32 selected, alternate;
    memcpy(name, source, sizeof(name));
    selected = car_find(name);
    if (setup->equipment[17])
    {
        name[4] = 'r';
        alternate = car_find(name);
        if (alternate >= 0)
            selected = alternate;
    }
    race_session.players[index].car_id = (uint16)selected;
    return index * 2;
}

/* GTMAIN.EXE 8001E7A0 */
uint32 car_saved_selection_load(uint32 index, uint32 saved_index)
{
    if (index >= 2 || saved_index >= 100)
        game_failure("garage selection", saved_index);
    race_roster.setup[index] = race_status.profile.career.cars[saved_index];
    return car_selection_bind(index);
}

/* GTMAIN.EXE 8001EB08 */
/* GTMAIN.EXE 8001ECA8 */
uint32 player_configuration_build(void)
{
    return car_config_build(&race_roster.specs[0], &race_roster.setup[0]);
}
