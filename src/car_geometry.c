#include <string.h>

#include "game_state.h"
#include "hd.h"
#include "game_services.h"
#include "psx_gte.h"

static sint32 geometry_divide(sint32 numerator, sint32 denominator, uint32 address)
{
    if (!denominator)
        game_failure("Original geometry BREAK 7", address);
    if (numerator == -2147483647 - 1 && denominator == -1)
        game_failure("Original geometry BREAK 6", address);
    return numerator / denominator;
}

static uint32 geometry_lz_count(uint32 value)
{
    xport_gte_write_data(30, value);
    return xport_gte_read_data(31);
}

static uint32 geometry_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

/* GTMAIN.EXE 8006A388 */
uint32 view_plane_intersections(SCENE_VIEW *view, const sint16 plane[3])
{
    sint32 px = plane[0], py = plane[1];
    sint32 a = px * view->slope[0];
    uint32 b = px * view->slope[2];
    uint32 c = py * view->slope[3];
    sint32 d = py * view->slope[1];
    uint32 bias = (uint16)plane[2], values[4], flags = 0;
    values[0] = bias + (a >> 12) + (d >> 12);
    values[1] = bias + (b >> 12) + (d >> 12);
    values[2] = bias + (a >> 12) + (c >> 12);
    values[3] = bias + (b >> 12) + (c >> 12);
    if (!(values[0] & 0x8000))
        flags = 0x31;
    if (!(values[1] & 0x8000))
        flags = (flags | 2) ^ 0x60;
    if (!(values[2] & 0x8000))
        flags = (flags | 4) ^ 0x90;
    if (!(values[3] & 0x8000))
        flags = (flags | 8) ^ 0xC0;
    if (flags & 0x10)
    {
        sint32 first = (sint16)values[0], second = (sint16)values[2];
        uint32 fraction = geometry_divide(view->height * first, second - first, 0x8006A48C);
        view->corners[4].y = view->top - fraction;
    }
    if (flags & 0x20)
    {
        sint32 first = (sint16)values[0], second = (sint16)values[1];
        uint32 fraction = geometry_divide(view->width * first, second - first, 0x8006A4F0);
        view->corners[5].x = view->left - fraction;
    }
    if (flags & 0x40)
    {
        sint32 first = (sint16)values[1], second = (sint16)values[3];
        uint32 fraction = geometry_divide(view->height * first, second - first, 0x8006A554);
        view->corners[6].y = view->top - fraction;
    }
    if (flags & 0x80)
    {
        sint32 first = (sint16)values[2], second = (sint16)values[3];
        uint32 fraction = geometry_divide(view->width * first, second - first, 0x8006A5B8);
        view->corners[7].x = view->left - fraction;
    }
    return flags & 15;
}

/* GTMAIN.EXE 8006A64C */
/* GTOS.EXE 80031D14 */
/* GTMENU.EXE 800376B8 */
uint32 model_matrix_bind(ROTATION *matrix)
{
    matrix_bind_packed_negation(matrix);
    for (uint32 i = 0; i < 5; ++i)
    {
        matrix->word[i] = xport_gte_read_control(i);
    }
    return matrix->word[4];
}

/* GTMAIN.EXE 8006CB9C */
sint32 model_transform_draw(const CAR_GEOMETRY *bundle, uint32 mode)
{
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 ax;
    uint32 ay;
    uint32 az;
    uint32 swap;
    sint32 distance;
    sint32 extent;
    uint32 selected;
    uint32 bits;
    uint32 index;
    sint32 order, exponent, difference, shift;
    x = geometry_workspace.object.position[0] - geometry_workspace.view.position[0];
    y = geometry_workspace.object.position[1] - geometry_workspace.view.position[1];
    z = geometry_workspace.object.position[2] - geometry_workspace.view.position[2];
    ax = geometry_abs(x);
    ay = geometry_abs(y);
    az = geometry_abs(z);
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
    distance = ax + ((sint32)ay >> 1) + ((sint32)az >> 2);
    extent = geometry_workspace.view.scale_squared << 4;
    const uint32 position[3] = {x, y, z};
    sint32 preview = hd_preview_capture(bundle);
    selected = race_model_range_index(bundle->distance, 3, position, extent);
    if (selected == 0xFFFFFFFF)
        return -1;
    if (mode)
        selected = 2 * (mode != 1);
    const CAR_MESH *model = &bundle->levels[selected];
    exponent = 31 - geometry_lz_count(geometry_abs(x) | geometry_abs(y) | geometry_abs(z));
    order = model->exponent + 1;
    if (exponent < order)
        exponent = order;
    difference = exponent - (uint32)order;
    shift = exponent - 13u;
    if (shift < 0)
        shift = 0;
    geometry_workspace.depth_shift = shift;
    geometry_workspace.model_shift = difference;
    geometry_workspace.translation.v[0] = (sint16)((sint32)x >> (shift & 31u));
    geometry_workspace.translation.v[1] = (sint16)((sint32)y >> (shift & 31u));
    geometry_workspace.translation.v[2] = (sint16)((sint32)z >> (shift & 31u));
    matrix_bind_packed_negation(&geometry_workspace.view.inverse);
    xport_gte_write_data(0, geometry_workspace.translation.xy);
    xport_gte_write_data(1, geometry_workspace.translation.z);
    xport_gte_execute(0x486012);
    for (index = 0; index < 3; ++index)
    {
        geometry_workspace.origin[index] = xport_gte_read_data(9 + index);
    }
    y = geometry_workspace.origin[1];
    gte_ctc2(geometry_workspace.origin[0], 5);
    x = geometry_workspace.origin[2];
    gte_ctc2(y, 6);
    gte_ctc2(x, 7);
    matrix_multiply(&geometry_workspace.reflection, &geometry_workspace.view.inverse, &geometry_workspace.object.rotation);
    matrix_scale_gte(&geometry_workspace.transform, &geometry_workspace.reflection, 4096);
    matrix_shift(&geometry_workspace.transform, &geometry_workspace.transform, difference);
    model_matrix_bind(&geometry_workspace.transform);
    lighting_bind();
    bits = model_box_classify(model->lower, model->upper);
    if (bits & 31)
        return -1;
    ROTATION inverse;
    matrix_transpose(&inverse, &geometry_workspace.object.rotation);
    matrix_scale_gte(&inverse, &inverse, (uint16)-4096);
    matrix_rotate_short(&geometry_workspace.eye, &inverse, &geometry_workspace.translation);
    if (geometry_workspace.reflection_mask)
    {
        sint32 ratio = geometry_divide((uint32)(distance >> 8) << 12, ((sint32)(((sint64)(extent >> 8) * 2560) >> 8)), 0x8006CF88);
        sint32 factor = 4096 - geometry_workspace.attenuation, intensity;
        uint32 rgb;
        if (factor < 0)
            factor = 0;
        intensity = (sint32)((80u - ((sint32)(ratio * 80u) >> 12)) * factor) >> 12;
        if (intensity < 0)
            intensity = 0;
        else if (intensity >= 64)
            intensity = 64;
        rgb = intensity | (uint32)intensity << 8 | (uint32)intensity << 16;
        geometry_workspace.reflection_color[0] = rgb | 0x26000000;
        geometry_workspace.reflection_color[1] = rgb | 0x2E000000;
        matrix_shift(&geometry_workspace.reflection, &geometry_workspace.reflection, geometry_workspace.reflection_shift);
        if (!geometry_workspace.winding)
            matrix_negate_axes(&geometry_workspace.reflection, &geometry_workspace.reflection);
        gte_ctc2(geometry_workspace.reflection_x, 13);
        gte_ctc2(geometry_workspace.reflection_y, 14);
        rotation_load(&geometry_workspace.reflection, 8);
    }
    if (preview)
    {
        hd_preview_light();
        return selected;
    }
    if (hd_course_active())
        return selected;
    rotation_load(&geometry_workspace.transform, 0);
    geometry_workspace.draw_cursor = race_frame.cursor;
    if (bits >> 16 & 63)
        model_primitives_clipped_draw(model);
    else
        model_primitives_draw(model);
    race_frame.cursor = geometry_workspace.draw_cursor;
    return selected;
}

static void geometry_vertex_packet(uint8 *packet, const CLIP_VERTEX *vertex, uint32 offset)
{
    uint32 screen = vertex->screen, uv = vertex->uv;
    *(uint32 *)(packet + offset) = screen;
    uv >>= 7;
    packet[offset + 4] = (uint8)uv;
    packet[offset + 5] = (uint8)(uv >> 16);
}

/* GTMAIN.EXE 8006A69C */
/* GTMENU.EXE 8003F09C */
/* GTOS.EXE 800390B4 */
uint32 polygon_clip_draw(void)
{
    CLIP_VERTEX *points[15];
    uint32 count = polygon_clip_vertices(points, 1, 0);
    if (!count)
        return 0;
    uint8 *packet;
    uint32 result;
    CLIP_VERTEX **left = points, **right = points + count - 1, *first, *last;
    {
        uint32 color = geometry_workspace.chain.color | 0x08000000, clut = geometry_workspace.chain.clut, tpage = geometry_workspace.chain.page;
        uint8 *last_packet = NULL;
        packet = geometry_workspace.chain.first;
        first = *left;
        ++left;
        last = *right;
        --right;
        while (left < right)
        {
            uint8 *next = packet + 40;
            ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + (uint32)(next - packet);
            packet[3] = (uint8)9;
            geometry_vertex_packet(packet, first, 8);
            geometry_vertex_packet(packet, last, 24);
            first = *left;
            ++left;
            last = *right;
            --right;
            geometry_vertex_packet(packet, first, 16);
            geometry_vertex_packet(packet, last, 32);
            last_packet = packet;
            ((uint32 *)packet)[1] = color;
            ((uint16 *)packet)[7] = (uint16)clut;
            ((uint16 *)packet)[11] = (uint16)tpage;
            packet = next;
        }
        geometry_workspace.chain.cursor = packet;
        if (left == right)
        {
            CLIP_VERTEX *middle;
            geometry_vertex_packet(packet, first, 8);
            geometry_vertex_packet(packet, last, 24);
            middle = *left;
            ((uint32 *)packet)[0] = 0x07000000;
            ((uint32 *)packet)[1] = color & 0xF7FFFFFF;
            ((uint16 *)packet)[7] = (uint16)clut;
            ((uint16 *)packet)[11] = (uint16)tpage;
            geometry_vertex_packet(packet, middle, 16);
            last_packet = packet;
            geometry_workspace.chain.cursor = packet + 32;
        }
        AddPrims(geometry_workspace.chain.ordering, geometry_workspace.chain.first, last_packet);
        result = 1;
    }
    polygon_clip_restore();
    return result;
}

/* GTMAIN.EXE 80071268 */
/* GTMENU.EXE 80032F18 */
/* GTOS.EXE 8002CE68 */
sint32 render_context_init(MODEL_POSE *object)
{
    *object = (MODEL_POSE){.rotation = identity_rotation};
    return 4096;
}

CAR_GEOMETRY car_models[ROSTER_CAPACITY];

const uint8 face_words[8] = {4, 4, 6, 7, 7, 7, 9, 10};

/* GTMAIN.EXE 800712A4 */
/* GTMENU.EXE 80036D00 */
/* GTOS.EXE 8002CC74 */
static uint32 *model_sections_relocate(CAR_MESH *mesh, uint32 *cursor, uint32 *end)
{
    if (end - cursor < 20)
        game_failure("car mesh header", 0);
    memcpy(&mesh->vertex_count, cursor + 10, 2);
    memcpy(&mesh->normal_count, (uint8 *)cursor + 42, 2);
    memcpy(mesh->count, cursor + 11, 16);
    memcpy(&mesh->lower, cursor + 15, 8);
    memcpy(&mesh->upper, cursor + 17, 8);
    mesh->exponent = (sint16)cursor[19];
    mesh->radius = (sint16)(cursor[19] >> 16);
    cursor += 20;
    if (end - cursor < 2 * (mesh->vertex_count + mesh->normal_count))
        game_failure("car mesh vectors", mesh->vertex_count);
    mesh->vertices = (const MODEL_VECTOR *)cursor;
    cursor += mesh->vertex_count * 2;
    mesh->normals = (const MODEL_VECTOR *)cursor;
    cursor += mesh->normal_count * 2;
    for (uint32 i = 0; i < 8; ++i)
    {
        uint32 words = mesh->count[i] * face_words[i];
        if ((size_t)(end - cursor) < words)
            game_failure("car faces", i);
        mesh->records[i] = cursor;
        for (uint32 j = 0; j < mesh->count[i]; ++j)
        {
            const uint32 *face = cursor + j * face_words[i];
            uint32 a = face[0], b = face[1], c = face[2];
            if ((a & 511) >= mesh->vertex_count || (a >> 9 & 511) >= mesh->vertex_count || (a >> 18 & 511) >= mesh->vertex_count || i & 1 && (b & 511) >= mesh->vertex_count)
                game_failure("car vertex index", j);
            if ((b >> 9 & 1023) >= mesh->normal_count || (b >> 19 & 1023) >= mesh->normal_count || (c & 1023) >= mesh->normal_count || i & 1 && (c >> 10 & 1023) >= mesh->normal_count)
                game_failure("car normal index", j);
        }
        cursor += words;
    }
    return cursor;
}

/* GTMAIN.EXE 8007131C */
/* GTMENU.EXE 80036D78 */
/* GTOS.EXE 8002CCEC */
static void model_texture_bits(CAR_MESH *mesh, uint32 page)
{
    for (uint32 i = 4; i < 8; ++i)
    {
        uint32 *record = (uint32 *)mesh->records[i];
        for (uint32 j = 0; j < mesh->count[i]; ++j)
        {
            record[5] = record[5] & 0xFFE0FFFF | (page & 31) << 16;
            record += face_words[i];
        }
    }
}

/* GTMAIN.EXE 8006EA44 */
/* GTMENU.EXE 8003ED40 */
/* GTOS.EXE 800314A4 */
static void model_distances_square(CAR_GEOMETRY *bundle)
{
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 value = (sint32)bundle->file[16 + i * 2] >> 14;
        bundle->distance[i] = value * value;
    }
}

/* GTMAIN.EXE 8007966C */
/* GTMENU.EXE 8003ED8C */
/* GTOS.EXE 800314F0 */
static void model_materials_relocate(CAR_SHADOW *shadow, const uint32 *cursor, const uint32 *end)
{
    if (end - cursor < 8)
        game_failure("car shadow header", 0);
    memcpy(shadow->count, cursor, 4);
    shadow->exponent = (uint16)cursor[1];
    memcpy(&shadow->lower, cursor + 2, 8);
    memcpy(&shadow->upper, cursor + 4, 8);
    cursor += 8;
    if (end - cursor != 6 * shadow->count[0] + 8 * shadow->count[1])
        game_failure("car shadow size", (uint32)(end - cursor));
    shadow->faces[0] = (const MODEL_VECTOR *)cursor;
    shadow->faces[1] = shadow->faces[0] + 3 * shadow->count[0];
}

/* GTMAIN.EXE 800713A8 */
/* GTMENU.EXE 80036E04 */
/* GTOS.EXE 8002CD78 */
void model_bundle_relocate(CAR_GEOMETRY *bundle, uint32 size, uint32 page)
{
    if (size < 88 || size > sizeof(bundle->file) || size % 4 || memcmp(bundle->file, "@(#)GT-CAR", 11) || (uint16)bundle->file[15] != 3)
        game_failure("car geometry", size);
    hd_preview_invalidate(bundle);
    memcpy(bundle->wheel, bundle->file + 4, 32);
    memcpy(bundle->axle, bundle->file + 12, 8);
    uint32 *cursor = bundle->file + 22;
    uint32 *end = bundle->file + size / 4;
    for (uint32 i = 0; i < 3; ++i)
    {
        cursor = model_sections_relocate(&bundle->levels[i], cursor, end);
    }
    model_distances_square(bundle);
    model_materials_relocate(&bundle->shadow, cursor, end);
    for (uint32 i = 0; i < 3; ++i)
    {
        model_texture_bits(&bundle->levels[i], page);
    }
}

/* GTMAIN.EXE 800715F0 */
/* GTOS.EXE 8002E668 */
/* GTMENU.EXE 80037908 */
uint32 matrix_negate_axes(ROTATION *out, const ROTATION *matrix)
{
    uint32 word3, word1, negated, result;
    if (matrix != out)
    {
        word3 = matrix->word[3];
        out->word[0] = matrix->word[0];
        out->word[4] = matrix->word[4];
        out->word[3] = word3;
    }
    word1 = matrix->word[1];
    negated = 0 - matrix->word[2];
    if (negated & 65535)
        negated += 65536;
    result = (word1 ^ 0xFFFF0000) + 65536;
    out->word[2] = negated;
    out->word[1] = result;
    return result;
}

static uint32 vehicle_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static sint32 vehicle_asr(uint32 value, uint32 shift)
{
    return (sint32)value >> (shift & 31);
}

static uint32 vehicle_lz(uint32 value, uint32 address)
{
    xport_gte_write_data(30, value);
    return xport_gte_read_data(31);
}

static uint32 vehicle_flags_get(uint32 address)
{
    PsxGteSnapshot state;
    psx_gte_snapshot(&state);
    return state.flag;
}

static void vehicle_gpf(void)
{
    SVECTOR input;
    VECTOR output;
    input.vx = (sint16)xport_gte_read_data(9);
    input.vy = (sint16)xport_gte_read_data(10);
    input.vz = (sint16)xport_gte_read_data(11);
    input.pad = 0;
    gte_gpf12(&input, (sint16)xport_gte_read_data(8), &output);
}

static void vehicle_translation(void)
{
    uint32 a, b;
    matrix_bind_packed_negation(&geometry_workspace.view.inverse);
    xport_gte_write_data(0, geometry_workspace.translation.xy);
    xport_gte_write_data(1, geometry_workspace.translation.z);
    xport_gte_execute(0x486012);
    geometry_workspace.origin[0] = xport_gte_read_data(9);
    geometry_workspace.origin[1] = xport_gte_read_data(10);
    geometry_workspace.origin[2] = xport_gte_read_data(11);
    b = geometry_workspace.origin[1];
    gte_ctc2(geometry_workspace.origin[0], 5);
    a = geometry_workspace.origin[2];
    gte_ctc2(b, 6);
    gte_ctc2(a, 7);
}

/* GTMAIN.EXE 8001E410 */
sint32 driver_hidden(RACE_VEHICLE *car)
{
    const RACE_CAMERA *driver = race_session.view_camera;
    return car == driver->car ? (sint8)driver->cockpit : 0;
}

/* GTMAIN.EXE 8006D1E0 */
sint32 model_wheel_matrix(sint32 scale)
{
    sint32 x = geometry_workspace.wheel_rotation.v[2], y = geometry_workspace.wheel_rotation.v[5];
    sint32 z = geometry_workspace.wheel_rotation.v[8];
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    vehicle_gpf();
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    geometry_workspace.wheel_rotation.v[5] = (sint16)y;
    geometry_workspace.wheel_rotation.v[2] = (sint16)x;
    geometry_workspace.wheel_rotation.v[8] = (sint16)z;
    return matrix_multiply(&geometry_workspace.wheel_rotation, &geometry_workspace.object.rotation, &geometry_workspace.wheel_rotation);
}

/* GTMAIN.EXE 8006D2C4 */
uint32 model_wheel_draw(sint32 radius, uint32 detail)
{
    uint32 x = geometry_workspace.wheel_position[0], cx = geometry_workspace.view.position[0];
    uint32 y = geometry_workspace.wheel_position[1], z = geometry_workspace.wheel_position[2];
    uint32 cy = geometry_workspace.view.position[1], cz = geometry_workspace.view.position[2];
    sint32 exponent, minimum, difference, shift;
    x -= cx;
    y -= cy;
    z -= cz;
    minimum = 31 - (sint32)vehicle_lz(radius, 0x8006D338);
    exponent = 31 - (sint32)vehicle_lz(vehicle_abs(x) | vehicle_abs(y) | vehicle_abs(z), 0x8006D37C);
    ++minimum;
    if (exponent < minimum)
        exponent = minimum;
    difference = exponent - minimum;
    shift = exponent - 13;
    if (shift < 0)
        shift = 0;
    minimum -= 13;
    geometry_workspace.depth_shift = shift;
    geometry_workspace.model_shift = difference;
    geometry_workspace.translation.v[0] = (sint16)vehicle_asr(x, shift);
    geometry_workspace.translation.v[1] = (sint16)vehicle_asr(y, shift);
    geometry_workspace.translation.v[2] = (sint16)vehicle_asr(z, shift);
    if (minimum > 0)
        radius = vehicle_asr(radius, minimum);
    else if (minimum < 0)
        radius = (uint32)radius << ((0u - minimum) & 31);
    ROTATION inverse;
    matrix_transpose(&inverse, &geometry_workspace.wheel_rotation);
    matrix_scale_gte(&inverse, &inverse, (uint16)(0u - radius));
    matrix_rotate_short(&geometry_workspace.eye, &inverse, &geometry_workspace.translation);
    vehicle_translation();
    matrix_multiply(&geometry_workspace.transform, &geometry_workspace.view.inverse, &geometry_workspace.wheel_rotation);
    matrix_scale_gte(&geometry_workspace.transform, &geometry_workspace.transform, (uint16)radius);
    matrix_shift(&geometry_workspace.transform, &geometry_workspace.transform, difference);
    model_matrix_bind(&geometry_workspace.transform);
    lighting_bind();
    return wheel_faces_draw(&race_frame, detail);
}

const uint32 wheel_faces[][8] = {
    {0x00001050, 0x3805F800, 0x00000000, 0x381AF800, 0xF4770B89, 0x2A0CF800, 0xF9C20F12, 0x3007F800},
    {0xF4770B89, 0x2A0CF800, 0x00000000, 0x381AF800, 0xEFB00000, 0x231AF800, 0xF0EE063E, 0x2512F800},
    {0xEFB00000, 0x231AF800, 0x00000000, 0x381AF800, 0xF477F477, 0x2A28F800, 0xF0EEF9C2, 0x2522F800},
    {0xF477F477, 0x2A28F800, 0x00000000, 0x381AF800, 0x0000EFB0, 0x382FF800, 0xF9C2F0EE, 0x302DF800},
    {0x0000EFB0, 0x382FF800, 0x00000000, 0x381AF800, 0x0B89F477, 0x4628F800, 0x063EF0EE, 0x402DF800},
    {0x0B89F477, 0x4628F800, 0x00000000, 0x381AF800, 0x10500000, 0x4D1AF800, 0x0F12F9C2, 0x4B22F800},
    {0x10500000, 0x4D1AF800, 0x00000000, 0x381AF800, 0x0B890B89, 0x460CF800, 0x0F12063E, 0x4B12F800},
    {0x0B890B89, 0x460CF800, 0x00000000, 0x381AF800, 0x00001050, 0x3805F800, 0x063E0F12, 0x4007F800},
    {0x00001050, 0x20000800, 0xF9C20F12, 0x20000800, 0xF4770B89, 0x20000800, 0x063E0F12, 0x20000800},
    {0x063E0F12, 0x20000800, 0xF4770B89, 0x20000800, 0xF0EE063E, 0x20000800, 0x0B890B89, 0x20000800},
    {0x0B890B89, 0x20000800, 0xF0EE063E, 0x20000800, 0xEFB00000, 0x20000800, 0x0F12063E, 0x20000800},
    {0x0F12063E, 0x20000800, 0xEFB00000, 0x20000800, 0xF0EEF9C2, 0x20000800, 0x10500000, 0x20000800},
    {0x10500000, 0x20000800, 0xF0EEF9C2, 0x20000800, 0xF477F477, 0x20000800, 0x0F12F9C2, 0x20000800},
    {0x0F12F9C2, 0x20000800, 0xF477F477, 0x20000800, 0xF9C2F0EE, 0x20000800, 0x0B89F477, 0x20000800},
    {0x0B89F477, 0x20000800, 0xF9C2F0EE, 0x20000800, 0x0000EFB0, 0x20000800, 0x063EF0EE, 0x20000800},
    {0x00001050, 0x23000800, 0x00001050, 0x230FF800, 0xF9C20F12, 0x200FF800, 0xF9C20F12, 0x20000800},
    {0xF9C20F12, 0x20000800, 0xF9C20F12, 0x200FF800, 0xF4770B89, 0x230FF800, 0xF4770B89, 0x23000800},
    {0xF4770B89, 0x23000800, 0xF4770B89, 0x230FF800, 0xF0EE063E, 0x200FF800, 0xF0EE063E, 0x20000800},
    {0xF0EE063E, 0x20000800, 0xF0EE063E, 0x200FF800, 0xEFB00000, 0x230FF800, 0xEFB00000, 0x23000800},
    {0xEFB00000, 0x23000800, 0xEFB00000, 0x230FF800, 0xF0EEF9C2, 0x200FF800, 0xF0EEF9C2, 0x20000800},
    {0xF0EEF9C2, 0x20000800, 0xF0EEF9C2, 0x200FF800, 0xF477F477, 0x230FF800, 0xF477F477, 0x23000800},
    {0xF477F477, 0x23000800, 0xF477F477, 0x230FF800, 0xF9C2F0EE, 0x200FF800, 0xF9C2F0EE, 0x20000800},
    {0xF9C2F0EE, 0x20000800, 0xF9C2F0EE, 0x200FF800, 0x0000EFB0, 0x230FF800, 0x0000EFB0, 0x23000800},
    {0x0000EFB0, 0x23000800, 0x0000EFB0, 0x230FF800, 0x063EF0EE, 0x200FF800, 0x063EF0EE, 0x20000800},
    {0x063EF0EE, 0x20000800, 0x063EF0EE, 0x200FF800, 0x0B89F477, 0x230FF800, 0x0B89F477, 0x23000800},
    {0x0B89F477, 0x23000800, 0x0B89F477, 0x230FF800, 0x0F12F9C2, 0x200FF800, 0x0F12F9C2, 0x20000800},
    {0x0F12F9C2, 0x20000800, 0x0F12F9C2, 0x200FF800, 0x10500000, 0x230FF800, 0x10500000, 0x23000800},
    {0x10500000, 0x23000800, 0x10500000, 0x230FF800, 0x0F12063E, 0x200FF800, 0x0F12063E, 0x20000800},
    {0x0F12063E, 0x20000800, 0x0F12063E, 0x200FF800, 0x0B890B89, 0x230FF800, 0x0B890B89, 0x23000800},
    {0x0B890B89, 0x23000800, 0x0B890B89, 0x230FF800, 0x063E0F12, 0x200FF800, 0x063E0F12, 0x20000800},
    {0x063E0F12, 0x20000800, 0x063E0F12, 0x200FF800, 0x00001050, 0x230FF800, 0x00001050, 0x23000800},
    {0x00001090, 0x3805F800, 0x00000000, 0x381AF800, 0xF1A80848, 0x2610F800, 0xF7B80E58, 0x2E08F800},
    {0xF1A80848, 0x2610F800, 0x00000000, 0x381AF800, 0xF1A8F7B8, 0x2624F800, 0xEF700000, 0x231AF800},
    {0xF1A8F7B8, 0x2624F800, 0x00000000, 0x381AF800, 0x0000EF70, 0x382FF800, 0xF7B8F1A8, 0x2E2CF800},
    {0x0000EF70, 0x382FF800, 0x00000000, 0x381AF800, 0x0E58F7B8, 0x4A24F800, 0x0848F1A8, 0x422CF800},
    {0x0E58F7B8, 0x4A24F800, 0x00000000, 0x381AF800, 0x0E580848, 0x4A10F800, 0x10900000, 0x4D1AF800},
    {0x0E580848, 0x4A10F800, 0x00000000, 0x381AF800, 0x00001090, 0x3805F800, 0x08480E58, 0x4208F800},
    {0x00001090, 0x20000800, 0xF7B80E58, 0x20000800, 0xF1A80848, 0x20000800, 0x08480E58, 0x20000800},
    {0x08480E58, 0x20000800, 0xF1A80848, 0x20000800, 0xEF700000, 0x20000800, 0x0E580848, 0x20000800},
    {0x0E580848, 0x20000800, 0xEF700000, 0x20000800, 0xF1A8F7B8, 0x20000800, 0x10900000, 0x20000800},
    {0x10900000, 0x20000800, 0xF1A8F7B8, 0x20000800, 0xF7B8F1A8, 0x20000800, 0x0E58F7B8, 0x20000800},
    {0x0E58F7B8, 0x20000800, 0xF7B8F1A8, 0x20000800, 0x0000EF70, 0x20000800, 0x0848F1A8, 0x20000800},
    {0x00001090, 0x23000800, 0x00001090, 0x230FF800, 0xF7B80E58, 0x200FF800, 0xF7B80E58, 0x20000800},
    {0xF7B80E58, 0x20000800, 0xF7B80E58, 0x200FF800, 0xF1A80848, 0x230FF800, 0xF1A80848, 0x23000800},
    {0xF1A80848, 0x23000800, 0xF1A80848, 0x230FF800, 0xEF700000, 0x200FF800, 0xEF700000, 0x20000800},
    {0xEF700000, 0x20000800, 0xEF700000, 0x200FF800, 0xF1A8F7B8, 0x230FF800, 0xF1A8F7B8, 0x23000800},
    {0xF1A8F7B8, 0x23000800, 0xF1A8F7B8, 0x230FF800, 0xF7B8F1A8, 0x200FF800, 0xF7B8F1A8, 0x20000800},
    {0xF7B8F1A8, 0x20000800, 0xF7B8F1A8, 0x200FF800, 0x0000EF70, 0x230FF800, 0x0000EF70, 0x23000800},
    {0x0000EF70, 0x23000800, 0x0000EF70, 0x230FF800, 0x0848F1A8, 0x200FF800, 0x0848F1A8, 0x20000800},
    {0x0848F1A8, 0x20000800, 0x0848F1A8, 0x200FF800, 0x0E58F7B8, 0x230FF800, 0x0E58F7B8, 0x23000800},
    {0x0E58F7B8, 0x23000800, 0x0E58F7B8, 0x230FF800, 0x10900000, 0x200FF800, 0x10900000, 0x20000800},
    {0x10900000, 0x20000800, 0x10900000, 0x200FF800, 0x0E580848, 0x230FF800, 0x0E580848, 0x23000800},
    {0x0E580848, 0x23000800, 0x0E580848, 0x230FF800, 0x08480E58, 0x200FF800, 0x08480E58, 0x20000800},
    {0x08480E58, 0x20000800, 0x08480E58, 0x200FF800, 0x00001090, 0x230FF800, 0x00001090, 0x23000800},
    {0xF3A50C5B, 0x20000800, 0xEEAF0000, 0x20000800, 0x0C5B0C5B, 0x20000800, 0x00001151, 0x20000800},
    {0xF3A5F3A5, 0x20000800, 0x11510000, 0x20000800, 0x0C5B0C5B, 0x20000800, 0xEEAF0000, 0x20000800},
    {0x0000EEAF, 0x20000800, 0x0C5BF3A5, 0x20000800, 0x11510000, 0x20000800, 0xF3A5F3A5, 0x20000800},
    {0xEEAF0000, 0x231AF800, 0xF3A50C5B, 0x290BF800, 0x00001151, 0x3805F800, 0x00000000, 0x381AF800},
    {0x00001151, 0x3805F800, 0x0C5B0C5B, 0x470BF800, 0x11510000, 0x4D1AF800, 0x00000000, 0x381AF800},
    {0x11510000, 0x4D1AF800, 0x0C5BF3A5, 0x4729F800, 0x0000EEAF, 0x382FF800, 0x00000000, 0x381AF800},
    {0x0000EEAF, 0x382FF800, 0xF3A5F3A5, 0x2929F800, 0xEEAF0000, 0x231AF800, 0x00000000, 0x381AF800},
    {0xEEAF0000, 0x20000800, 0xF3A50C5B, 0x23000800, 0xF3A50C5B, 0x230FF800, 0xEEAF0000, 0x200FF800},
    {0xF3A50C5B, 0x23000800, 0x00001151, 0x20000800, 0x00001151, 0x200FF800, 0xF3A50C5B, 0x230FF800},
    {0x00001151, 0x20000800, 0x0C5B0C5B, 0x23000800, 0x0C5B0C5B, 0x230FF800, 0x00001151, 0x200FF800},
    {0x0C5B0C5B, 0x23000800, 0x11510000, 0x20000800, 0x11510000, 0x200FF800, 0x0C5B0C5B, 0x230FF800},
    {0x11510000, 0x20000800, 0x0C5BF3A5, 0x23000800, 0x0C5BF3A5, 0x230FF800, 0x11510000, 0x200FF800},
    {0x0C5BF3A5, 0x23000800, 0x0000EEAF, 0x20000800, 0x0000EEAF, 0x200FF800, 0x0C5BF3A5, 0x230FF800},
    {0x0000EEAF, 0x20000800, 0xF3A5F3A5, 0x23000800, 0xF3A5F3A5, 0x230FF800, 0x0000EEAF, 0x200FF800},
    {0xF3A5F3A5, 0x23000800, 0xEEAF0000, 0x20000800, 0xEEAF0000, 0x200FF800, 0xF3A5F3A5, 0x230FF800},
    {0xED870000, 0x20000800, 0x12790000, 0x20000800, 0x093C1000, 0x20000800, 0xF6C41000, 0x20000800},
    {0xF6C4F000, 0x20000800, 0x093CF000, 0x20000800, 0x12790000, 0x20000800, 0xED870000, 0x20000800},
    {0xED870000, 0x211AF800, 0xF6C41000, 0x2C06F800, 0x093C1000, 0x4406F800, 0x00000000, 0x381AF800},
    {0x093C1000, 0x4406F800, 0x12790000, 0x4F1AF800, 0x093CF000, 0x442EF800, 0x00000000, 0x381AF800},
    {0x093CF000, 0x442EF800, 0xF6C4F000, 0x2C2EF800, 0xED870000, 0x211AF800, 0x00000000, 0x381AF800},
    {0xED870000, 0x20000800, 0xF6C41000, 0x23000800, 0xF6C41000, 0x230FF800, 0xED870000, 0x200FF800},
    {0xF6C41000, 0x23000800, 0x093C1000, 0x20000800, 0x093C1000, 0x200FF800, 0xF6C41000, 0x230FF800},
    {0x093C1000, 0x20000800, 0x12790000, 0x23000800, 0x12790000, 0x230FF800, 0x093C1000, 0x200FF800},
    {0x12790000, 0x23000800, 0x093CF000, 0x20000800, 0x093CF000, 0x200FF800, 0x12790000, 0x230FF800},
    {0x093CF000, 0x20000800, 0xF6C4F000, 0x23000800, 0xF6C4F000, 0x230FF800, 0x093CF000, 0x200FF800},
    {0xF6C4F000, 0x23000800, 0xED870000, 0x20000800, 0xED870000, 0x200FF800, 0xF6C4F000, 0x230FF800},
    {0xF0001000, 0x2406F800, 0x10001000, 0x4C06F800, 0x1000F000, 0x4C2EF800, 0xF000F000, 0x242EF800},
};

uint32 wheel_faces_draw(FRAME_BUFFERS *frame, uint32 detail)
{
    static const uint8 offsets[] = {0, 31, 54, 69, 80, 81};
    if (detail >= 5)
        game_failure("wheel detail", detail);
    const uint32(*words)[8] = wheel_faces + offsets[detail];
    uint32 count = offsets[detail + 1] - offsets[detail];
    uint8 *packet, *ordering;
    uint32 result;
    uint32 shift;
    sint32 winding;
    ordering = geometry_workspace.draw_ordering;
    shift = geometry_workspace.depth_shift;
    winding = geometry_workspace.winding;
    packet = frame->cursor;
    do
    {
        uint32 fourth, flags, sum, first_area, second_area;
        uint8 *link;
        sint32 depth;
        xport_gte_write_data(0, (*words)[2]);
        xport_gte_write_data(1, (*words)[3]);
        xport_gte_write_data(2, (*words)[4]);
        xport_gte_write_data(3, (*words)[5]);
        xport_gte_write_data(4, (*words)[0]);
        xport_gte_write_data(5, (*words)[1]);
        packet[12] = (uint8)((*words)[1] >> 16);
        packet[13] = (uint8)((*words)[1] >> 24);
        packet[20] = (uint8)((*words)[3] >> 16);
        packet[21] = (uint8)((*words)[3] >> 24);
        xport_gte_execute(0x280030);
        fourth = (*words)[7];
        flags = vehicle_flags_get(0x8006D55C);
        ((uint32 *)packet)[4] = xport_gte_read_data(12);
        sum = xport_gte_read_data(17);
        sum += xport_gte_read_data(18);
        sum += xport_gte_read_data(19);
        packet[36] = (uint8)((*words)[5] >> 16);
        packet[37] = (uint8)((*words)[5] >> 24);
        packet[28] = (uint8)(fourth >> 16);
        packet[29] = (uint8)(fourth >> 24);
        xport_gte_execute(0x1400006);
        xport_gte_write_data(0, (*words)[6]);
        xport_gte_write_data(1, fourth);
        first_area = xport_gte_read_data(24);
        {
            uint32 clut = geometry_workspace.wheel_clut, page = geometry_workspace.wheel_page;
            xport_gte_execute(0x180001);
            ((uint32 *)packet)[1] = 0x2D000000;
            ((uint32 *)packet)[0] = 0x09000000;
            ((uint16 *)packet)[7] = (uint16)clut;
            ((uint16 *)packet)[11] = (uint16)page;
        }
        if (!winding)
            first_area = 0 - first_area;
        flags |= vehicle_flags_get(0x8006D5E0);
        sum += xport_gte_read_data(19);
        --count;
        xport_gte_execute(0x1400006);
        result = flags;
        if ((sint32)flags >= 0)
        {
            depth = vehicle_asr(sum << (shift & 31), 15);
            if (depth > 4095)
                depth = 4095;
            link = ordering + depth * 4;
            second_area = xport_gte_read_data(24);
            ((uint32 *)packet)[8] = xport_gte_read_data(12);
            if (winding)
                second_area = 0 - second_area;
            result = first_area & second_area;
            ((uint32 *)packet)[2] = xport_gte_read_data(13);
            if ((sint32)result >= 0)
            {
                ((uint32 *)packet)[6] = xport_gte_read_data(14);
                result = gpu_packet_link((uintptr)packet) << 8;
                AddPrim(link, packet);
                packet += 40u;
            }
        }
        ++words;
    } while (count);
    frame->cursor = packet;
    return result;
}

static sint32 vehicle_fallback_area(void)
{
    sint32 cx = geometry_workspace.eye.v[0], cy = geometry_workspace.eye.v[1], cz = geometry_workspace.eye.v[2];
    uint32 x, y, z, a, b, c, restore0, restore2, restore4;
    gte_ctc2(geometry_workspace.clip[1].position.v[0] - cx, 0);
    gte_ctc2(geometry_workspace.clip[1].position.v[1] - cy, 2);
    gte_ctc2(geometry_workspace.clip[1].position.v[2] - cz, 4);
    xport_gte_write_data(9, geometry_workspace.clip[2].position.v[0] - cx);
    xport_gte_write_data(10, geometry_workspace.clip[2].position.v[1] - cy);
    xport_gte_write_data(11, geometry_workspace.clip[2].position.v[2] - cz);
    a = geometry_workspace.clip[0].position.v[0] - cx;
    b = geometry_workspace.clip[0].position.v[1] - cy;
    xport_gte_execute(0x170000C);
    c = geometry_workspace.clip[0].position.v[2] - cz;
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    xport_gte_write_data(9, a);
    xport_gte_write_data(10, b);
    xport_gte_write_data(11, c);
    gte_ctc2(x & 4095 | (y & 4095) << 16, 16);
    a = vehicle_asr(x, 12);
    b = vehicle_asr(y, 12);
    gte_ctc2(z & 4095 | (a & 4095) << 16, 17);
    c = vehicle_asr(z, 12);
    a = vehicle_asr(a, 12);
    gte_ctc2(b & 4095 | (c & 4095) << 16, 18);
    b = vehicle_asr(b, 12);
    c = vehicle_asr(c, 12);
    gte_ctc2(a & 65535 | b << 16, 19);
    gte_ctc2(c, 20);
    restore0 = geometry_workspace.transform.word[0];
    restore2 = geometry_workspace.transform.word[2];
    xport_gte_execute(0x45E012);
    restore4 = geometry_workspace.transform.word[4];
    gte_ctc2(restore0, 0);
    gte_ctc2(restore2, 2);
    gte_ctc2(restore4, 4);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    return z + vehicle_asr(y + vehicle_asr(x, 12), 12);
}

static uint8 *vehicle_depth_link(uint8 *ordering, uint32 depth, uint32 shift)
{
    sint32 index = vehicle_asr(depth << (shift & 31), 13);
    if (index > 4095)
        index = 4095;
    return ordering + index * 4;
}

static sint32 vehicle_max(sint32 a, sint32 b)
{
    return a < b ? b : a;
}

static sint32 vehicle_span(uint32 count, uint32 flags)
{
    uint32 i;
    sint32 minimum = geometry_workspace.clip[0].x, maximum = minimum, value;
    for (i = 1; i < count; ++i)
    {
        value = geometry_workspace.clip[i].x;
        if (value < minimum)
            minimum = value;
        if (value > maximum)
            maximum = value;
    }
    if (maximum <= 0 || minimum >= geometry_workspace.view.width)
        return 0;
    flags |= (uint32)(1023 - (maximum - minimum));
    minimum = maximum = geometry_workspace.clip[0].y;
    for (i = 1; i < count; ++i)
    {
        value = geometry_workspace.clip[i].y;
        if (value < minimum)
            minimum = value;
        if (value > maximum)
            maximum = value;
    }
    if (maximum <= 0 || minimum >= geometry_workspace.view.height)
        return 0;
    flags |= (uint32)(511 - (maximum - minimum));
    return (sint32)flags < 0 ? -1 : 1;
}

static uint8 *vehicle_clip(uint8 *packet, uint8 *link, uint32 count, uint32 color)
{
    geometry_workspace.chain.ordering = link;
    geometry_workspace.chain.first = packet;
    geometry_workspace.chain.clip_count = (sint16)count;
    geometry_workspace.chain.color = color;
    polygon_clip_flat();
    return geometry_workspace.chain.cursor;
}

/* GTMAIN.EXE 8006D688 */
void model_shadow_draw(const CAR_SHADOW *shadow)
{
    uint32 x = geometry_workspace.object.position[0], cx = geometry_workspace.view.position[0];
    uint32 y = geometry_workspace.object.position[1], z = geometry_workspace.object.position[2];
    uint32 cy = geometry_workspace.view.position[1], cz = geometry_workspace.view.position[2], bounds, kind;
    uint8 *packet;
    sint32 exponent, difference, shift;
    x -= cx;
    y -= cy;
    z -= cz;
    exponent = 31 - (sint32)vehicle_lz(vehicle_abs(x) | vehicle_abs(y) | vehicle_abs(z), 0x8006D72C);
    if (exponent < shadow->exponent)
        exponent = shadow->exponent;
    difference = exponent - shadow->exponent;
    shift = exponent - 12;
    if (shift < 0)
        shift = 0;
    geometry_workspace.depth_shift = shift;
    geometry_workspace.model_shift = difference;
    geometry_workspace.translation.v[0] = (sint16)vehicle_asr(x, shift);
    geometry_workspace.translation.v[1] = (sint16)vehicle_asr(y, shift);
    geometry_workspace.translation.v[2] = (sint16)vehicle_asr(z, shift);
    vehicle_translation();
    matrix_multiply(&geometry_workspace.transform, &geometry_workspace.view.inverse, &geometry_workspace.object.rotation);
    matrix_scale_gte(&geometry_workspace.transform, &geometry_workspace.transform, 4096);
    matrix_shift(&geometry_workspace.transform, &geometry_workspace.transform, difference);
    model_matrix_bind(&geometry_workspace.transform);
    lighting_bind();
    bounds = model_box_classify(shadow->lower, shadow->upper);
    if (bounds & 31)
        return;
    ROTATION inverse;
    matrix_transpose(&inverse, &geometry_workspace.object.rotation);
    matrix_scale_gte(&inverse, &inverse, (uint16)-4096);
    matrix_rotate_short(&geometry_workspace.eye, &inverse, &geometry_workspace.translation);
    rotation_load(&geometry_workspace.transform, 0);
    packet = race_frame.cursor;
    geometry_workspace.draw_cursor = packet;
    for (kind = 0; kind < 2; ++kind)
    {
        uint32 count = shadow->count[kind];
        const MODEL_VECTOR *face = shadow->faces[kind];
        uint8 *cached_ordering = NULL;
        uint32 cached_shift = 0;
        if (count && !kind)
        {
            if (!(bounds >> 16 & 63))
                cached_ordering = geometry_workspace.draw_ordering;
            cached_shift = geometry_workspace.depth_shift;
        }
        while (count)
        {
            uint8 *link, *ordering;
            uint32 flags = 0;
            uint32 first_area;
            sint32 area;
            sint32 threshold;
            uint32 clipped = bounds >> 16 & 63;
            sint32 depth, span;
            xport_gte_write_data(0, face[kind ? 1 : 2].xy);
            xport_gte_write_data(1, face[kind ? 1 : 2].z);
            xport_gte_write_data(2, face[kind ? 2 : 1].xy);
            xport_gte_write_data(3, face[kind ? 2 : 1].z);
            xport_gte_write_data(4, face[0].xy);
            xport_gte_write_data(5, face[0].z);
            ((uint32 *)packet)[0] = kind ? 0x05000000 : 0x04000000;
            xport_gte_execute(0x280030);
            --count;
            if (clipped)
                flags = vehicle_flags_get(kind ? 0x8006DF1C : 0x8006DC00);
            if (kind)
            {
                ((uint32 *)packet)[3] = xport_gte_read_data(12);
                if (clipped)
                {
                    geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                    clip_position_save(1, 0);
                }
            }
            depth = xport_gte_read_data(17);
            ordering = !kind && !clipped ? cached_ordering : geometry_workspace.draw_ordering;
            threshold = clipped ? (uint16)geometry_workspace.view.near_z : 0;
            xport_gte_execute(0x1400006);
            if (kind)
            {
                xport_gte_write_data(0, face[3].xy);
                xport_gte_write_data(1, face[3].z);
            }
            first_area = xport_gte_read_data(24);
            if (!kind && !clipped)
            {
                ((uint32 *)packet)[1] = 0x20000000;
                if ((sint32)first_area < 0)
                    goto vehicle_next;
            }
            depth = vehicle_max(depth, xport_gte_read_data(18));
            depth = vehicle_max(depth, xport_gte_read_data(19));
            if (kind)
            {
                xport_gte_execute(0x180001);
                ((uint32 *)packet)[1] = 0x28000000;
                first_area = 0 - first_area;
                if (clipped)
                    flags |= vehicle_flags_get(0x8006DFAC);
                depth = vehicle_max(depth, xport_gte_read_data(19));
                xport_gte_execute(0x1400006);
                area = first_area & xport_gte_read_data(24);
            }
            else
            {
                area = first_area;
                if (clipped)
                {
                    ((uint32 *)packet)[4] = xport_gte_read_data(12);
                    ((uint32 *)packet)[3] = xport_gte_read_data(13);
                }
            }
            if (clipped && depth < threshold)
                goto vehicle_next;
            link = vehicle_depth_link(ordering, depth, kind ? geometry_workspace.depth_shift : cached_shift);
            if (!clipped)
            {
                if (kind)
                {
                    ((uint32 *)packet)[5] = xport_gte_read_data(12);
                    ((uint32 *)packet)[2] = xport_gte_read_data(13);
                }
                if (area >= 0)
                {
                    if (kind)
                        ((uint32 *)packet)[4] = xport_gte_read_data(14);
                    else
                    {
                        ((uint32 *)packet)[4] = xport_gte_read_data(12);
                        ((uint32 *)packet)[3] = xport_gte_read_data(13);
                        ((uint32 *)packet)[2] = xport_gte_read_data(14);
                    }
                    AddPrim(link, packet);
                    packet += kind ? 24 : 20u;
                }
                goto vehicle_next;
            }
            if ((sint32)flags < 0)
            {
                clip_position_save(kind ? 3 : 2, 0);
                clip_position_save(kind ? 2 : 1, 2);
                clip_position_save(0, 4);
                area = vehicle_fallback_area();
            }
            if (kind)
                geometry_workspace.clip[2].screen = xport_gte_read_data(12);
            else
                ((uint32 *)packet)[2] = xport_gte_read_data(14);
            if (area < 0)
                goto vehicle_next;
            if (kind)
            {
                geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                geometry_workspace.clip[3].screen = xport_gte_read_data(14);
            }
            else
            {
                geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                geometry_workspace.clip[1].screen = xport_gte_read_data(13);
                geometry_workspace.clip[0].screen = xport_gte_read_data(14);
            }
            span = vehicle_span(kind ? 4 : 3, flags);
            if (!span)
                goto vehicle_next;
            if (!kind)
                ((uint32 *)packet)[1] = 0x20000000;
            if (span > 0)
            {
                AddPrim(link, packet);
                if (kind)
                {
                    ((uint32 *)packet)[5] = xport_gte_read_data(12);
                    ((uint32 *)packet)[2] = xport_gte_read_data(13);
                    ((uint32 *)packet)[4] = xport_gte_read_data(14);
                }
                packet += kind ? 24 : 20u;
            }
            else
            {
                clip_position_save(kind ? 3 : 2, 0);
                clip_position_save(kind ? 2 : 1, 2);
                clip_position_save(0, 4);
                packet = vehicle_clip(packet, link, kind ? 4 : 3, kind ? 0x28000000 : 0x20000000);
            }
        vehicle_next:
            face += 3 + kind;
        }
        geometry_workspace.draw_cursor = packet;
    }
    race_frame.cursor = geometry_workspace.draw_cursor;
}
