#include <string.h>

#include "game_state.h"
#include "hd.h"
#include "psx_gte.h"
#include "game_services.h"

/* Shared subdivision shape with segment-specific setup below */

static void primitive_screen(uint8 *packet, uint32 offset, uint32 reg)
{
    *(uint32 *)(packet + offset) = xport_gte_read_data(reg);
}

static uint32 primitive_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 segment_depth_max(uint32 a, uint32 b)
{
    return (sint32)a < (sint32)b ? b : a;
}

static uint32 segment_depth_bucket(uint32 depth, uint32 shift)
{
    sint32 value = (sint32)depth >> (shift & 31);
    return value >= 4096 ? 4095 : (uint32)value;
}

void course_vertex_load(uint32 reg, const COURSE_VERTEX *vertex)
{
    xport_gte_write_data(reg, vertex->xz);
    xport_gte_write_data(reg + 1, vertex->height);
}

/* GTMAIN.EXE 80010154 */
void course_segment_draw(const COURSE_SEGMENT *segment, uint32 mode)
{
    const COURSE_MESH *mesh = &segment->meshes[mode != 0];
    const COURSE_VERTEX *vertices = mesh->vertices;
    course_segment_transform(segment);
    if (hd_course_active())
    {
        model_radial_draw(mesh->primitives[9], mesh->counts[9]);
        return;
    }
    for (uint32 group = 0; group < 8; ++group)
    {
        uint32 count = mesh->counts[group];
        if (!count)
            continue;
        const uint32 *input = mesh->primitives[group];
        uint8 *packet = geometry_workspace.draw_cursor;
        uint8 *ordering_base = geometry_workspace.draw_ordering;
        uint32 shift = geometry_workspace.depth_shift;
        do
        {
            uint32 flags = input[0], second = input[1], depth, d1, d2, area, area2 = 0, cue;
            uint8 *ordering;
            uint32 magnitude, uv0, uv1, uv2;
            const COURSE_VERTEX *a = &vertices[flags & 511];
            const COURSE_VERTEX *b = &vertices[flags >> 9 & 511];
            const COURSE_VERTEX *c = &vertices[flags >> 18 & 511];
            if (group & 1)
            {
                const COURSE_VERTEX *fourth = &vertices[second & 511];
                course_vertex_load(0, b);
                course_vertex_load(2, c);
                if (group == 5)
                {
                    geometry_workspace.split[1].position.xy = xport_gte_read_data(0);
                    geometry_workspace.split[1].position.z = xport_gte_read_data(1);
                }
                course_vertex_load(4, a);
                --count;
                xport_gte_execute(0x280030);
                xport_gte_execute(0x1400006);
                course_vertex_load(0, fourth);
                area = xport_gte_read_data(24);
                primitive_screen(packet, group == 1 ? 12 : group == 7 ? 20 : 16, 12);
                if (group == 5)
                    geometry_workspace.split[1].screen = xport_gte_read_data(12);
                depth = xport_gte_read_data(17);
                d1 = xport_gte_read_data(18);
                d2 = xport_gte_read_data(19);
                area = 0 - area;
                xport_gte_execute(0x180001);
                depth = segment_depth_max(depth, d1);
                depth = segment_depth_max(depth, d2);
                xport_gte_write_data(6, input[2]);
                d1 = xport_gte_read_data(19);
                xport_gte_execute(0x1400006);
                depth = segment_depth_max(depth, d1);
                depth = segment_depth_bucket(depth, shift);
                cue = (second & 0x08000000) ? 0 : race_resources.depth_cue[depth];
                area2 = xport_gte_read_data(24);
                xport_gte_write_data(8, cue);
                xport_gte_execute(0x780010);
                if ((sint32)(flags & area & area2) < 0)
                    goto segment_next;
            }
            else
            {
                course_vertex_load(0, b);
                course_vertex_load(2, a);
                course_vertex_load(4, c);
                --count;
                xport_gte_execute(0x280030);
                depth = xport_gte_read_data(17);
                d1 = xport_gte_read_data(18);
                d2 = xport_gte_read_data(19);
                xport_gte_execute(0x1400006);
                depth = segment_depth_max(depth, d1);
                depth = segment_depth_max(depth, d2);
                depth = segment_depth_bucket(depth, shift);
                area = xport_gte_read_data(24);
                if ((sint32)(flags & area) < 0)
                    goto segment_next;
                cue = (second & 0x08000000) ? 0 : race_resources.depth_cue[depth];
                if (group == 2 || group == 6)
                {
                    uint32 color = input[2];
                    xport_gte_write_data(21, input[3]);
                    xport_gte_write_data(22, input[4]);
                    xport_gte_write_data(6, color);
                    xport_gte_write_data(20, color);
                }
                else
                    xport_gte_write_data(6, input[2]);
                xport_gte_write_data(8, cue);
                xport_gte_execute(group == 2 || group == 6 ? 0xF8002A : 0x780010);
            }
            ordering = ordering_base + (sint32)((flags >> 23 & 0x30) + depth) * 4;
            if (group == 0)
            {
                ((uint32 *)packet)[0] = 0x04000000;
                AddPrim(ordering, packet);
                primitive_screen(packet, 4, 22);
                primitive_screen(packet, 12, 12);
                primitive_screen(packet, 8, 13);
                primitive_screen(packet, 16, 14);
                packet += 20u;
            }
            else if (group == 1)
            {
                ((uint32 *)packet)[0] = 0x05000000;
                primitive_screen(packet, 20, 12);
                primitive_screen(packet, 8, 13);
                primitive_screen(packet, 16, 14);
                AddPrim(ordering, packet);
                primitive_screen(packet, 4, 22);
                packet += 24u;
            }
            else if (group == 2)
            {
                ((uint32 *)packet)[0] = 0x06000000;
                AddPrim(ordering, packet);
                primitive_screen(packet, 4, 20);
                primitive_screen(packet, 12, 21);
                primitive_screen(packet, 20, 22);
                primitive_screen(packet, 16, 12);
                primitive_screen(packet, 8, 13);
                primitive_screen(packet, 24, 14);
                packet += 28u;
            }
            else
            {
                if (group == 3 || group == 7)
                {
                    uint32 color0 = input[3], color1 = input[4], color2 = input[5];
                    primitive_screen(packet, 4, 22);
                    xport_gte_write_data(20, color0);
                    xport_gte_write_data(21, color1);
                    xport_gte_write_data(22, color2);
                    xport_gte_execute(0xF8002A);
                }
                if (group == 3)
                {
                    ((uint32 *)packet)[0] = 0x08000000;
                    primitive_screen(packet, 32, 12);
                    primitive_screen(packet, 8, 13);
                    primitive_screen(packet, 24, 14);
                    AddPrim(ordering, packet);
                    primitive_screen(packet, 12, 20);
                    primitive_screen(packet, 28, 21);
                    primitive_screen(packet, 20, 22);
                    packet += 36u;
                }
                else
                {
                    magnitude = primitive_abs(area) + ((group & 1) ? primitive_abs(area2) : 0);
                    const uint32 *attribute = course_track.attributes + (second >> 9 & 0x3FFF) * 8;
                    const uint32 *uv = attribute + ((uint16)attribute[0] < magnitude ? 1 : 4);
                    uv0 = uv[0];
                    uv1 = uv[1];
                    uv2 = uv[2];
                    if (group == 4 || group == 5)
                        geometry_workspace.chain.first = packet;
                    if (group == 4 && (sint32)magnitude >= 800)
                    {
                        polygon_split_setup(ordering, packet, 0, uv0, uv1, uv2, xport_gte_read_data(22));
                        SPLIT_VERTEX *triangle = geometry_workspace.split;
                        for (uint32 i = 0; i < 3; ++i)
                        {
                            uint32 reg = (i == 0 ? 1 : i == 1 ? 0 : 2);
                            triangle[i].position.xy = xport_gte_read_data(2 * reg);
                            triangle[i].position.z = xport_gte_read_data(2 * reg + 1);
                            triangle[i].screen = xport_gte_read_data(12 + reg);
                        }
                        polygon_subdivide(0);
                        packet = geometry_workspace.chain.cursor;
                    }
                    else if (group == 5 && (sint32)magnitude >= 1568)
                    {
                        polygon_positions_save(1);
                        polygon_split_setup(ordering, packet, 1, uv0, uv1, uv2, xport_gte_read_data(22));
                        if ((sint32)magnitude >= 3136)
                            polygon_subdivide(1);
                        else
                            depth_quad_six(packet);
                        packet = geometry_workspace.chain.cursor;
                    }
                    else if (group == 4)
                    {
                        ((uint32 *)packet)[0] = 0x07000000;
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[5] = uv1;
                        ((uint32 *)packet)[7] = uv2;
                        AddPrim(ordering, packet);
                        primitive_screen(packet, 4, 22);
                        primitive_screen(packet, 16, 12);
                        primitive_screen(packet, 8, 13);
                        primitive_screen(packet, 24, 14);
                        packet += 32u;
                    }
                    else if (group == 5)
                    {
                        ((uint32 *)packet)[0] = 0x09000000;
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[5] = uv1;
                        ((uint32 *)packet)[9] = uv2;
                        ((uint16 *)packet)[14] = (uint16)(uv2 >> 16);
                        primitive_screen(packet, 32, 12);
                        primitive_screen(packet, 8, 13);
                        primitive_screen(packet, 24, 14);
                        AddPrim(ordering, packet);
                        primitive_screen(packet, 4, 22);
                        packet += 40u;
                    }
                    else if (group == 6)
                    {
                        ((uint32 *)packet)[0] = 0x09000000;
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[6] = uv1;
                        ((uint32 *)packet)[9] = uv2;
                        AddPrim(ordering, packet);
                        primitive_screen(packet, 4, 20);
                        primitive_screen(packet, 16, 21);
                        primitive_screen(packet, 28, 22);
                        primitive_screen(packet, 20, 12);
                        primitive_screen(packet, 8, 13);
                        primitive_screen(packet, 32, 14);
                        packet += 40u;
                    }
                    else
                    {
                        ((uint32 *)packet)[0] = 0x0C000000;
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[6] = uv1;
                        ((uint32 *)packet)[12] = uv2;
                        ((uint16 *)packet)[18] = (uint16)(uv2 >> 16);
                        primitive_screen(packet, 44, 12);
                        primitive_screen(packet, 8, 13);
                        primitive_screen(packet, 32, 14);
                        AddPrim(ordering, packet);
                        primitive_screen(packet, 16, 20);
                        primitive_screen(packet, 40, 21);
                        primitive_screen(packet, 28, 22);
                        packet += 52u;
                    }
                }
            }
        segment_next:
            input += course_primitive_strides[group] / 4u;
        } while (count);
        geometry_workspace.draw_cursor = packet;
    }
    model_billboards_draw(mesh->primitives[8], mesh->counts[8]);
    model_radial_draw(mesh->primitives[9], mesh->counts[9]);
}

/* GTMAIN.EXE 8002F28C */
void course_objects_draw(const COURSE_OBJECT_LIST *objects)
{
    for (uint32 index = 0; index < objects->count; ++index)
    {
        const COURSE_OBJECT *record = &objects->objects[index];
        uint32 px = record->position[0], py = record->position[1], pz = record->position[2];
        uint32 x, y, z;
        uint32 scale, bits, word0, word1;
        sint32 selected, scale_bits, exponent, minimum, difference, shift, scale_shift;
        sint64 product;
        ROTATION rotation;
        model_rotation(&rotation, record->yaw, record->pitch, record->roll);
        matrix_scale_axes(&rotation, &rotation, record);
        x = px - geometry_workspace.view.position[0];
        y = py - geometry_workspace.view.position[1];
        if ((uint32)record->variant >= course_track.group_count)
            game_failure("course object variant", (uint32)record->variant);
        const COURSE_GROUP *ranges = &course_track.groups[record->variant];
        z = pz - geometry_workspace.view.position[2];
        scale = (uint32)record->radius << 4;
        product = ((sint32)scale) * (sint64)(sint32)geometry_workspace.view.scale_squared;
        const uint32 delta[3] = {x, y, z};
        selected = race_model_range_index(ranges->distance, ranges->count, delta, (sint32)((uint64)product >> 12));
        if (selected == -1)
            continue;
        const COURSE_MODEL *model = ranges->models[selected];
        if (!model)
            game_failure("missing course model", (uint32)selected);
        xport_gte_write_data(30, scale);
        scale_bits = 31 - xport_gte_read_data(31);
        xport_gte_write_data(30, ((sint32)x < 0 ? 0 - x : x) | ((sint32)y < 0 ? 0 - y : y) | ((sint32)z < 0 ? 0 - z : z));
        bits = xport_gte_read_data(31);
        minimum = model->exponent + scale_bits - 16;
        exponent = 31 - bits;
        if (exponent < minimum)
            exponent = minimum;
        difference = exponent - minimum;
        shift = exponent - 12;
        if (shift < 0)
            shift = 0;
        x = (sint32)x >> (shift & 31u);
        y = (sint32)y >> (shift & 31u);
        z = (sint32)z >> (shift & 31u);
        scale_shift = scale_bits - 12;
        geometry_workspace.depth_shift = shift;
        geometry_workspace.model_shift = difference;
        geometry_workspace.translation.v[0] = (sint16)x;
        geometry_workspace.translation.v[1] = (sint16)y;
        geometry_workspace.translation.v[2] = (sint16)z;
        geometry_workspace.sprite_shift = (uint16)(20 - minimum - difference);
        if (scale_shift > 0)
            scale = (sint32)scale >> (scale_shift & 31u);
        else if (scale_shift < 0)
            scale <<= (0u - scale_shift) & 31;
        matrix_bind_packed_negation(&geometry_workspace.view.inverse);
        xport_gte_write_data(0, geometry_workspace.translation.xy);
        xport_gte_write_data(1, geometry_workspace.translation.z);
        xport_gte_execute(0x486012);
        geometry_workspace.origin[0] = xport_gte_read_data(9);
        geometry_workspace.origin[1] = xport_gte_read_data(10);
        geometry_workspace.origin[2] = xport_gte_read_data(11);
        word1 = geometry_workspace.origin[1];
        gte_ctc2(geometry_workspace.origin[0], 5);
        word0 = geometry_workspace.origin[2];
        gte_ctc2(word1, 6);
        gte_ctc2(word0, 7);
        matrix_multiply(&geometry_workspace.transform, &geometry_workspace.view.inverse, &rotation);
        matrix_scale_gte(&geometry_workspace.transform, &geometry_workspace.transform, (uint16)scale);
        matrix_shift(&geometry_workspace.transform, &geometry_workspace.transform, difference);
        model_matrix_bind(&geometry_workspace.transform);
        lighting_bind();
        MODEL_VECTOR lower = {.xy = (uint16)model->bounds[0] | (uint32)model->bounds[1] << 16, .z = (uint16)model->bounds[2]};
        MODEL_VECTOR upper = {.xy = (uint16)model->bounds[4] | (uint32)model->bounds[5] << 16, .z = (uint16)model->bounds[6]};
        bits = model_box_classify(lower, upper);
        if (bits & 31)
            continue;
        ROTATION inverse;
        matrix_transpose(&inverse, &rotation);
        matrix_scale_gte(&inverse, &inverse, (uint16)(0 - scale));
        matrix_rotate_short(&geometry_workspace.eye, &inverse, &geometry_workspace.translation);
        word1 = geometry_workspace.transform.word[1];
        gte_ctc2(geometry_workspace.transform.word[0], 0);
        word0 = geometry_workspace.transform.word[2];
        gte_ctc2(word1, 1);
        word1 = geometry_workspace.transform.word[3];
        gte_ctc2(word0, 2);
        word0 = geometry_workspace.transform.word[4];
        gte_ctc2(word1, 3);
        gte_ctc2(word0, 4);
        const COURSE_MESH *mesh = &model->mesh;
        if (!hd_course_active() || geometry_workspace.reverse_facing)
        {
            if (bits >> 16 & 63)
                model_depth_cued_clipped_draw(mesh);
            else
                model_depth_cued_draw(mesh);
            model_sprites_draw(mesh->primitives[8], mesh->counts[8]);
        }
        model_radial_effect_draw(mesh->primitives[9], mesh->counts[9]);
    }
}

static void scene_ctc(uint32 index, uint32 value)
{
    gte_ctc2(value, index);
}

static uint32 scene_gte_flags_get(void)
{
    PsxGteSnapshot state;
    psx_gte_snapshot(&state);
    return state.flag;
}

static uint32 scene_lz_count(uint32 value)
{
    xport_gte_write_data(30, value);
    return xport_gte_read_data(31);
}

/* GTMAIN.EXE 80020DC8 */
uint32 car_collision_positions(RACE_VEHICLE *car)
{
    uint32 shift[3], index, total, previous[3];
    uint32 slot = car->slot;
    if (slot >= ROSTER_CAPACITY)
        game_failure("collision slot", slot);
    CAR_VISIBILITY *view = &race_session.visibility[slot];
    car->segment = car->dynamics.segment;
    for (index = 0; index < 3; ++index)
    {
        previous[index] = view->pose.position[index];
    }
    collision_layout(&view->pose, &car->dynamics.body);
    collision_layout(&view->shadow, &car->dynamics.ground);
    matrix_angles(view->pose.angles, &view->pose.rotation);
    rotation_load(&view->pose.rotation, 0);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0 - car->dynamics.parameters.center_shift);
    xport_gte_execute(0x406012);
    for (index = 0; index < 3; ++index)
    {
        shift[index] = (sint32)xport_gte_read_data(25 + index) >> 8;
        view->pose.position[index] += shift[index];
        view->shadow.position[index] += shift[index];
    }
    for (index = 0; index < 4; ++index)
    {
        DISPLAY_WHEEL *out = &car->wheels[index];
        const WHEEL_STATE *source = &car->dynamics.wheels[index];
        uint32 axis;
        out->offset[1] = (uint16)(source->hub_height - source->compression);
        xport_gte_write_data(0, out->packed[0]);
        xport_gte_write_data(1, out->packed[1]);
        xport_gte_execute(0x406012);
        for (axis = 0; axis < 3; ++axis)
        {
            shift[axis] = (sint32)xport_gte_read_data(25 + axis) >> 8;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            out->position[axis] = view->pose.position[axis] + shift[axis];
        }
    }
    for (index = 0; index < 3; ++index)
    {
        view->velocity[index] = view->pose.position[index] - previous[index];
    }
    total = ((uint32)car->dynamics.wheels[0].intensity + car->dynamics.wheels[1].intensity + car->dynamics.wheels[2].intensity + car->dynamics.wheels[3].intensity) << 5;
    view->contact = (uint16)total;
    return total;
}

/* GTMAIN.EXE 800210EC */
sint32 collision_height_query(sint32 x, sint32 z, sint32 y, uint32 *segment)
{
    GROUND_QUERY query = {
        .position = {(uint32)x << 4, (uint32)y << 4, (uint32)z << 4},
          .segment = (uint16)*segment
    };
    uint32 height = collision_query(&query);
    *segment = query.segment;
    return height == 0x7FFFFFFF ? (sint32)height : (sint32)height >> 4;
}

/* GTMAIN.EXE 80020B54 */
uint32 car_rumble_update(RACE_VEHICLE *car)
{
    uint32 result = race_session.replay, slot;
    uint8 small, large;
    sint32 mode;
    if (result == 1)
        return result;
    result = race_status.profile.options.course_effect;
    if (result)
        return result;
    uint32 car_slot = car->slot;
    if (car_slot >= ROSTER_CAPACITY)
        game_failure("player car slot", car_slot);
    mode = race_session.standings[car_slot].player;
    if (mode == 1)
        slot = 0;
    else if (mode == 2)
        slot = 4;
    else
        return 2;
    large = car->dynamics.rumble_large;
    small = car->dynamics.rumble_small;
    if (race_session.phase)
        large = small = 0;
    return input_rumble(slot, small, large);
}

/* GTMAIN.EXE 80026EA8 */
uint32 course_segment_transform(const COURSE_SEGMENT *segment)
{
    uint32 p[3], c[3], axis, shift = 0, packed, first[3], second[3], origin[3], coarse[3], final[3];
    uint64 square = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        sint32 delta;
        p[axis] = segment->header.center[axis];
        c[axis] = geometry_workspace.view.position[axis];
        delta = p[axis] - c[axis];
        square += (sint64)delta * delta;
    }
    {
        square += (sint64)segment->header.radius * segment->header.radius;
    }
    while (square > 0x400000000000ULL)
    {
        square >>= 2;
        ++shift;
    }
    geometry_workspace.depth_shift = 5 - shift;
    geometry_workspace.model_shift = shift;
    for (axis = 0; axis < 3; ++axis)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            uint32 i = axis * 3 + column;
            geometry_workspace.transform.v[i] = (sint16)(geometry_workspace.segment_rotation.v[i] >> (shift & 31));
        }
    }
    geometry_workspace.eye.v[0] = (sint16)((sint32)(c[0] - (p[0] & 0xFFF00000)) >> (shift + 8 & 31));
    geometry_workspace.eye.v[1] = (sint16)((sint32)(c[2] - (p[2] & 0xFFF00000)) >> (shift + 8 & 31));
    geometry_workspace.eye.v[2] = (sint16)((sint32)(c[1] - (p[1] & 0xFFF00000)) >> (shift + 8 & 31));
    rotation_load(&geometry_workspace.transform, 0);
    xport_gte_write_data(0, (p[0] & 0xFFFFF) >> 8 | ((p[2] & 0xFFFFF) >> 8) << 16);
    xport_gte_write_data(1, (p[1] & 0xFFFFF) >> 8);
    xport_gte_execute(0x486012);
    coarse[0] = (sint32)(p[0] - geometry_workspace.segment_base[0]) >> 20;
    coarse[1] = (sint32)(p[1] - geometry_workspace.segment_base[1]) >> 20;
    coarse[2] = (sint32)(p[2] - geometry_workspace.segment_base[2]) >> 20;
    rotation_load(&geometry_workspace.segment_rotation, 8);
    for (axis = 0; axis < 3; ++axis)
    {
        first[axis] = xport_gte_read_data(25 + axis);
    }
    origin[0] = geometry_workspace.segment_origin[0];
    origin[1] = geometry_workspace.segment_origin[1];
    xport_gte_execute(0x4A6012);
    rotation_load(&geometry_workspace.view.inverse, 16);
    origin[2] = geometry_workspace.segment_origin[2];
    for (axis = 0; axis < 3; ++axis)
    {
        second[axis] = xport_gte_read_data(25 + axis);
    }
    packed = coarse[0] & 0xFFFF | coarse[1] << 16;
    xport_gte_write_data(0, packed);
    xport_gte_write_data(1, coarse[2]);
    xport_gte_execute(0x446012);
    for (axis = 0; axis < 3; ++axis)
    {
        final[axis] = xport_gte_read_data(25 + axis);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        uint32 a = (sint32)(final[axis] - origin[axis]) >> (shift & 31);
        uint32 b = ((sint32)second[axis] >> (shift & 31)) - first[axis];
        final[axis] = axis == 1 ? b - a : b + a;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        scene_ctc(5 + axis, final[axis]);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        geometry_workspace.origin[axis] = final[axis];
    }
    return packed;
}

uint32 model_box_classify(MODEL_VECTOR lower, MODEL_VECTOR upper)
{
    MODEL_VECTOR corners[8];
    for (uint32 i = 0; i < 8; ++i)
    {
        corners[i].xy = (i & 1 ? upper.xy : lower.xy) & 0xFFFF | (i & 2 ? upper.xy : lower.xy) & 0xFFFF0000;
        corners[i].z = (uint16)(i & 4 ? upper.z : lower.z);
    }
    return model_bounds_classify(corners);
}

/* GTMAIN.EXE 8006EBB4 */
/* GTOS.EXE 80031DBC */
/* GTMENU.EXE 80037760 */
uint32 model_bounds_classify(const MODEL_VECTOR points[8])
{
    uint32 either = 0, every = 0xFFFFFFFF, screen_every = 0xFFFFFFFF;
    uint32 threshold;
    sint32 width, height;
    uint32 count = 8;
    model_vector_load(0, points);
    xport_gte_execute(0x180001);
    threshold = geometry_workspace.view.near_z;
    width = geometry_workspace.view.width;
    height = geometry_workspace.view.height;
    while (count)
    {
        sint32 flags = scene_gte_flags_get();
        uint32 ix = xport_gte_read_data(9);
        uint32 iy = xport_gte_read_data(10);
        uint32 iz = xport_gte_read_data(11);
        uint32 sxy = xport_gte_read_data(14);
        uint32 bits;
        uint32 screen = 0;
        sint32 sx = (sint16)sxy, sy = (sint16)(sxy >> 16);
        --count;
        ++points;
        xport_gte_execute(0x4BE012);
        xport_gte_write_data(2, ix & 0xFFFF | iy << 16);
        xport_gte_write_data(3, iz);
        if (count)
            model_vector_load(0, points);
        ix = xport_gte_read_data(9);
        iy = xport_gte_read_data(10);
        bits = (iz - threshold) >> 31;
        xport_gte_execute(0x4CE012);
        bits |= (sint32)ix >> 31 & 2 | (sint32)iy >> 31 & 4;
        if (flags < 0)
            bits |= 0x20;
        ix = xport_gte_read_data(9);
        iy = xport_gte_read_data(10);
        bits |= (sint32)ix >> 31 & 8;
        if (count)
            xport_gte_execute(0x180001);
        bits |= (sint32)iy >> 31 & 16;
        if (sx < 0)
            screen |= 2;
        if (sx >= width)
            screen |= 4;
        if (sy < 0)
            screen |= 8;
        if (sy >= height)
            screen |= 16;
        if (flags < 0)
            screen = 0;
        either |= bits;
        every &= bits;
        screen_every &= screen;
    }
    return every | screen_every | either << 16;
}

static sint32 scene_add_checked(sint32 first, sint64 second, uint32 address)
{
    sint64 value = (sint64)first + second;
    if (value < -2147483648LL || value > 2147483647LL)
        game_failure("Original billboard ADD/SUB overflow", address);
    return (sint32)value;
}

/* GTMAIN.EXE 80026594 */
void model_billboards_draw(const uint32 *records, uint32 count)
{
    uint8 *packet, *links;
    uint32 shift;
    MODEL_VECTOR corners[4] = {0};
    if (!count)
        return;
    scene_ctc(8, geometry_workspace.billboard_cos);
    scene_ctc(9, (uint32)geometry_workspace.billboard_sin << 16);
    scene_ctc(10, 0);
    scene_ctc(11, 0);
    scene_ctc(12, 0);
    packet = geometry_workspace.draw_cursor;
    links = geometry_workspace.draw_ordering;
    shift = geometry_workspace.depth_shift;
    do
    {
        uint32 packed = records[2];
        uint32 bottom;
        uint32 top;
        uint32 attribute_index;
        sint32 flags;
        uint32 first_sxy;
        uint32 first_depth;
        uint32 axis;
        sint32 x, y, dx, dy, right, lower;
        uint32 left, upper;
        xport_gte_write_data(9, packed & 0xFFFF);
        xport_gte_execute(0x4BE012);
        bottom = records[1];
        top = bottom + (packed >> 16);
        attribute_index = (sint32)bottom >> 16;
        x = (sint16)records[0];
        y = (sint16)(records[0] >> 16);
        dx = xport_gte_read_data(9);
        dy = xport_gte_read_data(10);
        left = x - (uint32)dx;
        upper = y + (uint32)dy;
        corners[0].v[0] = (sint16)left;
        corners[0].v[1] = (sint16)upper;
        corners[0].v[2] = (sint16)top;
        xport_gte_write_data(0, corners[0].xy);
        xport_gte_write_data(1, corners[0].z);
        right = scene_add_checked(x, dx, 0x80026670);
        lower = scene_add_checked(y, -((sint64)dy), 0x80026674);
        xport_gte_execute(0x180001);
        xport_gte_write_data(6, records[3]);
        corners[1].v[0] = (sint16)right;
        corners[1].v[1] = (sint16)lower;
        corners[1].v[2] = (sint16)top;
        corners[2].v[0] = (sint16)left;
        corners[2].v[1] = (sint16)upper;
        corners[2].v[2] = (sint16)bottom;
        corners[3].v[0] = (sint16)right;
        corners[3].v[1] = (sint16)lower;
        corners[3].v[2] = (sint16)bottom;
        flags = scene_gte_flags_get();
        first_sxy = xport_gte_read_data(14);
        ((uint32 *)packet)[2] = first_sxy;
        first_depth = xport_gte_read_data(19);
        for (axis = 0; axis < 3; ++axis)
        {
            model_vector_load(axis * 2, &corners[axis + 1]);
        }
        xport_gte_execute(0x280030);
        if (flags >= 0)
        {
            if (attribute_index >= course_track.attribute_count)
                game_failure("billboard texture", attribute_index);
            const uint32 *attribute = course_track.attributes + attribute_index * 8;
            uint32 a, b, c;
            a = attribute[1];
            b = attribute[2];
            c = attribute[3];
            ((uint32 *)packet)[3] = a;
            ((uint32 *)packet)[5] = b;
            ((uint32 *)packet)[7] = c;
            /* SWL at packet+0x25 writes the high two bytes */
            packet[36] = (uint8)(c >> 16);
            packet[37] = (uint8)(c >> 24);
            flags = scene_gte_flags_get();
            a = first_depth + xport_gte_read_data(17);
            b = xport_gte_read_data(18);
            c = xport_gte_read_data(19);
            if (flags >= 0)
            {
                sint32 depth = (sint32)(a + b + c) >> 2;
                uint8 *ordering;
                uint32 sxy[3], color;
                depth >>= shift & 31;
                if (depth >= 4096)
                    depth = 4095;
                color = race_resources.depth_cue[depth];
                ordering = links + depth * 4;
                for (axis = 0; axis < 3; ++axis)
                {
                    sxy[axis] = xport_gte_read_data(12 + axis);
                    ((uint32 *)packet)[4 + axis * 2] = sxy[axis];
                }
                xport_gte_write_data(8, color);
                ((uint32 *)packet)[0] = 0x09000000;
                xport_gte_execute(0x780010);
                if (!(first_sxy & sxy[0] & sxy[1] & sxy[2] & 0x80008000))
                {
                    ((uint32 *)packet)[1] = xport_gte_read_data(22);
                    AddPrim(ordering, packet);
                    packet += 40u;
                }
            }
        }
        records += 4;
    } while (--count);
    geometry_workspace.draw_cursor = packet;
}

/* GTMAIN.EXE 800250C8 */
uint32 course_scene_draw(uint8 *ordering_base, uint32 mode)
{
    const COURSE_SEGMENT *buckets[3][64];
    uint32 counts[3] = {0, 0, 0};
    uint32 total, index, all_flags = 0, axis;
    uint8 *packet_cursor;
    uint32 matrix_first, matrix_second;
    sint32 angle;
    model_translation(0);
    matrix_bind_packed_negation(&geometry_workspace.view.inverse);
    lighting_bind();
    packet_cursor = race_frame.cursor;
    geometry_workspace.draw_ordering = ordering_base + 64;
    geometry_workspace.draw_cursor = packet_cursor;
    angle = angle_sin(race_session.view_camera->pose.angles[1]);
    geometry_workspace.billboard_sin = (uint16)(angle / 2);
    angle = angle_cos(race_session.view_camera->pose.angles[1]);
    geometry_workspace.reverse_facing = mode;
    index = race_session.view_camera->segment;
    geometry_workspace.billboard_cos = (uint16)(angle / 2);
    if (index >= course_track.segment_count)
        game_failure("camera segment", index);
    const COURSE_SEGMENT *origin = &course_track.segments[index];
    total = origin->visible_count;
    for (index = 0; index < total; ++index)
    {
        uint32 item = origin->visible[index], group = item >> 14, near_y, far_y, point;
        sint32 classification;
        uint32 visibility;
        uint32 camera_x, camera_z;
        const COURSE_SEGMENT *segment = &course_track.segments[item & 0x3FFF];
        all_flags |= segment->header.flags;
        const COURSE_BOUNDS *bounds = &segment->header.bounds[mode != 0];
        camera_x = geometry_workspace.view.position[0];
        camera_z = geometry_workspace.view.position[2];
        near_y = bounds->bottom - geometry_workspace.view.position[1];
        far_y = bounds->top - geometry_workspace.view.position[1];
        MODEL_VECTOR corners[8];
        for (point = 0; point < 8; ++point)
        {
            const uint32 *corner = bounds->corners[point & 3];
            uint32 x = corner[0] - camera_x, z = corner[1] - camera_z, y = point & 4 ? far_y : near_y;
            uint32 ax = (sint32)x < 0 ? 0 - x : x, ay = (sint32)y < 0 ? 0 - y : y, az = (sint32)z < 0 ? 0 - z : z;
            sint32 shift = 19 - scene_lz_count(ax | ay | az);
            if (shift < 0)
            {
                uint32 amount = (0u - shift) & 31;
                x <<= amount;
                y <<= amount;
                z <<= amount;
            }
            else
            {
                x = (sint32)x >> (shift & 31u);
                y = (sint32)y >> (shift & 31u);
                z = (sint32)z >> (shift & 31u);
            }
            corners[point].xy = (uint16)x | y << 16;
            corners[point].z = (uint16)z;
        }
        visibility = model_bounds_classify(corners);
        classification = visibility & 31 ? 2 : !!(visibility >> 16 & 63);
        if (group < 3)
        {
            if (classification < 2 && counts[classification] < 64)
                buckets[classification][counts[classification]++] = segment;
        }
        else if (classification >= 0 && classification < 2 && counts[2] < 64)
            buckets[2][counts[2]++] = segment;
    }
    /* Preserve the original interleaved transpose and axis negation stores */
    {
        uint32 a = (uint16)geometry_workspace.view.inverse.v[0], b = (uint16)geometry_workspace.view.inverse.v[1], c = (uint16)geometry_workspace.view.inverse.v[2];
        geometry_workspace.segment_rotation.v[0] = (uint16)a;
        a = (uint16)geometry_workspace.view.inverse.v[3];
        geometry_workspace.segment_rotation.v[2] = (uint16)b;
        geometry_workspace.segment_rotation.v[1] = (uint16)c;
        geometry_workspace.segment_rotation.v[3] = (uint16)(0 - a);
        a = (uint16)geometry_workspace.view.inverse.v[4];
        b = (uint16)geometry_workspace.view.inverse.v[5];
        c = (uint16)geometry_workspace.view.inverse.v[6];
        geometry_workspace.segment_rotation.v[5] = (uint16)(0 - a);
        geometry_workspace.segment_rotation.v[4] = (uint16)(0 - b);
        matrix_first = geometry_workspace.view.inverse.word[0];
        a = (uint16)geometry_workspace.view.inverse.v[7];
        b = (uint16)geometry_workspace.view.inverse.v[8];
        geometry_workspace.segment_rotation.v[6] = (uint16)c;
        geometry_workspace.segment_rotation.v[8] = (uint16)a;
        geometry_workspace.segment_rotation.v[7] = (uint16)b;
    }
    matrix_second = geometry_workspace.view.inverse.word[1];
    scene_ctc(8, matrix_first);
    matrix_first = geometry_workspace.view.inverse.word[2];
    scene_ctc(9, matrix_second);
    matrix_second = geometry_workspace.view.inverse.word[3];
    scene_ctc(10, matrix_first);
    matrix_first = geometry_workspace.view.inverse.word[4];
    scene_ctc(11, matrix_second);
    scene_ctc(12, matrix_first);
    {
        uint32 p[3], coarse[3];
        for (axis = 0; axis < 3; ++axis)
        {
            p[axis] = geometry_workspace.view.position[axis];
            coarse[axis] = p[axis] & 0xFFF00000;
        }
        xport_gte_write_data(0, (p[0] - coarse[0]) >> 8 & 0xFFFF | ((p[1] - coarse[1]) >> 8) << 16);
        xport_gte_write_data(1, (p[2] - coarse[2]) >> 8);
        geometry_workspace.segment_base[0] = coarse[0];
        geometry_workspace.segment_base[1] = coarse[1];
        xport_gte_execute(0x4A6012);
        geometry_workspace.segment_base[2] = coarse[2];
        for (axis = 0; axis < 3; ++axis)
        {
            geometry_workspace.segment_origin[axis] = xport_gte_read_data(9 + axis);
        }
    }
    for (index = 0; index < counts[1]; ++index)
    {
        if (hd_course_active())
            course_segment_draw(buckets[1][index], mode);
        else
            course_clipped_draw(buckets[1][index], mode);
    }
    for (index = 0; index < counts[0]; ++index)
    {
        course_segment_draw(buckets[0][index], mode);
    }
    if (!mode)
    {
        uint32 detailed = race_session.replay == 1 && (uint16)geometry_workspace.view.distance >= 387;
        for (index = 0; index < counts[2]; ++index)
        {
            if (detailed)
                course_segment_draw(buckets[2][index], 0);
            else
                course_segment_radial_draw(buckets[2][index]);
        }
    }
    race_frame.cursor = geometry_workspace.draw_cursor;
    return all_flags;
}

/* GTMAIN.EXE 800267E4 */
static void radial_draw(const uint32 *records, uint32 count, uint32 scenery)
{
    uint8 *packet;
    uint32 axis, item;
    PsxGteSnapshot initial;
    if (!count)
        return;
    uint32 rotation[3];
    psx_gte_snapshot(&initial);
    // preserve the full 16.16 offsets while projecting lamp halos
    uint32 ofx = xport_gte_read_control(24), ofy = xport_gte_read_control(25);
    memcpy(rotation, &initial.rotation, sizeof(rotation));
    scene_ctc(19, geometry_workspace.eye.xy);
    scene_ctc(20, geometry_workspace.eye.z);
    scene_ctc(27, 2048);
    scene_ctc(28, 0);
    packet = geometry_workspace.draw_cursor;
    do
    {
        uint32 first = records[0];
        uint32 second = records[1];
        uint32 color;
        sint32 flags;
        uint8 *links;
        uint8 *ordering;
        uint32 shift = geometry_workspace.model_shift;
        uint8 *first_packet, *second_packet;
        sint32 depth, ir0, components[3], mac_x, mac_z, norm, thickness, scale, radius, diagonal, half;
        sint32 pixel_x, pixel_y, half_pixel, ratio;
        uint32 sxy[3], shaded;
        xport_gte_write_data(0, first);
        xport_gte_write_data(1, second);
        count = scene_add_checked(count, -1, scenery ? 0x8002EC84 : 0x800268C4);
        xport_gte_execute(0x180001);
        color = records[4];
        xport_gte_write_data(2, records[2]);
        xport_gte_write_data(3, records[3]);
        flags = scene_gte_flags_get();
        uint32 center = xport_gte_read_data(14);
        ir0 = xport_gte_read_data(8);
        for (axis = 0; axis < 3; ++axis)
        {
            components[axis] = xport_gte_read_data(9 + axis);
        }
        scene_ctc(16, first);
        scene_ctc(17, second);
        links = geometry_workspace.draw_ordering;
        xport_gte_execute(0x4CE012);
        depth = scenery ? (sint32)((uint32)components[2] << (geometry_workspace.depth_shift & 31u)) >> 13 : components[2] >> (geometry_workspace.depth_shift & 31u);
        if (flags < 0)
            goto radial_next;
        for (axis = 0; axis < 3; ++axis)
        {
            if (components[axis] < 0)
                components[axis] = 0u - components[axis];
        }
        if (components[0] < components[1])
        {
            sint32 swap = components[0];
            components[0] = components[1];
            components[1] = swap;
        }
        if (components[0] < components[2])
        {
            sint32 swap = components[0];
            components[0] = components[2];
            components[2] = swap;
        }
        if (components[1] < components[2])
        {
            sint32 swap = components[1];
            components[1] = components[2];
            components[2] = swap;
        }
        norm = components[0] + (uint32)(components[1] >> 1) + (components[2] >> 2);
        mac_x = xport_gte_read_data(25);
        mac_z = xport_gte_read_data(27);
        xport_gte_write_data(8, 2048);
        xport_gte_write_data(6, color | 0x33000000);
        norm = scene_add_checked(norm, norm >> 2, scenery ? 0x8002ED74 : 0x800269B0);
        xport_gte_execute(0x780010);
        thickness = (uint32)(mac_z >> (shift & 31)) - (uint32)mac_x;
        thickness += (uint32)(thickness >> 2);
        scale = scenery ? (sint32)((uint32)ir0 << (geometry_workspace.sprite_shift & 31u)) : ir0 >> (shift & 31);
        if (thickness <= 0)
            goto radial_next;
        second >>= 16;
        second = scenery ? second << (geometry_workspace.sprite_shift & 31u) : (uint32)((sint32)second >> (shift & 31));
        while (norm > 0x7FFF)
        {
            norm >>= 1;
            thickness >>= 1;
        }
        first_packet = packet + 8;
        second_packet = packet + 224;
        shaded = xport_gte_read_data(22);
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)second_packet)[1 + item * 7] = shaded;
        }
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)first_packet)[2 + item * 9] = xport_gte_read_data(14);
        }
        /* DIV consumes the wrapped 32-bit numerator */
        ratio = (uint32)thickness << 12;
        if (!norm)
            ratio = ratio < 0 ? 1 : -1;
        else if (ratio == -2147483647 - 1 && norm == -1)
            ratio = -2147483647 - 1;
        else
            ratio /= norm;
        xport_gte_write_data(8, scale);
        xport_gte_write_data(9, second);
        xport_gte_execute(0x198003D);
        ((uint32 *)packet)[0] = gpu_packet_link((uintptr)first_packet) | 0x01000000;
        ((uint32 *)packet)[1] = 0xE1000220;
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)first_packet)[item * 9] = (gpu_packet_link((uintptr)first_packet) | 0x08000000) + (item + 1) * 36;
        }
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)second_packet)[item * 7] = (gpu_packet_link((uintptr)second_packet) | 0x06000000) + (item + 1) * 28;
        }
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)first_packet)[1 + item * 9] = color | 0x3B000000;
        }
        radius = xport_gte_read_data(9);
        radius = (sint32)(radius * (uint32)((sint32)(ratio + 4096u) >> 1)) >> 12;
        diagonal = radius * 3547u;
        if (depth >= 4096)
            depth = 4095;
        ordering = links + depth * 4;
        if ((uint32)ratio > 4096)
            game_failure("radial projection ratio", (uint32)ratio);
        half = circle_height[ratio];
        uint32 basis[3] = {(uint16)ratio | (0u - half) << 16, (uint32)half << 16, (uint16)ratio};
        diagonal >>= 12;
        half = radius >> 1;
        pixel_x = radius >> 7;
        if (!pixel_x)
            pixel_x = 1;
        pixel_y = diagonal >> 7;
        half_pixel = pixel_x >> 1;
        if (!pixel_y)
            pixel_y = 1;
        uint32 ring[12] = {(uint32)radius << 16, (uint16)diagonal | (uint32)half << 16, (uint16)diagonal | (0u - half) << 16, (0u - radius) << 16, (uint16)-diagonal | (0u - half) << 16, (uint16)-diagonal | (uint32)half << 16, (uint16)-half_pixel | (uint32)pixel_y << 16, (uint16)half_pixel | (uint32)pixel_y << 16, (uint16)pixel_x, (uint16)half_pixel | (0u - pixel_y) << 16, (uint16)-half_pixel | (0u - pixel_y) << 16, (uint16)-pixel_x};
        xport_gte_write_data(8, 1638);
        xport_gte_execute(0x780010);
        scene_ctc(5, 0);
        scene_ctc(6, 0);
        scene_ctc(7, (sint16)initial.h);
        scene_ctc(26, (sint16)initial.h);
        scene_ctc(24, (uint32)(sint16)center << 16);
        scene_ctc(25, (uint32)(sint16)(center >> 16) << 16);
        scene_ctc(0, basis[0]);
        scene_ctc(1, basis[1]);
        scene_ctc(2, basis[2]);
        xport_gte_write_data(0, ring[0]);
        xport_gte_write_data(2, ring[1]);
        xport_gte_write_data(4, ring[2]);
        xport_gte_write_data(1, 0);
        xport_gte_write_data(3, 0);
        xport_gte_write_data(5, 0);
        shaded = xport_gte_read_data(22);
        xport_gte_execute(0x280030);
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)first_packet)[3 + item * 9] = shaded;
        }
        for (item = 0; item < 6; ++item)
        {
            ((uint32 *)first_packet)[5 + item * 9] = shaded;
        }
        for (axis = 0; axis < 4; ++axis)
        {
            static const uint16 destination1[4][6] = {
                {32,  68,  104, 0,   0,   0  },
                {140, 176, 212, 0,   0,   0  },
                {196, 16,  52,  24,  60,  96 },
                {88,  124, 160, 132, 168, 204},
            };
            static const uint16 destination2[4][6] = {
                {16,  44,  72,  164, 24,  52 },
                {100, 128, 156, 80,  108, 136},
                {148, 8,   36,  0,   0,   0  },
                {64,  92,  120, 0,   0,   0  },
            };
            uint32 limit1 = axis < 2 ? 3 : 6, limit2 = axis < 2 ? 6 : 3;
            for (item = 0; item < 3; ++item)
            {
                sxy[item] = xport_gte_read_data(12 + item);
            }
            if (axis < 3)
            {
                for (item = 0; item < 3; ++item)
                {
                    xport_gte_write_data(item * 2, ring[3 + axis * 3 + item]);
                }
                xport_gte_execute(0x280030);
            }
            for (item = 0; item < limit1; ++item)
            {
                ((uint32 *)first_packet)[destination1[axis][item] / 4] = sxy[item % 3];
            }
            for (item = 0; item < limit2; ++item)
            {
                ((uint32 *)second_packet)[destination2[axis][item] / 4] = sxy[item % 3];
            }
            if (axis == 0)
                for (item = 0; item < 6; ++item)
                {
                    ((uint32 *)first_packet)[7 + item * 9] = 0;
                }
            if (axis == 1)
                for (item = 0; item < 6; ++item)
                {
                    ((uint32 *)second_packet)[3 + item * 7] = 0;
                }
            if (axis == 2)
                for (item = 0; item < 6; ++item)
                {
                    ((uint32 *)second_packet)[5 + item * 7] = 0;
                }
        }
        AddPrims(ordering, packet, second_packet + 140);
        packet = second_packet + 168;
        scene_ctc(27, 2048);
        scene_ctc(26, (sint16)initial.h);
        scene_ctc(24, ofx);
        scene_ctc(25, ofy);
        for (axis = 0; axis < 3; ++axis)
        {
            scene_ctc(5 + axis, initial.translation[axis]);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            scene_ctc(axis, rotation[axis]);
        }
    radial_next:
        records += 5;
    } while (count);
    geometry_workspace.draw_cursor = packet;
}

/* GTMAIN.EXE 800267E4 */
void model_radial_draw(const uint32 *records, uint32 count)
{
    radial_draw(records, count, 0);
}

/* GTMAIN.EXE 8002E954 */
void model_sprites_draw(const uint32 *records, uint32 count)
{
    uint8 *packet, *links;
    uint32 shift;
    MODEL_VECTOR corners[4] = {0};
    if (!count)
        return;
    scene_ctc(8, geometry_workspace.billboard_cos);
    scene_ctc(9, (uint32)geometry_workspace.billboard_sin << 16);
    scene_ctc(10, 0);
    scene_ctc(11, 0);
    scene_ctc(12, 0);
    packet = geometry_workspace.draw_cursor;
    links = geometry_workspace.draw_ordering;
    shift = geometry_workspace.depth_shift;
    do
    {
        uint32 size = records[2];
        uint32 packed_z;
        sint32 flags;
        uint32 first_sxy;
        uint32 first_depth;
        uint32 axis;
        uint32 left, upper, front;
        sint32 x, y, dx, dz, right, back;
        xport_gte_write_data(9, size & 65535);
        xport_gte_execute(0x4BE012);
        packed_z = records[1];
        x = (sint16)records[0];
        y = (sint16)(records[0] >> 16);
        dx = xport_gte_read_data(9);
        dz = xport_gte_read_data(10);
        left = x - (uint32)dx;
        upper = y + (size >> 16);
        front = packed_z + dz;
        corners[0].v[0] = (sint16)left;
        corners[0].v[1] = (sint16)upper;
        corners[0].v[2] = (sint16)front;
        xport_gte_write_data(0, corners[0].xy);
        xport_gte_write_data(1, corners[0].z);
        right = scene_add_checked(x, dx, 0x8002EA28);
        back = scene_add_checked(packed_z, -(sint64)dz, 0x8002EA2C);
        xport_gte_execute(0x180001);
        xport_gte_write_data(6, records[3]);
        corners[1].v[0] = (sint16)right;
        corners[1].v[1] = (sint16)upper;
        corners[1].v[2] = (sint16)back;
        corners[2].v[0] = (sint16)left;
        corners[2].v[1] = (sint16)y;
        corners[2].v[2] = (sint16)front;
        corners[3].v[0] = (sint16)right;
        corners[3].v[1] = (sint16)y;
        corners[3].v[2] = (sint16)back;
        flags = scene_gte_flags_get();
        first_sxy = xport_gte_read_data(14);
        ((uint32 *)packet)[2] = first_sxy;
        first_depth = xport_gte_read_data(19);
        for (axis = 0; axis < 3; ++axis)
        {
            model_vector_load(axis * 2, &corners[axis + 1]);
        }
        xport_gte_execute(0x280030);
        if (flags >= 0)
        {
            uint32 a = records[4], b = records[5], c = records[6];
            uint8 *ordering;
            uint32 depth_sum, sxy[3], shade;
            sint32 depth;
            ((uint32 *)packet)[3] = a;
            ((uint32 *)packet)[5] = b;
            ((uint32 *)packet)[7] = c;
            packet[36] = (uint8)(c >> 16);
            packet[37] = (uint8)(c >> 24);
            flags = scene_gte_flags_get();
            depth_sum = first_depth + xport_gte_read_data(17);
            depth_sum += xport_gte_read_data(18);
            depth_sum += xport_gte_read_data(19);
            if (flags >= 0)
            {
                depth = (sint32)((uint32)((sint32)depth_sum >> 2) << (shift & 31)) >> 13;
                if (depth >= 4096)
                    depth = 4095;
                shade = (packed_z >> 16 & 1) ? 0 : race_resources.depth_cue[depth];
                ordering = links + depth * 4;
                for (axis = 0; axis < 3; ++axis)
                {
                    sxy[axis] = xport_gte_read_data(12 + axis);
                    ((uint32 *)packet)[4 + axis * 2] = sxy[axis];
                }
                xport_gte_write_data(8, shade);
                ((uint32 *)packet)[0] = 0x09000000;
                xport_gte_execute(0x780010);
                if (!(first_sxy & sxy[0] & sxy[1] & sxy[2] & 0x80008000))
                {
                    AddPrim(ordering, packet);
                    ((uint32 *)packet)[1] = xport_gte_read_data(22);
                    packet += 40u;
                }
            }
        }
        records += 7;
    } while (--count);
    geometry_workspace.draw_cursor = packet;
}

/* GTMAIN.EXE 8002EBA4 */
void model_radial_effect_draw(const uint32 *records, uint32 count)
{
    radial_draw(records, count, 1);
}
