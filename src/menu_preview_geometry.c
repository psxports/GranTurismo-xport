#include <string.h>
#include <stdlib.h>

#include "game_state.h"
#include "hd.h"
#include "menu_models.h"
#include "menu_resources.h"
#include "game_runtime.h"
#include "game_services.h"
#include "psx_gte.h"

void model_record_indices(uint32 count)
{
    FUNCTION_MARKER(0x80036ADC, "GTMENU.EXE");
    if (!count || count > 16)
        game_failure("preview palette count", count);
    model_resource_tables_bind(count);
}

void model_groups_load(const char *path, const ARCHIVE_TABLE *table, uint32 model, uint32 count)
{
    FUNCTION_MARKER(0x80032A24, "GTMENU.EXE");
    model_record_indices(count);
    uint32 section = model * 2;
    uint32 size = archive_section(table, section).size;
    uint8 *data = malloc(size);
    if (!data)
        game_failure("preview texture allocation", size);
    menu_model_section_load(path, table, section, data, size);
    CAR_TEXTURE image = car_texture_view(data, size);
    texture_page_upload(&image, menu_preview.pages[0]);
    for (uint32 i = 0; i < count; ++i)
    {
        texture_palette_upload(&image, menu_preview.cluts[i], i);
    }
    free(data);
    menu_preview.geometry = &car_models[0];
    menu_model_section_load(path, table, section + 1, (uint8 *)car_models[0].file, sizeof(car_models[0].file));
    model_bundle_relocate(&car_models[0], archive_section(table, section + 1).size, menu_preview.pages[0]);
}

uint32 ordering_slot_clear(uint32 slot)
{
    FUNCTION_MARKER(0x800369F0, "GTMENU.EXE");
    return ordering_clear(&menu_frame.ordering, slot, 0x800369F0);
}

uint32 display_buffers_clear(sint32 mode)
{
    FUNCTION_MARKER(0x800327DC, "GTMENU.EXE");
    switch (mode)
    {
        case 0:
            return ordering_slot_clear(menu_frame.display);
        case 1:
            return ordering_slot_clear(menu_frame.draw);
        case 2:
            ordering_slot_clear(0);
            ordering_slot_clear(1);
            return 0;
        default:
            return mode < 2 ? 1 : 2;
    }
}

sint32 menu_car_count_get(void)
{
    FUNCTION_MARKER(0x80036880, "GTMENU.EXE");
    return system_catalog.model_count;
}

const char *menu_car_name_get(uint32 index)
{
    FUNCTION_MARKER(0x80036890, "GTMENU.EXE");
    return race_car_name_get(index);
}

sint32 menu_model_range_index(const CAR_GEOMETRY *bundle, const uint32 vector[3], sint32 extent)
{
    sint32 denominator, quotient, distance;
    uint32 x;
    uint32 y;
    sint32 z;
    uint32 index;
    sint32 sum;
    FUNCTION_MARKER(0x80037438, "GTMENU.EXE");
    denominator = extent >> 4;
    quotient = denominator ? 0x01000000 / denominator : -1;
    y = vector[1];
    z = vector[2];
    xport_gte_write_data(9, (sint32)vector[0] >> 14);
    xport_gte_write_data(10, (sint32)y >> 14);
    xport_gte_write_data(11, z >> 14);
    xport_gte_execute(0xA00428);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    sum = x + y + xport_gte_read_data(27);
    distance = ((sint64)sum * quotient) >> 12;
    for (index = 0; index < 3; ++index)
    {
        if (distance < ((sint32)bundle->distance[index]))
            return index;
    }
    return -1;
}

sint32 preview_geometry_transform(const CAR_GEOMETRY *bundle, uint32 mode)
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
    uint32 selected, bits, a, b, rgb;
    sint32 exponent, order, difference, shift, denominator, numerator, ratio, factor, intensity;
    FUNCTION_MARKER(0x80033298, "GTMENU.EXE");
    x = geometry_workspace.object.position[0];
    y = geometry_workspace.object.position[1];
    z = geometry_workspace.object.position[2];
    x -= geometry_workspace.view.position[0];
    y -= geometry_workspace.view.position[1];
    z -= geometry_workspace.view.position[2];
    ax = (sint32)x < 0 ? 0 - x : x;
    ay = (sint32)y < 0 ? 0 - y : y;
    az = (sint32)z < 0 ? 0 - z : z;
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
    selected = menu_model_range_index(bundle, position, extent);
    if (selected == 0xFFFFFFFF)
        return -1;
    if (mode)
        selected = 2 * (mode != 1);
    const CAR_MESH *model = &bundle->levels[selected];
    xport_gte_write_data(30, ((sint32)x < 0 ? 0 - x : x) | ((sint32)y < 0 ? 0 - y : y) | ((sint32)z < 0 ? 0 - z : z));
    exponent = 31 - xport_gte_read_data(31);
    order = model->exponent + 1;
    if (exponent < order)
        exponent = order;
    difference = exponent - order;
    shift = exponent - 13;
    if (shift < 0)
        shift = 0;
    x = (sint32)x >> (shift & 31);
    y = (sint32)y >> (shift & 31);
    z = (sint32)z >> (shift & 31);
    geometry_workspace.depth_shift = shift;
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
        denominator = ((sint64)(extent >> 8) * 2560) >> 8;
        numerator = (uint32)(distance >> 8) << 12;
        if (!denominator)
            arithmetic_failure(7);
        if (denominator == -1 && numerator == -2147483647 - 1)
            arithmetic_failure(6);
        ratio = numerator / denominator;
        factor = 4096 - geometry_workspace.attenuation;
        if (factor < 0)
            factor = 0;
        intensity = (sint32)((uint32)ratio * 80) >> 12;
        intensity = (uint32)(80 - intensity) * (uint32)factor;
        intensity >>= 12;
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
        b = geometry_workspace.reflection_y;
        gte_ctc2(geometry_workspace.reflection_x, 13);
        gte_ctc2(b, 14);
        b = geometry_workspace.reflection.word[1];
        gte_ctc2(geometry_workspace.reflection.word[0], 8);
        a = geometry_workspace.reflection.word[2];
        gte_ctc2(b, 9);
        b = geometry_workspace.reflection.word[3];
        gte_ctc2(a, 10);
        a = geometry_workspace.reflection.word[4];
        gte_ctc2(b, 11);
        gte_ctc2(a, 12);
    }
    if (preview)
    {
        hd_preview_light();
        return selected;
    }
    b = geometry_workspace.transform.word[1];
    gte_ctc2(geometry_workspace.transform.word[0], 0);
    a = geometry_workspace.transform.word[2];
    gte_ctc2(b, 1);
    b = geometry_workspace.transform.word[3];
    gte_ctc2(a, 2);
    a = geometry_workspace.transform.word[4];
    gte_ctc2(b, 3);
    gte_ctc2(a, 4);
    geometry_workspace.draw_cursor = menu_frame.cursor;
    if (bits >> 16 & 63)
        menu_mesh_clipped_draw(model);
    else
        model_primitives_draw(model);
    menu_frame.cursor = geometry_workspace.draw_cursor;
    return selected;
}

sint32 preview_wheel_matrix_scale(sint32 scale)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x8003DBCC, "GTMENU.EXE");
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

uint32 preview_wheel_position_set(uint32 x, uint32 y, uint32 z)
{
    uint32 cx, cy, cz, result;
    FUNCTION_MARKER(0x8003DC38, "GTMENU.EXE");
    geometry_workspace.wheel_position[1] = y << 4;
    geometry_workspace.wheel_position[0] = x << 4;
    geometry_workspace.wheel_position[2] = z << 4;
    model_rotate_vector(geometry_workspace.wheel_position, &geometry_workspace.object.rotation, geometry_workspace.wheel_position);
    x = geometry_workspace.wheel_position[0];
    y = geometry_workspace.wheel_position[1];
    cx = geometry_workspace.object.position[0];
    z = geometry_workspace.wheel_position[2];
    cz = geometry_workspace.object.position[2];
    geometry_workspace.wheel_position[0] = cx + x;
    cy = geometry_workspace.object.position[1];
    geometry_workspace.wheel_position[2] = cz + z;
    result = cy + y;
    geometry_workspace.wheel_position[1] = result;
    return result;
}

uint32 preview_geometry_draw(const CAR_GEOMETRY *model, sint16 roll, sint16 yaw, sint16 pitch)
{
    uint32 index;
    sint32 width, height, numerator, scale, angle, direction;
    FUNCTION_MARKER(0x80033848, "GTMENU.EXE");
    for (index = 0; index < 4; ++index)
    {
        width = model->axle[index >> 1].width;
        numerator = (uint32)width << 12;
        height = model->axle[index >> 1].radius;
        if (!height)
            arithmetic_failure(7);
        if (height == -1 && numerator == -2147483647 - 1)
            arithmetic_failure(6);
        scale = numerator / height;
        angle = index & 2 ? 0 : yaw;
        direction = roll;
        if (index & 1)
        {
            angle -= 1024;
            direction = -direction;
        }
        else
            angle += 1024;
        model_rotation(&geometry_workspace.wheel_rotation, (sint16)angle, pitch, (sint16)direction);
        preview_wheel_matrix_scale(scale);
        preview_wheel_position_set((uint32)model->wheel[index][0] + (index & 1 ? -width >> 1 : width >> 1), model->wheel[index][1], model->wheel[index][2]);
        if (!hd_preview_wheel(index, height, scale))
            preview_wheel_draw((uint32)height << 4, 0);
    }
    return 0;
}

uint32 preview_wheel_draw(sint32 radius, uint32 detail)
{
    uint32 x, y, z, a, b, scale;
    sint32 radius_exponent, exponent, minimum, difference, shift, scale_shift;
    FUNCTION_MARKER(0x8003DCB0, "GTMENU.EXE");
    x = geometry_workspace.wheel_position[0];
    y = geometry_workspace.wheel_position[1];
    z = geometry_workspace.wheel_position[2];
    x -= geometry_workspace.view.position[0];
    y -= geometry_workspace.view.position[1];
    z -= geometry_workspace.view.position[2];
    xport_gte_write_data(30, radius);
    radius_exponent = 31 - xport_gte_read_data(31);
    xport_gte_write_data(30, ((sint32)x < 0 ? 0 - x : x) | ((sint32)y < 0 ? 0 - y : y) | ((sint32)z < 0 ? 0 - z : z));
    exponent = 31 - xport_gte_read_data(31);
    minimum = radius_exponent + 1;
    if (exponent < minimum)
        exponent = minimum;
    difference = exponent - minimum;
    shift = exponent - 13;
    if (shift < 0)
        shift = 0;
    x = (sint32)x >> (shift & 31);
    y = (sint32)y >> (shift & 31);
    z = (sint32)z >> (shift & 31);
    scale_shift = radius_exponent - 12;
    geometry_workspace.depth_shift = shift;
    geometry_workspace.model_shift = difference;
    geometry_workspace.translation.v[0] = (sint16)x;
    geometry_workspace.translation.v[1] = (sint16)y;
    geometry_workspace.translation.v[2] = (sint16)z;
    scale = radius;
    if (scale_shift > 0)
        scale = (sint32)scale >> (scale_shift & 31);
    else if (scale_shift < 0)
        scale <<= (0 - (uint32)scale_shift) & 31;
    ROTATION inverse;
    matrix_transpose(&inverse, &geometry_workspace.wheel_rotation);
    matrix_scale_gte(&inverse, &inverse, (uint16)(0 - scale));
    matrix_rotate_short(&geometry_workspace.eye, &inverse, &geometry_workspace.translation);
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
    matrix_multiply(&geometry_workspace.transform, &geometry_workspace.view.inverse, &geometry_workspace.wheel_rotation);
    matrix_scale_gte(&geometry_workspace.transform, &geometry_workspace.transform, (uint16)scale);
    matrix_shift(&geometry_workspace.transform, &geometry_workspace.transform, difference);
    model_matrix_bind(&geometry_workspace.transform);
    lighting_bind();
    return wheel_faces_draw(&menu_frame, detail);
}

uint32 font_quad16_draw(TEXT_SURFACE *state, uint16 code, uint8 *ordering, uint32 position, uint32 size)
{
    uint32 *pixels;
    const uint8 *bitmap;
    uint8 *packet;
    uint32 colors, tex_x, tex_y, page, uv, offset;
    uint32 x, y, width, height, right, bottom;
    FUNCTION_MARKER(0x80034D80, "GTMENU.EXE");
    pixels = text_surface_acquire(state, code, &tex_x, &tex_y);
    if (pixels)
    {
        bitmap = Krom2RawAdd2(code);
        menu_glyph_expand16(pixels, bitmap, state->colors, state->pitch);
    }
    x = (sint16)position;
    width = (sint16)size - 1;
    height = (size >> 16) - 1;
    y = position >> 16;
    page = state->page;
    colors = state->color;
    uv = (tex_y & 255) << 8 | tex_x & 255;
    page += (tex_x & 0xF00) << 8;
    packet = menu_frame.cursor;
    page += (tex_y & 0x100) << 12;
    menu_frame.cursor = packet + 40;
    AddPrim(ordering, packet);
    ((uint16 *)packet)[7] = (uint16)page;
    packet[3] = (uint8)9;
    ((uint32 *)packet)[1] = colors | 0x2C000000;
    ((uint16 *)packet)[11] = (uint16)(page >> 16);
    offset = state->offset;
    right = x + width;
    ((uint16 *)packet)[5] = (uint16)y;
    ((uint16 *)packet)[9] = (uint16)y;
    bottom = y + height;
    ((uint16 *)packet)[10] = (uint16)(uv + 15);
    ((uint16 *)packet)[6] = (uint16)uv;
    ((uint16 *)packet)[8] = (uint16)right;
    ((uint16 *)packet)[12] = (uint16)x;
    ((uint16 *)packet)[13] = (uint16)bottom;
    ((uint16 *)packet)[16] = (uint16)right;
    ((uint16 *)packet)[17] = (uint16)bottom;
    ((uint16 *)packet)[14] = (uint16)(uv + 0xF00);
    ((uint16 *)packet)[18] = (uint16)(uv + 0xF0F);
    ((uint16 *)packet)[4] = (uint16)(x + offset);
    return gpu_packet_link((uintptr)packet);
}

/* GTMENU.EXE 80034EF8 */
/* GTMAIN.EXE 80071064 */
/* GTOS.EXE 8002BE24 */
uint32 caption_glyph_draw(TEXT_SURFACE *state, uint8 **cursor, uint16 code, uint8 *ordering, uint32 position, uint32 size)
{
    uint32 *pixels;
    const uint8 *bitmap;
    uint8 *packet;
    uint32 colors, tex_x, tex_y, page, uv, offset;
    uint32 x, y, width, height, right, bottom;
    pixels = text_surface_acquire(state, code, &tex_x, &tex_y);
    if (pixels)
    {
        bitmap = Krom2RawAdd2(code);
        caption_glyph_resample((uint8 *)pixels, bitmap, state->pitch);
    }
    x = (sint16)position;
    width = (sint16)size;
    y = position >> 16;
    height = size >> 16;
    page = state->page;
    colors = state->color;
    uv = (tex_y & 255) << 8 | tex_x & 255;
    page += (tex_x & 0xF00) << 8;
    packet = *cursor;
    page += (tex_y & 0x100) << 12;
    *cursor = packet + 40;
    AddPrim(ordering, packet);
    ((uint16 *)packet)[7] = (uint16)page;
    packet[3] = (uint8)9;
    ((uint32 *)packet)[1] = colors | 0x2C000000;
    ((uint16 *)packet)[11] = (uint16)(page >> 16);
    offset = state->offset;
    right = x + width;
    ((uint16 *)packet)[5] = (uint16)y;
    ((uint16 *)packet)[9] = (uint16)y;
    bottom = y + height;
    ((uint16 *)packet)[10] = (uint16)(uv + 12);
    ((uint16 *)packet)[6] = (uint16)uv;
    ((uint16 *)packet)[8] = (uint16)right;
    ((uint16 *)packet)[12] = (uint16)x;
    ((uint16 *)packet)[13] = (uint16)bottom;
    ((uint16 *)packet)[16] = (uint16)right;
    ((uint16 *)packet)[17] = (uint16)bottom;
    ((uint16 *)packet)[14] = (uint16)(uv + 0xC00);
    ((uint16 *)packet)[18] = (uint16)(uv + 0xC0C);
    ((uint16 *)packet)[4] = (uint16)(x + offset);
    return gpu_packet_link((uintptr)packet);
}

/* GTMENU.EXE 8003E658 */
/* GTMAIN.EXE 8007944C */
/* GTOS.EXE 800305DC */
uint32 caption_glyph_resample(uint8 *pixels, const uint8 *bitmap, sint32 pitch)
{
    static const uint16 coverage[16] = {0x0000, 0x0C00, 0x0440, 0x1040, 0x0041, 0x0C41, 0x0481, 0x1081, 0x0003, 0x0C03, 0x0443, 0x1043, 0x0044, 0x0C44, 0x0484, 0x1084};
    uint32 previous_left = 0, previous_right = 0, weight = 2, stride, row, result = 0;
    uint32 left, right, mixed[2], index;
    uint32 shift, value, low, high;
    stride = pitch < 0 ? 0 - (uint32)pitch : (uint32)pitch;
    stride <<= 2;
    for (row = 0; row < 16; ++row)
    {
        /* The original discards the sixteenth ROM row */
        uint16 glyph_bits = 0;
        if (row != 15)
        {
            memcpy(&glyph_bits, bitmap + row * 2, sizeof(glyph_bits));
        }
        left = (uint32)coverage[(uint32)glyph_bits & 15] << 15 | coverage[(uint32)glyph_bits >> 4 & 15];
        result = (uint32)coverage[(uint32)glyph_bits >> 8 & 15] << 15;
        right = result | coverage[(uint32)glyph_bits >> 12];
        if (weight)
        {
            mixed[0] = previous_left * weight + left * (4 - weight);
            mixed[1] = previous_right * weight + right * (4 - weight);
            for (index = 0; index < 6; ++index)
            {
                shift = index % 3 * 10;
                value = mixed[index / 3];
                low = value >> shift & 31;
                high = value >> (shift + 1) & 0x1F0;
                if (low == 16)
                    low = 15;
                if (high == 256)
                    high = 240;
                result = low | high;
                pixels[index] = (uint8)result;
            }
            pixels += stride;
        }
        weight = weight - 1 & 3;
        previous_left = left;
        previous_right = right;
    }
    return result;
}

static void menu_shadow_vertices_save(uint32 quad)
{
    clip_position_save(quad ? 3 : 2, 0);
    clip_position_save(quad ? 2 : 1, 2);
    clip_position_save(0, 4);
}

static sint32 menu_shadow_area_fallback(void)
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

static sint32 menu_shadow_screen_span(uint32 quad, uint32 *flags)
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

void preview_mesh_draw(const CAR_SHADOW *shadow)
{
    uint32 x, y, z, a, b;
    uint8 *ordering;
    uint8 *packet, *link;
    uint32 bounds, count, shift, flags;
    uint32 area;
    uint32 first_area;
    sint32 near_depth;
    uint32 kind;
    uint32 quad;
    uint32 clipped;
    sint32 exponent, difference, delta_shift, depth, z1, z2;
    FUNCTION_MARKER(0x800339CC, "GTMENU.EXE");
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
    packet = menu_frame.cursor;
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
                    goto menu_shadow_next;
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
                    goto menu_shadow_next;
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
                    goto menu_shadow_next;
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
                        goto menu_shadow_next;
                    ((uint32 *)packet)[4] = xport_gte_read_data(14);
                }
                AddPrim(link, packet);
                packet += quad ? 24 : 20;
                goto menu_shadow_next;
            }
            if ((sint32)flags < 0)
            {
                menu_shadow_vertices_save(quad);
                area = menu_shadow_area_fallback();
            }
            if (quad)
                geometry_workspace.clip[2].screen = xport_gte_read_data(12);
            else
                ((uint32 *)packet)[2] = xport_gte_read_data(14);
            if ((sint32)area < 0)
                goto menu_shadow_next;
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
            if (!menu_shadow_screen_span(quad, &flags))
                goto menu_shadow_next;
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
                menu_shadow_vertices_save(quad);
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
        menu_shadow_next:
            face += 3 + kind;
        } while (count);
        geometry_workspace.draw_cursor = packet;
    }
    menu_frame.cursor = geometry_workspace.draw_cursor;
}
