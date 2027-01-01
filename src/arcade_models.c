#include "arcade_models.h"
#include "arcade_display.h"
#include "game_services.h"
#include "game_state.h"
#include "psx_gte.h"

sint32 arcade_projection_horizontal(SCENE_VIEW *context)
{
    sint16 vector[2];
    sint32 left = context->left, right = context->right;
    sint32 center = context->center_x, margin = context->margin_x;
    sint32 depth = context->distance;
    FUNCTION_MARKER(0x80038DD8, "GTOS.EXE");
    right = right - center + margin;
    vector[0] = left - center - margin;
    vector[1] = depth;
    arcade_vector_normalize(vector, vector);
    context->horizontal.v[1] = 0;
    context->horizontal.v[0] = vector[1];
    context->horizontal.v[2] = -vector[0];
    vector[0] = right;
    vector[1] = depth;
    arcade_vector_normalize(vector, vector);
    context->horizontal.v[4] = 0;
    context->horizontal.v[6] = 0;
    context->horizontal.v[7] = 0;
    context->horizontal.v[8] = 4096;
    context->horizontal.v[3] = -vector[1];
    context->horizontal.v[5] = vector[0];
    return 4096;
}

sint32 arcade_projection_vertical(SCENE_VIEW *context)
{
    sint16 vector[2];
    sint32 top = context->top, bottom = context->bottom;
    sint32 center = context->center_y, margin = context->margin_y;
    sint32 depth = context->distance;
    FUNCTION_MARKER(0x80038E9C, "GTOS.EXE");
    bottom = bottom - center + margin;
    vector[0] = top - center - margin;
    vector[1] = depth;
    arcade_vector_normalize(vector, vector);
    context->vertical.v[0] = 0;
    context->vertical.v[1] = vector[1];
    context->vertical.v[2] = -vector[0];
    vector[0] = bottom;
    vector[1] = depth;
    arcade_vector_normalize(vector, vector);
    context->vertical.v[3] = 0;
    context->vertical.v[6] = 0;
    context->vertical.v[7] = 0;
    context->vertical.v[8] = -4096;
    context->vertical.v[4] = -vector[1];
    context->vertical.v[5] = vector[0];
    return -4096;
}

uint32 arcade_projection_scale(SCENE_VIEW *context)
{
    uint32 right = (uint16)context->right, left = (uint16)context->left;
    uint32 bottom = (uint16)context->bottom, top = (uint16)context->top;
    sint32 numerator, divisor, quotient, depth;
    uint32 result;
    FUNCTION_MARKER(0x80031524, "GTOS.EXE");
    context->width = right - left;
    context->height = bottom - top;
    arcade_projection_horizontal(context);
    arcade_projection_vertical(context);
    divisor = context->width;
    numerator = (uint32)context->distance << 13;
    if (!divisor)
        arithmetic_failure(7);
    if (divisor == -1 && (uint32)numerator == 0x80000000)
        arithmetic_failure(6);
    quotient = numerator / divisor;
    depth = (uint16)context->distance;
    context->far_z = 32767;
    context->near_z = ((sint16)depth >> 1) + 1;
    context->scale = quotient;
    context->scale_squared = (uint32)((uint64)((sint64)quotient * quotient) >> 12);
    xport_gte_write_data(30, quotient);
    result = 31 - xport_gte_read_data(31);
    context->scale_exponent = result;
    return result;
}

uint32 arcade_projection_prepare(SCENE_VIEW *context)
{
    FUNCTION_MARKER(0x8002CE3C, "GTOS.EXE");
    arcade_projection_scale(context);
    return view_rectangle_prepare(context);
}

sint32 arcade_wheel_matrix_scale(sint32 scale)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x800381D8, "GTOS.EXE");
    x = geometry_workspace.wheel_rotation.v[2];
    y = geometry_workspace.wheel_rotation.v[5];
    z = geometry_workspace.wheel_rotation.v[8];
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x198003D);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    geometry_workspace.wheel_rotation.v[5] = (sint16)y;
    geometry_workspace.wheel_rotation.v[2] = (sint16)x;
    geometry_workspace.wheel_rotation.v[8] = (sint16)z;
    return matrix_multiply(&geometry_workspace.wheel_rotation, &geometry_workspace.object.rotation, &geometry_workspace.wheel_rotation);
}

uint32 arcade_wheel_position_set(sint32 x, sint32 y, sint32 z)
{
    uint32 base_y, base_z, result;
    FUNCTION_MARKER(0x80038244, "GTOS.EXE");
    geometry_workspace.wheel_position[1] = (uint32)y << 4;
    geometry_workspace.wheel_position[0] = (uint32)x << 4;
    geometry_workspace.wheel_position[2] = (uint32)z << 4;
    model_rotate_vector(geometry_workspace.wheel_position, &geometry_workspace.object.rotation, geometry_workspace.wheel_position);
    base_z = geometry_workspace.object.position[2];
    geometry_workspace.wheel_position[0] = geometry_workspace.object.position[0] + geometry_workspace.wheel_position[0];
    base_y = geometry_workspace.object.position[1];
    geometry_workspace.wheel_position[2] = base_z + geometry_workspace.wheel_position[2];
    result = base_y + geometry_workspace.wheel_position[1];
    geometry_workspace.wheel_position[1] = result;
    return result;
}

uint32 arcade_scene_model_draw(uint8 *ordering, sint32 x, sint32 y, uint32 camera_yaw, uint32 camera_pitch, uint32 camera_roll, uint32 object_yaw, uint32 object_pitch, uint32 object_roll, uint32 translation_x, uint32 translation_y, uint32 translation_z, uint32 offset_y, const CAR_GEOMETRY *mesh, uint32 page_first, uint32 clut_first, uint32 page_second, uint32 clut_second, uint32 projection, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x80029500, "GTOS.EXE");
    SCENE_VIEW view = {.right = 320, .bottom = 240, .center_x = x, .center_y = y, .margin_x = 64, .margin_y = 64, .distance = projection};
    arcade_projection_prepare(&view);
    arcade_projection_prepare(&view);
    preview_camera_set(&view, camera_pitch, camera_yaw, camera_roll);
    render_view_copy(&view);
    render_fog_set(0, 256, 0);
    view_projection_bind(&view);
    geometry_workspace.reflection_mask = 0x10000000;
    geometry_workspace.reflection_shift = (sint16)6;
    geometry_workspace.palette_bias = clut_first << 16;
    geometry_workspace.reflection_texture = clut_second & 0xFFFF | (page_second | 0x20) << 16;
    geometry_workspace.attenuation = (sint16)0;
    geometry_workspace.reflection_x = (sint16)width;
    geometry_workspace.reflection_y = (sint16)height;
    preview_object_set(object_pitch, object_yaw, object_roll, translation_x, translation_y, translation_z, offset_y);
    geometry_workspace.winding = (sint16)0;
    geometry_workspace.draw_ordering = ordering;
    return arcade_model_transform(mesh, 1);
}

static void arcade_shadow_vertices_save(uint32 quad)
{
    clip_position_save(quad ? 3 : 2, 0);
    clip_position_save(quad ? 2 : 1, 2);
    clip_position_save(0, 4);
}

static sint32 arcade_shadow_area_fallback(void)
{
    sint32 cx, cy, cz, vx, vy, vz, wx, wy, wz;
    uint32 x, y, z, a, b, c, restore0, restore2, restore4;
    cx = geometry_workspace.eye.v[0];
    cy = geometry_workspace.eye.v[1];
    cz = geometry_workspace.eye.v[2];
    vy = geometry_workspace.clip[1].position.v[1];
    gte_ctc2(geometry_workspace.clip[1].position.v[0] - cx, 0);
    vz = geometry_workspace.clip[1].position.v[2];
    gte_ctc2(vy - cy, 2);
    wx = geometry_workspace.clip[2].position.v[0];
    gte_ctc2(vz - cz, 4);
    wy = geometry_workspace.clip[2].position.v[1];
    xport_gte_write_data(9, wx - cx);
    wz = geometry_workspace.clip[2].position.v[2];
    xport_gte_write_data(10, wy - cy);
    xport_gte_write_data(11, wz - cz);
    vx = geometry_workspace.clip[0].position.v[0];
    vy = geometry_workspace.clip[0].position.v[1];
    xport_gte_execute(0x170000C);
    vz = geometry_workspace.clip[0].position.v[2];
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    xport_gte_write_data(9, vx - cx);
    xport_gte_write_data(10, vy - cy);
    xport_gte_write_data(11, vz - cz);
    gte_ctc2(x & 4095 | (y & 4095) << 16, 16);
    a = (sint32)x >> 12;
    b = (sint32)y >> 12;
    gte_ctc2(z & 4095 | (a & 4095) << 16, 17);
    c = (sint32)z >> 12;
    gte_ctc2(b & 4095 | (c & 4095) << 16, 18);
    a = (sint32)a >> 12;
    b = (sint32)b >> 12;
    c = (sint32)c >> 12;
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
    return xport_gte_read_data(27) + ((sint32)(y + ((sint32)x >> 12)) >> 12);
}

static sint32 arcade_shadow_screen_span(uint32 quad, uint32 *flags)
{
    sint32 first, second, third, fourth, minimum, maximum;
    first = geometry_workspace.clip[0].x;
    second = geometry_workspace.clip[1].x;
    if (!quad)
        third = geometry_workspace.clip[2].x;
    minimum = first < second ? first : second;
    maximum = first < second ? second : first;
    if (quad)
        third = geometry_workspace.clip[2].x;
    if (third < minimum)
        minimum = third;
    if (maximum < third)
        maximum = third;
    if (quad)
    {
        fourth = geometry_workspace.clip[3].x;
        if (fourth < minimum)
            minimum = fourth;
        if (maximum < fourth)
            maximum = fourth;
    }
    if (maximum <= 0 || minimum >= geometry_workspace.view.width)
        return 0;
    *flags |= 1023 - (maximum - minimum);
    first = geometry_workspace.clip[0].y;
    second = geometry_workspace.clip[1].y;
    if (!quad)
        third = geometry_workspace.clip[2].y;
    minimum = first < second ? first : second;
    maximum = first < second ? second : first;
    if (quad)
        third = geometry_workspace.clip[2].y;
    if (third < minimum)
        minimum = third;
    if (maximum < third)
        maximum = third;
    if (quad)
    {
        fourth = geometry_workspace.clip[3].y;
        if (fourth < minimum)
            minimum = fourth;
        if (maximum < fourth)
            maximum = fourth;
    }
    if (maximum <= 0 || minimum >= geometry_workspace.view.height)
        return 0;
    *flags |= 511 - (maximum - minimum);
    return 1;
}

void arcade_shadow_draw(const CAR_SHADOW *shadow)
{
    uint32 x, y, z, a, b;
    uint8 *packet, *ordering, *link;
    uint32 bounds, count, shift, flags;
    uint32 area;
    uint32 first_area;
    sint32 near_depth;
    uint32 kind;
    uint32 quad;
    uint32 clipped;
    sint32 exponent, difference, delta_shift, depth, z1, z2;
    FUNCTION_MARKER(0x8002D91C, "GTOS.EXE");
    x = geometry_workspace.object.position[0];
    y = geometry_workspace.object.position[1];
    z = geometry_workspace.object.position[2];
    x -= geometry_workspace.view.position[0];
    y -= geometry_workspace.view.position[1];
    z -= geometry_workspace.view.position[2];
    xport_gte_write_data(30, ((sint32)x < 0 ? 0 - x : x) | ((sint32)y < 0 ? 0 - y : y) | ((sint32)z < 0 ? 0 - z : z));
    exponent = 31 - xport_gte_read_data(31);
    if (exponent < shadow->exponent)
        exponent = shadow->exponent;
    difference = exponent - shadow->exponent;
    delta_shift = exponent - 12;
    if (delta_shift < 0)
        delta_shift = 0;
    x = (sint32)x >> (delta_shift & 31);
    y = (sint32)y >> (delta_shift & 31);
    z = (sint32)z >> (delta_shift & 31);
    geometry_workspace.depth_shift = delta_shift;
    geometry_workspace.model_shift = difference;
    geometry_workspace.translation.v[0] = (sint16)x;
    geometry_workspace.translation.v[1] = (sint16)y;
    geometry_workspace.translation.v[2] = (sint16)z;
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
    b = geometry_workspace.transform.word[1];
    gte_ctc2(geometry_workspace.transform.word[0], 0);
    a = geometry_workspace.transform.word[2];
    gte_ctc2(b, 1);
    b = geometry_workspace.transform.word[3];
    gte_ctc2(a, 2);
    a = geometry_workspace.transform.word[4];
    gte_ctc2(b, 3);
    gte_ctc2(a, 4);
    packet = arcade_frame.cursor;
    geometry_workspace.draw_cursor = packet;
    clipped = bounds >> 16 & 63;
    for (kind = 0; kind < 2; ++kind)
    {
        quad = kind != 0;
        const MODEL_VECTOR *face = shadow->faces[kind];
        count = shadow->count[kind];
        if (quad || clipped)
            packet = geometry_workspace.draw_cursor;
        if (!count)
            continue;
        if (!quad)
        {
            shift = geometry_workspace.depth_shift;
        }
        do
        {
            xport_gte_write_data(0, face[kind ? 1 : 2].xy);
            xport_gte_write_data(1, face[kind ? 1 : 2].z);
            xport_gte_write_data(2, face[kind ? 2 : 1].xy);
            xport_gte_write_data(3, face[kind ? 2 : 1].z);
            xport_gte_write_data(4, face[0].xy);
            xport_gte_write_data(5, face[0].z);
            if (!clipped)
                --count;
            ((uint32 *)packet)[0] = quad ? 0x05000000 : 0x04000000;
            xport_gte_execute(0x280030);
            if (clipped)
                --count;
            if (!quad && !clipped)
            {
                xport_gte_execute(0x1400006);
                area = xport_gte_read_data(24);
                depth = xport_gte_read_data(17);
                ((uint32 *)packet)[1] = 0x20000000;
                if ((sint32)area < 0)
                    goto arcade_shadow_next;
                z1 = xport_gte_read_data(18);
                z2 = xport_gte_read_data(19);
                ((uint32 *)packet)[4] = xport_gte_read_data(12);
                if (depth < z1)
                    depth = z1;
                ((uint32 *)packet)[3] = xport_gte_read_data(13);
                if (depth < z2)
                    depth = z2;
                ((uint32 *)packet)[2] = xport_gte_read_data(14);
            }
            else if (!quad)
            {
                flags = xport_gte_read_control(31);
                depth = xport_gte_read_data(17);
                near_depth = geometry_workspace.view.near_z;
                xport_gte_execute(0x1400006);
                area = xport_gte_read_data(24);
                z1 = xport_gte_read_data(18);
                z2 = xport_gte_read_data(19);
                ((uint32 *)packet)[4] = xport_gte_read_data(12);
                if (depth < z1)
                    depth = z1;
                ((uint32 *)packet)[3] = xport_gte_read_data(13);
                if (depth < z2)
                    depth = z2;
                if (depth < near_depth)
                    goto arcade_shadow_next;
            }
            else
            {
                if (clipped)
                    flags = xport_gte_read_control(31);
                if (clipped)
                {
                    ((uint32 *)packet)[3] = xport_gte_read_data(12);
                    geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                    geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                    near_depth = geometry_workspace.view.near_z;
                }
                xport_gte_execute(0x1400006);
                xport_gte_write_data(0, face[3].xy);
                xport_gte_write_data(1, face[3].z);
                first_area = xport_gte_read_data(24);
                if (!clipped)
                    ((uint32 *)packet)[3] = xport_gte_read_data(12);
                depth = xport_gte_read_data(17);
                z1 = xport_gte_read_data(18);
                z2 = xport_gte_read_data(19);
                if (clipped)
                    shift = geometry_workspace.depth_shift;
                xport_gte_execute(0x180001);
                if (depth < z1)
                    depth = z1;
                ((uint32 *)packet)[1] = 0x28000000;
                if (depth < z2)
                    depth = z2;
                if (clipped)
                    flags |= xport_gte_read_control(31);
                z1 = xport_gte_read_data(19);
                if (!clipped)
                    shift = geometry_workspace.depth_shift;
                xport_gte_execute(0x1400006);
                if (depth < z1)
                    depth = z1;
                if (clipped && depth < near_depth)
                    goto arcade_shadow_next;
                area = 0 - first_area;
            }
            depth = (sint32)((uint32)depth << (shift & 31)) >> 13;
            ordering = geometry_workspace.draw_ordering;
            link = ordering + (depth >= 4096 ? 16380 : depth * 4);
            if (quad)
                area &= xport_gte_read_data(24);
            if (!clipped)
            {
                if (quad)
                {
                    ((uint32 *)packet)[5] = xport_gte_read_data(12);
                    ((uint32 *)packet)[2] = xport_gte_read_data(13);
                    if ((sint32)area < 0)
                        goto arcade_shadow_next;
                    ((uint32 *)packet)[4] = xport_gte_read_data(14);
                }
                AddPrim(link, packet);
                packet += quad ? 24 : 20;
                goto arcade_shadow_next;
            }
            if ((sint32)flags < 0)
            {
                arcade_shadow_vertices_save(quad);
                area = arcade_shadow_area_fallback();
            }
            if (quad)
                geometry_workspace.clip[2].screen = xport_gte_read_data(12);
            else
                ((uint32 *)packet)[2] = xport_gte_read_data(14);
            if ((sint32)area < 0)
                goto arcade_shadow_next;
            if (quad)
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
            if (!arcade_shadow_screen_span(quad, &flags))
                goto arcade_shadow_next;
            if (!quad)
                ((uint32 *)packet)[1] = 0x20000000;
            if ((sint32)flags >= 0)
            {
                AddPrim(link, packet);
                if (quad)
                {
                    ((uint32 *)packet)[5] = xport_gte_read_data(12);
                    ((uint32 *)packet)[2] = xport_gte_read_data(13);
                    ((uint32 *)packet)[4] = xport_gte_read_data(14);
                }
                packet += quad ? 24 : 20;
            }
            else
            {
                arcade_shadow_vertices_save(quad);
                if (quad)
                    geometry_workspace.chain.clip_count = (sint16)4;
                geometry_workspace.chain.ordering = link;
                geometry_workspace.chain.first = packet;
                if (!quad)
                    geometry_workspace.chain.clip_count = (sint16)3;
                geometry_workspace.chain.color = quad ? 0x28000000 : 0x20000000;
                polygon_clip_flat();
                packet = geometry_workspace.chain.cursor;
            }
        arcade_shadow_next:
            face += 3 + kind;
        } while (count);
        geometry_workspace.draw_cursor = packet;
    }
    arcade_frame.cursor = geometry_workspace.draw_cursor;
}
