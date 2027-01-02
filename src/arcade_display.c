#include <string.h>
#include <stdio.h>

#include "game_runtime.h"
#include "arcade_display.h"
#include "arcade_frame.h"
#include "arcade_interface.h"
#include "arcade_models.h"
#include "arcade_scenes.h"
#include "arcade_video.h"
#include "cd.h"
#include "game_services.h"
#include "game_state.h"
#include "hd.h"
#include "polygon_clipping.h"
#include "psx_spu.h"
#include "psx_gte.h"

uint32 arcade_wheels_draw(const CAR_GEOMETRY *model, sint32 roll, sint32 steering, sint32 yaw)
{
    uint32 index;
    FUNCTION_MARKER(0x8002D798, "GTOS.EXE");
    for (index = 0; index < 4; ++index)
    {
        sint32 width = model->axle[index >> 1].width, radius, scale;
        uint32 angle, spin;
        radius = model->axle[index >> 1].radius;
        if (!radius)
            arithmetic_failure(7);
        scale = ((sint32)((uint32)width << 12)) / radius;
        angle = (index & 2) ? 0 : (uint32)steering;
        spin = roll;
        if (index & 1)
        {
            angle -= 1024;
            spin = 0 - spin;
        }
        else
            angle += 1024;
        model_rotation(&geometry_workspace.wheel_rotation, (sint16)angle, (sint16)yaw, (sint16)spin);
        arcade_wheel_matrix_scale(scale);
        arcade_wheel_position_set(model->wheel[index][0] + ((index & 1) ? -width >> 1 : width >> 1), model->wheel[index][1], model->wheel[index][2]);
        if (!hd_preview_wheel(index, radius, scale))
            arcade_wheel_draw((uint32)radius << 4, 0);
    }
    return 0;
}

uint32 arcade_wheel_draw(sint32 radius, uint32 kind)
{
    uint32 x, y, z, a, b, scale;
    sint32 radius_exponent, exponent, minimum, difference, shift, scale_shift;
    FUNCTION_MARKER(0x800382BC, "GTOS.EXE");
    x = geometry_workspace.wheel_position[0];
    y = geometry_workspace.wheel_position[1];
    z = geometry_workspace.wheel_position[2];
    x -= geometry_workspace.view.position[0];
    y -= geometry_workspace.view.position[1];
    z -= geometry_workspace.view.position[2];
    xport_gte_write_data(30, radius);
    radius_exponent = 31 - (sint32)xport_gte_read_data(31);
    xport_gte_write_data(30, ((sint32)x < 0 ? 0 - x : x) | ((sint32)y < 0 ? 0 - y : y) | ((sint32)z < 0 ? 0 - z : z));
    exponent = 31 - (sint32)xport_gte_read_data(31);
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
    return wheel_faces_draw(&arcade_frame, kind);
}

sint32 arcade_model_transform(const CAR_GEOMETRY *bundle, uint32 mode)
{
    uint32 dx, dy, dz;
    uint32 ax;
    uint32 ay;
    uint32 az;
    uint32 temporary;
    sint32 metric;
    sint32 range;
    uint32 clipping;
    uint32 scale = 4096;
    uint32 a, b, c;
    sint32 detail, highest, precision, model_shift, coordinate_shift;
    FUNCTION_MARKER(0x8002D1E8, "GTOS.EXE");
    dx = geometry_workspace.object.position[0] - geometry_workspace.view.position[0];
    dy = geometry_workspace.object.position[1] - geometry_workspace.view.position[1];
    dz = geometry_workspace.object.position[2] - geometry_workspace.view.position[2];
    ax = (sint32)dx < 0 ? 0 - dx : dx;
    ay = (sint32)dy < 0 ? 0 - dy : dy;
    az = (sint32)dz < 0 ? 0 - dz : dz;
    if ((sint32)ax < (sint32)ay)
    {
        temporary = ax;
        ax = ay;
        ay = temporary;
    }
    if ((sint32)ax < (sint32)az)
    {
        temporary = ax;
        ax = az;
        az = temporary;
    }
    if ((sint32)ay < (sint32)az)
    {
        temporary = ay;
        ay = az;
        az = temporary;
    }
    metric = ax + ((sint32)ay >> 1) + ((sint32)az >> 2);
    range = geometry_workspace.view.scale_squared << 4;
    const uint32 position[3] = {dx, dy, dz};
    sint32 preview = hd_preview_capture(bundle);
    detail = race_model_range_index(bundle->distance, 3, position, range);
    if (detail == -1)
        return -1;
    if (mode)
        detail = mode == 1 ? 0 : 2;
    const CAR_MESH *model = &bundle->levels[detail];
    xport_gte_write_data(30, ((sint32)dx < 0 ? 0 - dx : dx) | ((sint32)dy < 0 ? 0 - dy : dy) | ((sint32)dz < 0 ? 0 - dz : dz));
    highest = 31 - (sint32)xport_gte_read_data(31);
    precision = model->exponent + 1;
    if (highest < precision)
        highest = precision;
    model_shift = highest - precision;
    coordinate_shift = highest - 13;
    if (coordinate_shift < 0)
        coordinate_shift = 0;
    dx = (sint32)dx >> (coordinate_shift & 31);
    dy = (sint32)dy >> (coordinate_shift & 31);
    dz = (sint32)dz >> (coordinate_shift & 31);
    geometry_workspace.depth_shift = coordinate_shift;
    geometry_workspace.model_shift = model_shift;
    geometry_workspace.translation.v[0] = (sint16)dx;
    geometry_workspace.translation.v[1] = (sint16)dy;
    geometry_workspace.translation.v[2] = (sint16)dz;
    matrix_bind_packed_negation(&geometry_workspace.view.inverse);
    xport_gte_write_data(0, geometry_workspace.translation.xy);
    xport_gte_write_data(1, geometry_workspace.translation.z);
    xport_gte_execute(0x486012);
    geometry_workspace.origin[0] = xport_gte_read_data(9);
    geometry_workspace.origin[1] = xport_gte_read_data(10);
    geometry_workspace.origin[2] = xport_gte_read_data(11);
    b = geometry_workspace.origin[1];
    gte_ctc2(geometry_workspace.origin[0], 5);
    c = geometry_workspace.origin[2];
    gte_ctc2(b, 6);
    gte_ctc2(c, 7);
    matrix_multiply(&geometry_workspace.reflection, &geometry_workspace.view.inverse, &geometry_workspace.object.rotation);
    matrix_scale_gte(&geometry_workspace.transform, &geometry_workspace.reflection, scale);
    matrix_shift(&geometry_workspace.transform, &geometry_workspace.transform, model_shift);
    model_matrix_bind(&geometry_workspace.transform);
    lighting_bind();
    clipping = model_box_classify(model->lower, model->upper);
    if (clipping & 31)
        return -1;
    ROTATION inverse;
    matrix_transpose(&inverse, &geometry_workspace.object.rotation);
    matrix_scale_gte(&inverse, &inverse, 0 - scale);
    matrix_rotate_short(&geometry_workspace.eye, &inverse, &geometry_workspace.translation);
    if (geometry_workspace.reflection_mask)
    {
        sint32 denominator = (sint32)(((sint64)(range >> 8) * 2560) >> 8);
        sint32 numerator = (uint32)(metric >> 8) << 12;
        sint32 attenuation, quotient, brightness;
        if (!denominator)
            game_failure("GTOS MIPS break 7", 0x8002D5E0);
        if (denominator == -1 && numerator == -2147483647 - 1)
            game_failure("GTOS MIPS break 6", 0x8002D5F8);
        quotient = numerator / denominator;
        attenuation = 4096 - geometry_workspace.attenuation;
        if (attenuation < 0)
            attenuation = 0;
        brightness = (sint32)((80 - ((sint32)((uint32)quotient * 80) >> 12)) * (uint32)attenuation) >> 12;
        if (brightness < 0)
            brightness = 0;
        if (brightness >= 64)
            brightness = 64;
        temporary = brightness | (uint32)brightness << 16 | (uint32)brightness << 8;
        geometry_workspace.reflection_color[0] = temporary | 0x26000000;
        geometry_workspace.reflection_color[1] = temporary | 0x2E000000;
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
        return detail;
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
    geometry_workspace.draw_cursor = arcade_frame.cursor;
    if (clipping >> 16 & 63)
        arcade_mesh_clipped_draw(model);
    else
        model_polygons(model);
    arcade_frame.cursor = geometry_workspace.draw_cursor;
    return detail;
}

uint32 arcade_fixed_sqrt(uint32 value, uint32 fractional_bits)
{
    uint32 digits = 16;
    uint32 root = 0;
    uint32 trial = 0;
    sint32 remainder = 0;
    uint32 i;
    FUNCTION_MARKER(0x8003A5C0, "GTOS.EXE");
    if (!value)
        return 0;
    if ((sint32)value >= 0)
    {
        xport_gte_write_data(30, value);
        digits = ((31 - xport_gte_read_data(31) & ~1) + 2) >> 1;
    }
    value <<= 32 - 2 * digits & 31;
    for (i = 0; i < digits; ++i)
    {
        uint32 candidate;
        root <<= 1;
        remainder = (uint32)remainder << 2 | value >> 30;
        trial <<= 1;
        candidate = trial + 1;
        remainder -= candidate;
        value <<= 2;
        if (remainder < 0)
            remainder += candidate;
        else
        {
            ++root;
            trial = candidate + 1;
        }
    }
    for (i = 0; i < fractional_bits; ++i)
    {
        uint32 candidate;
        remainder = (uint32)remainder << 2;
        trial <<= 1;
        candidate = trial + 1;
        remainder -= candidate;
        root <<= 1;
        if (remainder < 0)
            remainder += candidate;
        else
        {
            ++root;
            trial = candidate + 1;
        }
    }
    return root;
}

uint32 arcade_vector_normalize(sint16 output[2], const sint16 input[2])
{
    sint32 x = input[0], y = input[1];
    uint32 length = 0;
    FUNCTION_MARKER(0x8003A49C, "GTOS.EXE");
    if (x || y)
    {
        sint32 ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
        sint32 maximum = ax >= ay ? ax : ay, numerator, divisor;
        while (maximum < 4096)
        {
            maximum *= 2;
            x *= 2;
            y *= 2;
        }
        length = arcade_fixed_sqrt(x * (uint32)x + y * (uint32)y, 0);
        divisor = length;
        numerator = (uint32)x << 12;
        if (!divisor)
            arithmetic_failure(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000)
            arithmetic_failure(6);
        x = numerator / divisor;
        numerator = (uint32)y << 12;
        if (!divisor)
            arithmetic_failure(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000)
            arithmetic_failure(6);
        y = numerator / divisor;
    }
    output[0] = (sint16)x;
    output[1] = (sint16)y;
    return length;
}

uint32 arcade_fill_rect(uint8 *ordering, const sint16 corners[4], uint32 color)
{
    uint8 *packet;
    sint32 x0, y0, x1, y1;
    FUNCTION_MARKER(0x8002A050, "GTOS.EXE");
    x0 = corners[0];
    y0 = corners[1];
    x1 = corners[2];
    y1 = corners[3];
    if (y1 < y0)
        ++y0;
    else
        ++y1;
    packet = arcade_frame.cursor;
    ((uint32 *)packet)[0] = 0x05000000;
    if (x1 < x0)
        ++x0;
    else
        ++x1;
    ((uint32 *)packet)[1] = color ^ 0x29000000;
    ((uint16 *)packet)[4] = (uint16)x0;
    ((uint16 *)packet)[5] = (uint16)y0;
    ((uint16 *)packet)[6] = (uint16)x1;
    ((uint16 *)packet)[7] = (uint16)y0;
    ((uint16 *)packet)[8] = (uint16)x0;
    ((uint16 *)packet)[9] = (uint16)y1;
    ((uint16 *)packet)[10] = (uint16)x1;
    ((uint16 *)packet)[11] = (uint16)y1;
    AddPrim(ordering, packet);
    arcade_frame.cursor = packet + 24;
    return gpu_packet_link((uintptr)packet);
}

uint32 arcade_palette_color_get(uint32 index, sint32 intensity)
{
    FUNCTION_MARKER(0x80013CBC, "GTOS.EXE");
    if (index >= 25)
        game_failure("arcade palette", index);
    const uint8 *color = menu_colors[index];
    return ((uint8)((sint32)((uint32)intensity * color[0]) / 255)) | (uint32)((uint8)((sint32)((uint32)intensity * color[1]) / 255)) << 8 | (uint32)((uint8)((sint32)((uint32)intensity * color[2]) / 255)) << 16;
}

typedef struct ARCADE_LIST_DRAW_OUTPUT
{
    sint16 offset;
    sint8 items[24];
    uint8 intensity[24];
    sint16 x[24], y[24];
} ARCADE_LIST_DRAW_OUTPUT;

uint32 arcade_choice_draw(uint8 *ordering, MENU_CHOICE *descriptor, sint32 x, sint32 y, sint32 intensity, uint32 color_flag, uint32 reverse, uint32 lower_title)
{
    uint32 offset;
    sint32 fade;
    sint32 outline_intensity;
    const char *text;
    sint16 left, middle_left, right;
    sint16 corners[4];
    uint32 center;
    uint32 center16;
    sint32 width;
    uint32 title_y;
    uint32 text_y;
    uint32 color;
    FUNCTION_MARKER(0x8001F314, "GTOS.EXE");
    if (descriptor->step > 0)
        descriptor->step = (sint8)(descriptor->step - 1);
    offset = 160 * descriptor->step / 12;
    center = reverse ? x - offset : x + offset;
    fade = (sint32)((intensity >> 1) * (uint32)(12 - descriptor->step)) / 12;
    arcade_text_color_set(menu_gray(fade));
    arcade_font_select(1);
    arcade_text_flags_set(0);
    text = descriptor->title;
    width = font_string_width_measure(1, text);
    title_y = (sint16)y + (lower_title ? 20 : -12);
    center16 = (sint16)center;
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), center16 - (width >> 1), title_y, text, 0, 1);
    left = center - 96;
    middle_left = center - 1;
    text = descriptor->left;
    right = center + 95;
    width = font_string_width_measure(1, text);
    text_y = (sint16)y + 3;
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), center16 - ((sint32)((uint32)width + 96) >> 1), text_y, text, 0, 1);
    text = descriptor->right;
    width = font_string_width_measure(1, text);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), center16 + ((sint32)(96 - (uint32)width) >> 1), text_y, text, 0, 1);
    outline_intensity = (sint32)((uint32)fade * 51) >> 7;
    corners[0] = left;
    corners[1] = (sint16)y;
    corners[2] = middle_left;
    corners[3] = (sint16)((uint32)y + 15);
    color = menu_gray(outline_intensity);
    arcade_outline_draw(ordering, corners, color);
    corners[0] = (sint16)center;
    corners[1] = (sint16)y;
    corners[2] = right;
    corners[3] = (sint16)((uint32)y + 15);
    color = menu_gray(outline_intensity);
    arcade_outline_draw(ordering, corners, color);
    if (!descriptor->step)
    {
        if (descriptor->selected)
        {
            corners[0] = (sint16)center;
            corners[2] = right;
        }
        else
        {
            corners[0] = left;
            corners[2] = middle_left;
        }
        corners[1] = (sint16)y;
        corners[3] = (sint16)((uint32)y + 15);
        color = arcade_pulse_component(2, intensity) & 255;
        if (color_flag == 1)
            color <<= 16;
        arcade_fill_rect(ordering, corners, color);
    }
    corners[0] = (sint16)(center - 96);
    corners[1] = (sint16)y;
    corners[2] = (sint16)(center + 95);
    corners[3] = (sint16)((uint32)y + 15);
    arcade_fill_rect(ordering, corners, 0x02000000);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, 512));
}

uint32 arcade_pulse_color_calculate(sint32 intensity)
{
    FUNCTION_MARKER(0x80013E60, "GTOS.EXE");
    const uint8 *color = menu_pulse_colors[arcade_navigation.pulse];
    return ((uint8)((sint32)((uint32)intensity * color[0]) / 255)) | (uint32)((uint8)((sint32)((uint32)intensity * color[1]) / 255)) << 8 | (uint32)((uint8)((sint32)((uint32)intensity * color[2]) / 255)) << 16;
}

uint32 arcade_sprite_draw(const MENU_SPRITE *image, uint8 *ordering, sint32 x, sint32 y, uint32 intensity)
{
    FUNCTION_MARKER(0x8001E4F4, "GTOS.EXE");
    arcade_sprite_emit(ordering, (uint32)y << 16 | (uint16)x, image->uv, image->width | (uint32)image->height << 16, (intensity & 255) * 0x010101 | 0x01000000);
    return gpu_packet_link((uintptr)arcade_texture_page(ordering, image->page | 0x220));
}

uint32 arcade_scaled_sprite(const MENU_SPRITE *descriptor, uint8 *ordering, sint16 x, sint16 y, uint8 intensity, sint32 scale)
{
    uint8 *packet;
    uint32 width;
    uint32 uv;
    uint32 height;
    sint32 product_x;
    sint32 product_y;
    uint32 u;
    uint32 v;
    uint32 result;
    uint32 clut;
    FUNCTION_MARKER(0x8001E56C, "GTOS.EXE");
    uv = descriptor->uv;
    product_x = scale * (uint32)descriptor->width;
    height = descriptor->height;
    packet = arcade_frame.cursor;
    ((uint32 *)packet)[0] = 0x09000000;
    ((uint32 *)packet)[1] = intensity * 0x010101 | 0x2C000000;
    ((uint16 *)packet)[4] = x;
    product_y = scale * height;
    ((uint16 *)packet)[5] = y;
    ((uint16 *)packet)[9] = y;
    ((uint16 *)packet)[12] = x;
    ((uint32 *)packet)[3] = uv;
    ((uint16 *)packet)[8] = (uint16)(x + (product_x >> 7));
    ((uint16 *)packet)[16] = (uint16)(x + (product_x >> 7));
    u = uv & 255;
    v = uv >> 8 & 255;
    ((uint16 *)packet)[13] = (uint16)(y + (product_y >> 7));
    ((uint16 *)packet)[17] = (uint16)(y + (product_y >> 7));
    width = descriptor->width;
    clut = descriptor->page;
    ((uint32 *)packet)[5] = u + width - 1 & 255 | v << 8 | clut << 16;
    height = descriptor->height;
    ((uint32 *)packet)[7] = u | (v + height - 1 & 255) << 8;
    width = descriptor->width;
    height = descriptor->height;
    ((uint32 *)packet)[9] = u + width - 1 & 255 | (v + height - 1 & 255) << 8;
    result = packet_insert_previous(ordering, packet);
    arcade_frame.cursor = packet + 40;
    return result;
}

uint32 arcade_list_draw(LIST_TRANSITION *output, uint8 *ordering, const MENU_LIST *selector, sint32 x, sint32 y, sint32 intensity, uint32 flags)
{
    sint16 previous_x = x, current_x = x, previous_y = y, current_y = y;
    sint32 previous_intensity = 0, current_intensity = intensity;
    sint32 mode;
    sint32 stride;
    sint32 step;
    uint32 offset;
    const MENU_LIST_ITEM *descriptor;
    uint32 color, coordinate, orientation, result;
    FUNCTION_MARKER(0x80024170, "GTOS.EXE");
    color = arcade_palette_color_get(0, intensity);
    output->previous = -1;
    if (selector->motion)
    {
        output->previous = selector->previous;
        mode = (sint8)selector->motion;
        if (mode >= 1 && mode <= 4)
        {
            stride = (mode <= 2 ? selector->width : selector->height);
            step = (sint8)selector->tick;
            offset = stride * step / 12;
            previous_intensity = (sint32)((uint32)intensity * (uint32)(12 - step)) / 12;
            if (mode == 1)
            {
                coordinate = x + offset;
                previous_x = coordinate;
                current_x = coordinate - stride;
            }
            else if (mode == 2)
            {
                coordinate = x - offset;
                previous_x = coordinate;
                current_x = coordinate + stride;
            }
            else if (mode == 3)
            {
                coordinate = y + offset;
                previous_y = coordinate;
                current_y = coordinate - stride;
            }
            else
            {
                coordinate = y - offset;
                previous_y = coordinate;
                current_y = coordinate + stride;
            }
        }
        step = (sint8)selector->previous;
        descriptor = &selector->items[step];
        arcade_item_center_draw(ordering, descriptor, previous_x, previous_y, previous_intensity >> 1);
        current_intensity = 255 * ((sint8)selector->tick) / 12;
    }
    else
    {
        orientation = selector->layout;
        if (!(orientation & 32) && arcade_navigation.visible && flags & 1)
        {
            orientation &= 31;
            if (orientation == 1)
            {
                arcade_triangle_up(ordering, (sint16)x, (sint16)y - (selector->height >> 1) - 12, color);
                arcade_triangle_down(ordering, (sint16)x, (sint16)y + (selector->height >> 1) + 12, color);
            }
            else if (!orientation)
            {
                arcade_triangle_left(ordering, (sint16)x - (selector->width >> 1) - 12, (sint16)y, color);
                arcade_triangle_right(ordering, (sint16)x + (selector->width >> 1) + 12, (sint16)y, color);
            }
            arcade_texture_page(ordering, 544);
        }
    }
    step = (sint8)selector->selected;
    descriptor = &selector->items[step];
    arcade_item_center_draw(ordering, descriptor, current_x, current_y, current_intensity >> 1);
    result = selector->selected;
    output->x = current_x;
    output->y = current_y;
    output->intensity = (uint8)current_intensity;
    output->previous_x = previous_x;
    output->previous_y = previous_y;
    output->previous_intensity = (uint8)previous_intensity;
    output->selected = (sint8)result;
    return result;
}

uint32 arcade_item_center_draw(uint8 *ordering, const MENU_LIST_ITEM *descriptor, sint32 x, sint32 y, sint32 intensity)
{
    const MENU_SPRITE *sprite;
    uint32 kind;
    uint32 width;
    uint32 scale;
    sint32 text_width;
    const char *text;
    sint32 left, top;
    FUNCTION_MARKER(0x80023FD0, "GTOS.EXE");
    kind = descriptor->flags & 63;
    if (!kind)
    {
        sprite = descriptor->sprite;
        scale = descriptor->scale;
        return arcade_scaled_sprite(sprite, ordering, (sint16)(x - (uint32)((sint32)(scale * ((uint32)sprite->width >> 1)) >> 7)), (sint16)(y - (uint32)((sint32)(scale * ((uint32)sprite->height >> 1)) >> 7)), intensity, scale);
    }
    if (kind == 1)
    {
        sprite = descriptor->sprite;
        return arcade_sprite_draw(sprite, ordering, x - ((uint32)sprite->width >> 1), y - ((uint32)sprite->height >> 1), intensity);
    }
    if (kind != 2)
        return 2;
    arcade_text_color_set(menu_gray(intensity));
    arcade_font_select(2);
    arcade_text_flags_set(2);
    text = descriptor->text;
    sprite = descriptor->sprite;
    text_width = font_string_width_measure(2, text);
    width = sprite->width;
    left = x - (uint32)((sint32)(text_width + width) >> 1);
    top = y - ((uint32)sprite->height >> 1);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), left + width, top, text, 0, 1);
    return arcade_sprite_draw(sprite, ordering, left, top, intensity);
}

uint32 arcade_induction_draw(uint32 kind, uint8 *ordering, sint32 x, sint32 y, uint32 intensity)
{
    const MENU_SPRITE *image;
    FUNCTION_MARKER(0x800191F8, "GTOS.EXE");
    if (kind >= 5)
        return 0;
    switch (kind)
    {
        case 0:
            return 0x800192D0;
        case 4:
            arcade_sprite_draw(&arcade_icons.induction[1], ordering, x - (uint32)arcade_icons.induction[1].width - arcade_icons.induction[0].width, y, intensity);
            image = &arcade_icons.induction[0];
            break;
        case 1:
            image = &arcade_icons.induction[0];
            break;
        case 2:
            image = &arcade_icons.induction[1];
            break;
        default:
            image = &arcade_icons.induction[2];
            break;
    }
    return arcade_sprite_draw(image, ordering, x - (uint32)image->width, y, intensity);
}

uint32 arcade_rating_bar(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 value, sint32 limit)
{
    sint16 corners[4];
    uint32 line, color;
    sint32 amount, shade;
    FUNCTION_MARKER(0x80018E4C, "GTOS.EXE");
    amount = limit < value ? limit : value;
    shade = (sint32)((uint32)intensity * 40) / 255;
    for (line = 1; line <= 4; ++line)
    {
        corners[0] = (sint16)(x + line * 8);
        corners[1] = (sint16)y;
        corners[2] = (sint16)(x + line * 8);
        corners[3] = (sint16)((uint32)y + 6);
        color = menu_gray(shade);
        arcade_fill_rect(ordering, corners, color);
    }
    if (amount > 0)
    {
        corners[0] = (sint16)x;
        corners[1] = (sint16)y;
        corners[3] = (sint16)((uint32)y + 6);
        corners[2] = (sint16)(x + ((uint32)((sint32)((uint32)amount * 40) / 255)) - 1);
        arcade_fill_rect(ordering, corners, ((uint8)((sint32)(amount * (uint32)intensity) / 255)) | (uint32)((uint8)((sint32)((255u - amount) * intensity) / 255)) << 16);
    }
    corners[0] = (sint16)x;
    corners[1] = (sint16)y;
    corners[2] = (sint16)((uint32)x + 39);
    corners[3] = (sint16)((uint32)y + 6);
    color = menu_gray((sint32)((uint32)intensity * 40) / 255);
    return arcade_fill_rect(ordering, corners, color);
}

uint32 arcade_ratings_draw(uint8 *ordering, ARCADE_RATING *rows, sint32 x, sint32 y, sint32 intensity, sint32 selected)
{
    sint32 limit;
    FUNCTION_MARKER(0x80019084, "GTOS.EXE");
    if ((uint32)selected >= 4)
        game_failure("arcade rating draw", (uint32)selected);
    ARCADE_RATING *row = &rows[selected];
    if (row->ticks < 27)
        ++row->ticks;
    limit = row->ticks - 12;
    if (limit < 0)
        limit = 0;
    limit *= 17;
    arcade_rating_bar(ordering, (uint32)x + 75, y, intensity, row->values[0], limit);
    arcade_rating_bar(ordering, (uint32)x + 75, (uint32)y + 9, intensity, row->values[1], limit);
    arcade_rating_bar(ordering, (uint32)x + 75, (uint32)y + 18, intensity, row->values[2], limit);
    arcade_text_color_set(menu_gray(intensity >> 2));
    arcade_font_select(1);
    arcade_text_flags_set(0);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x - 2, (uint32)y - 1, arcade_strings.speed, 0, 0);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x - 2, (uint32)y + 8, arcade_strings.acceleration, 0, 0);
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), (uint32)x - 2, (uint32)y + 17, arcade_strings.handling, 0, 0);
}

uint32 arcade_power_format(char *destination, sint32 value, const char *suffix)
{
    sint32 product, scaled;
    FUNCTION_MARKER(0x8001E1BC, "GTOS.EXE");
    product = (uint32)value * 1000;
    scaled = (((sint32)((uint64)((sint64)product * 0x2050C9F9) >> 32)) >> 7) - (product >> 31);
    return arcade_power_digits(destination, scaled, suffix, (((sint32)((uint64)((sint64)scaled * 0x10624DD3) >> 32)) >> 6) - (scaled >> 31));
}

uint32 arcade_cells_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 cell_width, sint32 font)
{
    FUNCTION_MARKER(0x8001E108, "GTOS.EXE");
    while (*text)
    {
        char glyph[2] = {*text++, 0};
        sint32 width = font_string_width_measure(font, glyph);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x + (uint32)(((sint32)(cell_width - (uint32)width)) >> 1), y, glyph, 0, 1);
        x += (uint32)cell_width;
    }
    return 0;
}

uint32 arcade_class_draw(uint8 *ordering, sint32 category, sint32 selected, sint32 number_x, sint32 number_y, sint32 class_x, sint32 class_y, sint32 intensity, uint32 small)
{
    char text[16];
    const MENU_SPRITE *badge;
    uint32 flags;
    sint32 label_font;
    sint32 class_font;
    uint32 width;
    FUNCTION_MARKER(0x800192F0, "GTOS.EXE");
    label_font = small ? 1 : 2;
    class_font = small ? 2 : 3;
    if ((uint32)category >= 10 || (uint32)selected >= 4)
        game_failure("arcade car class", (uint32)selected);
    const ARCADE_CAR_INFO *info = &arcade_catalog[category][selected];
    flags = info->flags;
    arcade_text_color_set(menu_gray(intensity));
    arcade_font_select(2);
    arcade_text_flags_set(0);
    arcade_power_format(text, info->power, race_strings.hp);
    arcade_cells_draw(ordering, number_x, number_y, text, 10, 2);
    badge = &arcade_icons.badges[flags >> 4 & 3];
    arcade_sprite_draw(badge, ordering, number_x - (uint32)badge->width, number_y, intensity);
    text[0] = (char)((flags >> 6) + 65);
    text[1] = 0;
    arcade_text_color_set(menu_gray(intensity >> 1));
    arcade_font_select(label_font);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), class_x, class_y, arcade_strings.class_label, 0, 0);
    width = font_string_width_measure(label_font, arcade_strings.class_label) - (uint32)strlen(arcade_strings.class_label);
    arcade_font_select(class_font);
    arcade_text_color_set(menu_gray(intensity));
    return font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), class_x + width + 2, (uint32)class_y - 7, text, 0, 1);
}

uint32 arcade_car_info_draw(uint8 *ordering, const LIST_TRANSITION *output, ARCADE_RATING *rows, uint32 player, uint32 badges, sint32 badge_x, sint32 badge_y, sint32 number_x, sint32 number_y, uint32 small, sint32 class_x, sint32 class_y, sint32 stats_x, sint32 stats_y)
{
    uint32 intensity;
    sint32 selected;
    sint32 category;
    uint32 position;
    FUNCTION_MARKER(0x800194B8, "GTOS.EXE");
    intensity = output->previous_intensity >> 1;
    selected = output->previous;
    if (selected >= 0)
    {
        if (badges)
        {
            category = (sint8)arcade_selection.players[player].category;
            position = output->previous_x;
            if ((uint32)category >= 10 || (uint32)selected >= 4)
                game_failure("arcade car badge", (uint32)selected);
            arcade_induction_draw(arcade_catalog[category][selected].flags & 15, ordering, position + badge_x, badge_y, intensity);
        }
        if ((sint8)arcade_selection.players[player].phase == 1)
        {
            arcade_class_draw(ordering, ((sint8)arcade_selection.players[player].category), output->previous, output->previous_x + (uint32)number_x, number_y, output->previous_x + (uint32)class_x, class_y, intensity, small);
            arcade_ratings_draw(ordering, rows, output->previous_x + (uint32)stats_x, stats_y, output->previous_intensity, output->previous);
        }
    }
    intensity = output->intensity >> 1;
    if (badges)
    {
        selected = output->selected;
        category = (sint8)arcade_selection.players[player].category;
        position = output->x;
        if ((uint32)category >= 10 || (uint32)selected >= 4)
            game_failure("arcade car badge", (uint32)selected);
        arcade_induction_draw(arcade_catalog[category][selected].flags & 15, ordering, position + badge_x, badge_y, intensity);
    }
    if ((sint8)arcade_selection.players[player].phase != 1)
        return 1;
    arcade_class_draw(ordering, ((sint8)arcade_selection.players[player].category), output->selected, output->x + (uint32)number_x, number_y, output->x + (uint32)class_x, class_y, intensity, small);
    return arcade_ratings_draw(ordering, rows, output->x + (uint32)stats_x, stats_y, output->intensity, output->selected);
}

sint32 arcade_selector_draw(uint8 *ordering, VERTICAL_MENU *selector, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity, MENU_LAYOUT_ROWS *output)
{
    sint32 count;
    sint32 half;
    sint32 selected;
    sint32 stride;
    uint32 spacing;
    sint32 start;
    sint32 end;
    sint32 target;
    sint32 total;
    sint32 first = 0, last = 0, offset = 0, remaining, brightness, font;
    const MENU_SPRITE *resource;
    uint32 position, align, muted, index = 0, type, width;
    sint16 corners[4];
    uint32 draw_x, color;
    FUNCTION_MARKER(0x80022BC0, "GTOS.EXE");
    arcade_text_flags_set(0);
    count = selector->visible;
    position = (uint16)y;
    half = count / 2;
    selected = selector->selected;
    stride = selector->height;
    stride += selector->spacing;
    align = selector->layout;
    muted = align & 0x20;
    align &= 0x1F;
    spacing = selector->gap;
    start = selected - half;
    if (start < 0)
        start = 0;
    total = selector->count;
    if (total < start + count)
        start = total - count;
    end = start + count;
    target = selector->previous - half;
    if (target < 0)
        target = 0;
    if (total < target + count)
        target = total - count;
    if (start != target)
    {
        selector->motion = (sint8)(target < start ? 3 : 4);
        selector->timer = (sint8)8;
    }
    if (selector->motion)
    {
        remaining = (sint8)(selector->timer - 1);
        selector->timer = (sint8)remaining;
        if (remaining > 0)
        {
            if (selector->motion == 3)
            {
                --start;
                offset = stride * (8 - remaining) / 8;
                position -= offset;
                first = start;
                last = end - 1;
            }
            else if (selector->motion == 4)
            {
                ++end;
                offset = stride * remaining / 8;
                position -= offset;
                last = start;
                first = end - 1;
            }
            offset -= stride;
        }
        else
        {
            selector->motion = (sint8)0;
            selector->timer = (sint8)0;
        }
    }
    target = start;
    if (start < 0 || end > total || end - start > 23)
        game_failure("visible menu rows", end);
    static const VERTICAL_ROW blank = {8};
    while (start < end)
    {
        const VERTICAL_ROW *row = selector->rows ? selector->rows + start : &blank;
        if (output)
            output->selected[index] = (sint8)start;
        brightness = intensity;
        if (row->flags & 0x40)
            brightness >>= 1;
        if (selector->motion)
        {
            if (start == first)
                brightness = (sint32)(brightness * (uint32)selector->timer) / 8;
            else if (start == last)
                brightness -= (uint32)((sint32)(brightness * (uint32)selector->timer) / 8);
        }
        type = row->flags & 0x3F;
        if (type < 2 || type >= 4 && (type >= 12 || type < 10))
        {
            color = start == selected && !muted ? arcade_pulse_color_calculate(brightness >> 1) : menu_gray(brightness >> 1);
            arcade_text_color_set(color);
        }
        else if (start == selected && !muted)
            brightness = arcade_pulse_component(0, brightness);
        type = row->flags & 0x3F;
        draw_x = x;
        if (type == 8 || type == 9 || type == 10 || type == 11)
        {
            if (type == 9 || type == 11)
                position += spacing;
        }
        else if (type == 2 || type == 3 || type == 6 || type == 7)
        {
            if (type == 6 || type == 7)
                position += spacing;
            resource = row->sprite;
            if (type == 3 || type == 7)
            {
                if (!align || align == 2)
                {
                    draw_x = x - (((uint32)resource->width * (uint32)row->style) >> (align ? 7 : 8));
                }
                resource = row->sprite;
                arcade_scaled_sprite(resource, ordering + 4, (sint16)draw_x, (sint16)position, brightness >> 1, row->style);
            }
            else
            {
                if (!align || align == 2)
                {
                    width = resource->width;
                    if (!align)
                        width >>= 1;
                    draw_x = x - width;
                }
                arcade_sprite_draw(resource, ordering + 4, (sint16)draw_x, (sint16)position, brightness >> 1);
            }
        }
        else
        {
            if (type == 4 || type == 5 || type == 13)
                position += spacing;
            const char *text = row->text;
            if (type == 12 || type == 13 || type == 14)
            {
                width = type == 14 ? font_string_width_measure(2, text) : 320;
                corners[0] = (sint16)draw_x;
                corners[1] = (sint16)(position + 17);
                corners[2] = (sint16)(draw_x + width - 1);
                corners[3] = (sint16)(position + 17);
                color = arcade_palette_color_get(row->style, brightness);
                arcade_fill_rect(ordering + 4, corners, color | 0x02000000);
                corners[0] = (sint16)(draw_x - 20);
                corners[1] = (sint16)(position + 3);
                corners[2] = (sint16)(draw_x - 10);
                corners[3] = (sint16)(position + 13);
                color = arcade_palette_color_get(row->style, brightness);
                arcade_fill_rect(ordering + 4, corners, color);
                font = 2;
            }
            else
                font = type == 1 || type == 5 ? 2 : 3;
            arcade_font_select(font);
            if (!align || align == 2)
            {
                width = font_string_width_measure(font, text);
                if (!align)
                    width = (sint32)width >> 1;
                draw_x = x - width;
            }
            font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering + 4), (sint16)draw_x, (sint16)position, text, 0, 1);
        }
        if (output)
        {
            output->brightness[index] = (uint8)(brightness >> 1);
            output->x[index] = (sint16)draw_x;
            output->y[index] = (sint16)position;
        }
        ++start;
        position += stride;
        ++index;
    }
    if (arcade_navigation.visible)
    {
        color = arcade_palette_color_get(0, intensity);
        if (target)
            arcade_triangle_up(ordering, x, y - 8, color);
        if (end != selector->count)
            arcade_triangle_down(ordering, x, ((sint16)position) + (uint32)offset + 9, color);
        arcade_texture_page(ordering, 544);
    }
    if (output)
    {
        output->scroll = (sint16)offset;
        output->selected[index] = -1;
    }
    return -1;
}

sint32 arcade_race_choices_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    sint32 half;
    FUNCTION_MARKER(0x80019F7C, "GTOS.EXE");
    arcade_selector_draw(ordering + 4, &arcade_selectors.race, x + 160, y + 88, framebuffer, intensity, NULL);
    half = intensity >> 1;
    arcade_background_draw(ordering + 8, x, y, half, half, half);
    return 0;
}

sint32 arcade_mode_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    MENU_LAYOUT_ROWS layout;
    uint32 palette, color;
    sint32 half;
    FUNCTION_MARKER(0x80019D74, "GTOS.EXE");
    arcade_selector_draw(ordering + 4, &arcade_selectors.mode, x + 160, y + 56, framebuffer, intensity, &layout);
    palette = 0;
    while (layout.selected[palette] >= 0)
    {
        if (palette >= 7)
            game_failure("arcade palette row", palette);
        color = arcade_palettes[palette++];
        arcade_mode_box_draw(ordering, x + 48, layout.y[palette - 1] + 5, color, intensity);
    }
    half = intensity >> 1;
    arcade_background_draw(ordering + 8, x, y, half, half, half);
    return 0;
}

sint32 arcade_makers_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    MENU_LAYOUT_ROWS layout;
    uint32 index, level, first_width, second_width;
    sint32 item;
    FUNCTION_MARKER(0x8001A130, "GTOS.EXE");
    arcade_selector_draw(ordering, &arcade_selectors.maker, x + 160, y + 60, framebuffer, intensity, &layout);
    if (!arcade_status.language)
    {
        index = 0;
        item = layout.selected[0];
        while (item >= 0)
        {
            if (item == 1)
            {
                level = layout.brightness[index];
                first_width = arcade_icons.makers[1].width;
                second_width = arcade_icons.makers[12].width;
                if (arcade_selectors.maker.selected == 1)
                    level = arcade_pulse_component(0, level);
                x = layout.x[index];
                y = layout.y[index];
                arcade_sprite_draw(&arcade_icons.makers[1], ordering + 4, x - ((first_width + second_width) >> 1), y, level);
                x = layout.x[index];
                y = layout.y[index];
                arcade_sprite_draw(&arcade_icons.makers[12], ordering + 4, x - ((sint32)(second_width - first_width) >> 1), y, level);
            }
            ++index;
            item = layout.selected[index];
        }
    }
    return 0;
}

uint32 arcade_model_draw(uint8 *tag, sint32 x, sint32 y, sint32 rotation, const CAR_GEOMETRY *model, uint32 page, uint32 palette, uint32 texture, uint32 color, sint32 distance, uint32 flags)
{
    uint32 word, first, second, height, result;
    uint32 high;
    uint32 low;
    FUNCTION_MARKER(0x8001C340, "GTOS.EXE");
    SCENE_VIEW view = {.right = 320, .bottom = 240, .center_x = x, .center_y = y, .margin_x = 64, .margin_y = 64, .distance = distance};
    arcade_projection_prepare(&view);
    arcade_projection_prepare(&view);
    preview_camera_set(&view, (sint16)((uint32)rotation + 2048), -96, 0);
    render_view_copy(&view);
    render_fog_set(0, 256, 0);
    view_projection_bind(&view);
    geometry_workspace.reflection_texture = color & 65535 | (texture | 32) << 16;
    geometry_workspace.reflection_x = (sint16)64;
    geometry_workspace.reflection_y = (sint16)64;
    geometry_workspace.attenuation = (sint16)0;
    geometry_workspace.palette_bias = (palette & 65535) << 16;
    geometry_workspace.reflection_mask = 0x10000000;
    geometry_workspace.reflection_shift = (sint16)6;
    render_context_init(&geometry_workspace.object);
    high = model->axle[0].radius;
    low = model->wheel[0][1];
    geometry_workspace.winding = (sint16)0;
    height = (high - low) << 4;
    geometry_workspace.draw_ordering = tag;
    geometry_workspace.object.position[1] = height;
    arcade_model_transform(model, 1);
    geometry_workspace.wheel_clut = (uint16)palette;
    geometry_workspace.wheel_page = (uint16)page;
    arcade_wheels_draw(model, 0, 0, 0);
    geometry_workspace.object.position[1] = 0;
    arcade_shadow_draw(&model->shadow);
    if (flags & 1)
    {
        geometry_workspace.object.position[1] = 0 - height;
        matrix_negate_axes(&geometry_workspace.object.rotation, &geometry_workspace.object.rotation);
        geometry_workspace.winding = -1;
        geometry_workspace.draw_ordering = tag + 8192;
        arcade_model_transform(model, 1);
        geometry_workspace.wheel_clut = (uint16)palette;
        geometry_workspace.wheel_page = (uint16)page;
        arcade_wheels_draw(model, 0, 0, 0);
    }
    result = flags & 2;
    if (result)
    {
        uint32 value[3], magnitude = 0, i, center, previous, next;
        uint8 *packet;
        uint32 sin_value, cos_value;
        uint8 *shadow_tag = tag + 4096;
        sint32 highest, table_shift, coordinate_shift;
        preview_camera_set(&view, 0, -96, 0);
        value[0] = 0 - view.position[0];
        value[1] = 0 - view.position[1];
        value[2] = 0 - view.position[2];
        magnitude |= (sint32)value[0] < 0 ? 0 - value[0] : value[0];
        magnitude |= (sint32)value[1] < 0 ? 0 - value[1] : value[1];
        magnitude |= (sint32)value[2] < 0 ? 0 - value[2] : value[2];
        gte_lwc2(30, magnitude);
        highest = 31 - (sint32)xport_gte_read_data(31);
        if (highest < 18)
            highest = 18;
        table_shift = highest - 18;
        coordinate_shift = highest - 12;
        gte_lwc2(0, (uint32)((sint32)value[0] >> coordinate_shift) & 65535 | (uint32)((sint32)value[1] >> coordinate_shift) << 16);
        gte_lwc2(1, (sint32)value[2] >> coordinate_shift);
        matrix_bind_negated_axes(&view.inverse);
        xport_gte_execute(0x486012);
        first = xport_gte_read_data(25);
        second = xport_gte_read_data(26);
        word = xport_gte_read_data(27);
        gte_ctc2(first, 5);
        gte_ctc2(second, 6);
        gte_ctc2(word, 7);
        gte_lwc2(0, 0);
        gte_lwc2(1, 0);
        xport_gte_execute(0x180001);
        sin_value = (uint16)(angle_sin(0) >> table_shift);
        cos_value = angle_cos(0) >> table_shift;
        center = xport_gte_read_data(14);
        gte_lwc2(0, sin_value);
        gte_lwc2(1, cos_value);
        xport_gte_execute(0x180001);
        packet = arcade_frame.cursor;
        sin_value = (uint16)(angle_sin(64) >> table_shift);
        cos_value = angle_cos(64) >> table_shift;
        previous = xport_gte_read_data(14);
        for (i = 64; i <= 4096; i += 64)
        {
            uint32 angle = i + 64 & 4095;
            gte_lwc2(0, sin_value);
            gte_lwc2(1, cos_value);
            xport_gte_execute(0x180001);
            sin_value = (uint16)(angle_sin(angle) >> table_shift);
            cos_value = angle_cos(angle) >> table_shift;
            next = xport_gte_read_data(14);
            ((uint32 *)packet)[0] = 0x06000000;
            ((uint32 *)packet)[4] = previous;
            ((uint32 *)packet)[1] = 0x32404040;
            ((uint32 *)packet)[2] = center;
            ((uint32 *)packet)[3] = 0;
            ((uint32 *)packet)[5] = 0;
            ((uint32 *)packet)[6] = next;
            AddPrim(shadow_tag, packet);
            previous = next;
            packet += 28;
        }
        arcade_frame.cursor = packet;
        arcade_texture_page(shadow_tag, 544);
        if (!(flags & 4))
        {
            static const sint16 shadow_area[4] = {0, 0, 320, 240};
            arcade_fill_rect(shadow_tag, shadow_area, 0x02000000);
            arcade_texture_page(shadow_tag, 512);
        }
        result = gpu_packet_link((uintptr)arcade_texture_page(tag + 4096, 576));
    }
    return result;
}

uint32 arcade_car_model(uint8 *tag, sint32 x, sint32 y, uint32 player, sint32 selected, sint32 rotation, sint32 distance, uint32 flags)
{
    FUNCTION_MARKER(0x8001813C, "GTOS.EXE");
    if (!(sint8)arcade_selection.players[player].model_ready)
        return arcade_scaled_sprite(&arcade_icons.spinner[0], tag, (uint32)x - (arcade_icons.spinner[0].width >> 1), y, 128, 128);
    if ((sint8)arcade_selection.players[player].unpack_stage == 8)
    {
        const CAR_GEOMETRY *model = &car_models[player == 1];
        uint32 palette = ((uint32)selected << 8) + 0x4000 | (player == 1 ? 32 : 24);
        return arcade_model_draw(tag, x, y, rotation, model, player == 1 ? 23 : 21, palette & 65535, 29, 0x7C38, distance, flags);
    }
    return 8;
}

uint32 arcade_single_car_draw(uint8 *tag, sint32 x, sint32 y, sint32 intensity)
{
    LIST_TRANSITION output;
    const MENU_SPRITE *image;
    uint32 offset, level, color;
    sint32 x_bits = x;
    uint32 y_bits = y;
    sint32 mode;
    sint32 selected;
    sint32 category;
    uint32 coordinate;
    sint32 rotation;
    FUNCTION_MARKER(0x8001A694, "GTOS.EXE");
    mode = (sint8)arcade_selection.players[0].phase;
    arcade_list_draw(&output, tag, &arcade_lists.cars, (uint32)x_bits + 160, y_bits + 94, intensity, mode == 1);
    if (mode != 1)
        arcade_choice_draw(tag, mode == 2 ? &arcade_choices.style[0] : &arcade_choices.transmission[0], (uint32)x_bits + 160, y_bits + 200, intensity, mode == 2, 0, 0);
    arcade_car_info_draw(tag, &output, arcade_selection.players[0].ratings, 0, 1, 128, y_bits + 118, -32, y_bits + 208, 0, -144, y_bits + 208, 27, y_bits + 198);
    selected = output.previous;
    if (selected >= 0)
    {
        level = output.previous_intensity >> 1;
        category = (sint8)arcade_selection.players[0].category;
        if ((uint32)category >= 10 || (uint32)selected >= 4)
            game_failure("arcade logo", (uint32)selected);
        offset = arcade_catalog[category][selected].logo;
        if (arcade_selection.alternate_logos && category == 1 && (selected == 0 || selected == 2))
            offset = 12;
        if (offset >= 13)
            game_failure("maker logo", offset);
        image = &arcade_icons.makers[offset];
        arcade_sprite_draw(image, tag, output.previous_x - (image->width >> 1), y_bits + 46, level);
    }
    level = output.intensity >> 1;
    selected = output.selected;
    category = (sint8)arcade_selection.players[0].category;
    if ((uint32)category >= 10 || (uint32)selected >= 4)
        game_failure("arcade logo", (uint32)selected);
    offset = arcade_catalog[category][selected].logo;
    if (arcade_selection.alternate_logos && category == 1 && (selected == 0 || selected == 2))
        offset = 12;
    if (offset >= 13)
        game_failure("maker logo", offset);
    image = &arcade_icons.makers[offset];
    arcade_sprite_draw(image, tag, output.x - (image->width >> 1), y_bits + 46, level);
    if ((sint8)arcade_selection.players[0].phase == 1)
    {
        color = arcade_palette_color_get(0, intensity);
        if ((sint8)arcade_selection.players[0].variant_count >= 2)
        {
            if (arcade_navigation.visible)
            {
                arcade_triangle_up(tag, output.x - 136, y_bits + 180, color);
                arcade_triangle_down(tag, output.x - 136, y_bits + 204, color);
            }
            arcade_text_color_set(menu_gray(intensity >> 2));
            arcade_font_select(1);
            arcade_text_flags_set(0);
            coordinate = output.x;
            font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), coordinate - 144, y_bits + 188, arcade_strings.change_color, 0, 0);
        }
    }
    arcade_car_model(tag, output.x, y_bits + 148, 0, ((sint8)arcade_selection.players[0].variant_cursor), ((sint16)arcade_selection.players[0].rotation), 570, 3);
    rotation = (sint16)(arcade_selection.players[0].rotation + 10);
    arcade_selection.players[0].rotation = (uint16)rotation;
    if (rotation >= 4096)
        arcade_selection.players[0].rotation = 0;
    return 0;
}

uint32 arcade_time_draw(uint8 *tag, sint32 x, sint32 y, uint32 intensity, const ARCADE_TIME *record, uint32 line_color)
{
    char elapsed[16];
    uint32 milliseconds, car_width, name_width, gap, result;
    uint32 x_bits = x, y_bits = y;
    FUNCTION_MARKER(0x8001ACE0, "GTOS.EXE");
    arcade_text_color_set(arcade_palette_color_get(0, intensity));
    milliseconds = record->time;
    if (!milliseconds)
    {
        result = font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), x_bits - 40, y, arcade_strings.empty, 0, 0);
    }
    else
    {
        arcade_time_format(elapsed, milliseconds);
        arcade_time_digits(tag, x_bits - 40, y, elapsed);
        arcade_text_color_set(menu_gray(intensity));
        const char *name = catalog_model(record->car)->title;
        char driver[5] = {0};
        memcpy(driver, record->name, sizeof(record->name));
        car_width = font_string_width_measure(1, name) - (uint32)strlen(name);
        name_width = font_string_width_measure(1, driver);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), x_bits - (car_width - 128), y_bits + 10, name, 0, 0);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), x_bits - 120, y_bits + 10, driver, 1, 0);
        gap = 246 - name_width - car_width;
        result = name_width - 120;
        if ((sint32)(gap - 2) > 0)
        {
            uint32 first_x = x_bits + result;
            sint16 line_y = (sint16)(y_bits + 17);
            const sint16 line[4] = {(sint16)(first_x + 2), line_y, (sint16)(first_x + gap - 1), line_y};
            result = arcade_outline_draw(tag, line, line_color);
        }
    }
    return result;
}

uint32 arcade_track_record_draw(uint8 *tag, sint32 x, sint32 y, uint32 intensity, sint32 selected, uint32 preview, sint32 vertical, uint32 parity_offset)
{
    sint32 mode;
    uint32 color;
    sint32 width;
    uint32 result;
    const char *text;
    uint32 x_bits = x, y_bits = y;
    FUNCTION_MARKER(0x8001AE80, "GTOS.EXE");
    mode = (sint8)arcade_selection.mode;
    if ((uint32)selected >= (mode == 6 ? 3 : 8u))
        game_failure("track record", selected);
    const PROFILE_RESULTS *results = &arcade_status.profile.results;
    const ARCADE_RANKING *ranking = mode == 1 ? &results->arcade[selected] : mode == 6 ? &results->hifi[selected] : NULL;
    const ARCADE_TIME *lap = ranking ? &ranking->lap : &results->best[selected][0];
    const ARCADE_TIME *total = ranking ? &ranking->totals[0] : &results->best[selected][1];
    color = arcade_palette_color_get(arcade_pages.course.palette, intensity);
    arcade_text_color_set(arcade_palette_color_get(7, intensity));
    arcade_font_select(1);
    arcade_text_flags_set(0);
    if ((sint8)arcade_selection.mode != 2)
    {
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), x_bits - 144, y_bits + 176, arcade_strings.total, 0, 0);
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), x_bits - 144, y_bits + 200, arcade_strings.fastest, 0, 0);
        arcade_time_draw(tag, x, y_bits + 176, intensity, total, color);
        arcade_time_draw(tag, x, y_bits + 200, intensity, lap, color);
    }
    arcade_font_select(2);
    arcade_text_color_set(menu_gray(intensity));
    mode = (sint8)arcade_selection.mode;
    static const char *const distances[] = {arcade_strings.distance_one, arcade_strings.distance_two, arcade_strings.distance_three, arcade_strings.distance_four, arcade_strings.distance_five, arcade_strings.distance_six, arcade_strings.distance_seven, arcade_strings.distance_eight};
    static const char *const short_distances[] = {arcade_strings.distance_nine, arcade_strings.distance_ten, arcade_strings.distance_eleven};
    text = (mode == 6 ? short_distances : distances)[selected];
    width = font_string_width_measure(2, text);
    result = font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag), x_bits - (width >> 1), y_bits + 68, text, 0, 1);
    if (preview)
    {
        uint32 parity = parity_offset + selected & 1;
        arcade_sprite_emit(tag + 8, (y_bits + vertical + 88) << 16 | x_bits - 16 & 65535, 20480 * parity | (0x7DC0 | (896 + 16 * parity) >> 4) << 16, 0x005000A0, 0x01000000 | (intensity & 255) * 0x010101);
        return gpu_packet_link((uintptr)arcade_texture_page(tag + 8, 570));
    }
    return result;
}

uint32 arcade_track_draw(uint8 *tag, sint32 x, sint32 y, uint32 intensity)
{
    LIST_TRANSITION output;
    MENU_LIST *list = &arcade_lists.tracks;
    const MENU_SPRITE *labels = arcade_icons.tracks;
    uint32 parity_offset = 36;
    uint8 *second_tag;
    uint32 level;
    uint32 y_bits = y;
    sint32 mode;
    sint32 vertical = 0;
    sint32 previous;
    sint32 label_index;
    uint32 coordinate;
    sint32 visible;
    FUNCTION_MARKER(0x8001B14C, "GTOS.EXE");
    mode = (sint8)arcade_selection.mode;
    if (mode == 2)
        vertical = 16;
    else if (mode == 6)
    {
        list = &arcade_lists.short_tracks;
        labels = arcade_icons.short_tracks;
        parity_offset = 44;
    }
    arcade_list_draw(&output, tag, list, (uint32)x + 160, y_bits + 62, intensity, 1);
    previous = output.previous;
    if (previous >= 0)
    {
        level = output.previous_intensity >> 1;
        arcade_track_record_draw(tag, output.previous_x, y, level, previous, 0, vertical, parity_offset);
        label_index = output.previous;
        coordinate = output.previous_x;
        arcade_sprite_draw(&labels[label_index], tag, coordinate - 144, y_bits + vertical + 84, level);
    }
    level = output.intensity >> 1;
    visible = preview_visible_slot();
    second_tag = tag + 4;
    arcade_track_record_draw(second_tag, output.x, y, level, output.selected, (uint32)visible >> 31, vertical, parity_offset);
    label_index = output.selected;
    coordinate = output.x;
    arcade_sprite_draw(&labels[label_index], second_tag, coordinate - 144, y_bits + vertical + 84, level);
    if (visible >= 0)
    {
        arcade_sprite_emit(second_tag, (y_bits + vertical + 88) << 16 | output.x - 16 & 65535, 0x3FF00000 | (uint32)visible << 15 & 0x8000, 0x005000A0, 0);
        arcade_texture_page(second_tag, 807);
    }
    return 0;
}

static void page_rectangle_draw(uint8 *ordering, sint16 corners[4], uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color)
{
    corners[0] = (sint16)x0;
    corners[1] = (sint16)y0;
    corners[2] = (sint16)x1;
    corners[3] = (sint16)y1;
    arcade_fill_rect(ordering, corners, color);
}

uint32 menu_page_draw(sint32 x, sint32 y, uint32 previous)
{
    sint16 corners[4];
    const ARCADE_PAGE *descriptor;
    const char *text;
    uint8 *tag;
    uint32 framebuffer, font_style, color;
    uint32 xb = x, yb = y, title_x, title_y, centered = 0, kind, row, position;
    sint32 distance, intensity, width;
    FUNCTION_MARKER(0x8001E6D0, "GTOS.EXE");
    tag = render_layers.arcade_panel.current + 4;
    framebuffer = arcade_frame.draw == 0 ? 240 : 0;
    font_style = arcade_navigation.full_screen;
    distance = y;
    if (distance < 0)
        distance = 0 - (uint32)distance;
    if (distance >= 181)
        distance = 180;
    descriptor = arcade_navigation.pages[arcade_navigation.depth].arcade;
    intensity = (sint32)((180 - (uint32)distance) * 255) / 180;
    if (previous == 1)
        descriptor = arcade_navigation.previous.arcade;
    text = descriptor->title;
    if (text)
    {
        if (font_style)
        {
            arcade_font_select(3);
            arcade_text_flags_set(2);
            arcade_text_color_set(menu_gray(intensity >> 1));
            width = font_string_width_measure(3, text);
            title_x = xb + ((sint32)(320 - (uint32)width) >> 1);
            title_y = yb + 17;
            if (!descriptor->alignment)
                title_x = xb + 16;
            else if (descriptor->alignment == 3)
            {
                title_y = yb + 109;
                centered = 1;
            }
            font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag + 16), title_x, title_y, text, 0, 1);
            page_rectangle_draw(tag + 16, corners, title_x, title_y + 24, title_x + width - 1, title_y + 24, (uint8)intensity);
        }
        else
        {
            width = font_string_width_measure(3, text) - (sint32)strlen(text);
            title_x = xb + 16;
            if (descriptor->alignment == 2)
                title_x = xb - ((width >> 1) - 160);
            else if (descriptor->alignment)
                title_x = xb - ((uint32)width - 304);
            title_y = yb + 19;
            page_rectangle_draw(tag + 16, corners, title_x, title_y + 19, title_x + width - 1, title_y + 19, (uint8)intensity);
            arcade_font_select(3);
            arcade_text_flags_set(2);
            arcade_text_color_set(menu_gray(intensity >> 1));
            font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(tag + 16), title_x, yb + 14, text, 0, 0);
        }
        color = arcade_palette_color_get(descriptor->palette, intensity);
        if (centered)
        {
            page_rectangle_draw(tag + 16, corners, xb, title_y + 13, title_x - 3, title_y + 14, color);
            page_rectangle_draw(tag + 16, corners, xb - (title_x - xb - 322), title_y + 13, xb + 319, title_y + 14, color);
        }
        else if (descriptor != &arcade_pages.mode && descriptor != &arcade_pages.race && descriptor != &arcade_pages.options)
        {
            page_rectangle_draw(tag + 16, corners, xb, yb, xb + 319, yb + 27, color);
        }
        arcade_draw_page_content(descriptor->draw, tag + 32, x, y, framebuffer, intensity, color);
        if (!font_style)
        {
            arcade_draw_area_set(tag + 64, framebuffer << 11, framebuffer << 10, (framebuffer + 207) << 10 | 319);

            static const struct
            {
                uint8 page;
                uint32 size, texture;
            } footer[5] = {
                {8, 0x00100070, 0x00000000},
                {8, 0x00100070, 0x00000000},
                {8, 0x00100090, 0x00000000},
                {8, 0x00100090, 0x00000000},
                {8, 0x00100048, 0x00000000},
            };

            if (!previous)
            {
                kind = arcade_navigation.flags & 15;
                if (kind == 2 || kind == 3)
                {
                    uint32 texture = footer[4].texture;
                    uint32 size = footer[4].size;
                    arcade_sprite_emit(tag, kind == 2 ? 0xD00070 : 0xD00078, texture, size, 0x808080);
                }
                row = (arcade_navigation.packets[0][1] & 240) == 32;
                position = 192;
                if (arcade_navigation.flags & 16)
                {
                    position = 160;
                    row += 2;
                }
                {
                    arcade_sprite_emit(tag, position | 0xD00000, footer[row].texture, footer[row].size, 0x808080);
                }
            }
            page_rectangle_draw(tag, corners, 0, 208, 319, 208, 0x333333);
            arcade_texture_page(tag, (uint16)(((sint8)(footer[0].page | 32)) | 512));
        }
        arcade_draw_area_set(tag + 16, framebuffer << 11, framebuffer << 10, (framebuffer + 239) << 10 | 319);
    }
    return arcade_draw_area_set(tag + 16360, framebuffer << 11, framebuffer << 10, (framebuffer + 239) << 10 | 319);
}

uint32 arcade_track_logo_load(uint32 index)
{
    uint32 parity;
    FUNCTION_MARKER(0x80019758, "GTOS.EXE");
    parity = index & 1;
    return arcade_texture_upload(&arcade_selection.archive, index, 896 + 16 * parity | 0x01F70000, (256 + 80 * parity) << 16 | 640);
}

uint32 arcade_car_logo_load(sint32 category, sint32 selected, uint32 player)
{
    FUNCTION_MARKER(0x80018D08, "GTOS.EXE");
    if ((uint32)category >= 10 || (uint32)selected >= 4)
        game_failure("arcade logo section", (uint32)selected);
    return arcade_texture_upload(&arcade_selection.archive, arcade_catalog[category][selected].section, 896 + 16 * player | 0x01FF0000, (256 + 48 * player) << 16 | 896);
}

uint32 arcade_assets_load(void)
{
    static const sint16 positions[2][3] = {
        {864, 864, 832},
        {256, 344, 384},
    };
    uint32 x;
    uint32 y;
    uint32 row, i, column, px, py, packed;
    uint32 language, record, car;
    FUNCTION_MARKER(0x800127A8, "GTOS.EXE");
    arcade_car_directory();
    arcade_selection.archive = arcade_assets_open(arcade_setting("arcade.file"), 241272);
    arcade_texture_upload(&arcade_selection.archive, 72, 0x00F003C0, 0x006003C0);
    arcade_texture_upload(&arcade_selection.archive, 47, 0x00FF0300, 0x300);
    arcade_texture_upload(&arcade_selection.archive, 74, 0x01F003C0, 0x010003C0);
    arcade_texture_upload(&arcade_selection.archive, 73, 0x01F00240, 0x01000240);
    for (i = 0; i < 8; ++i)
    {
        column = i & 3;
        px = 16 * column + 896;
        py = (i >> 2) + 504;
        x = 32 * column + 704;
        y = 88 * ((i & 4) >> 2) + 256;
        arcade_texture_upload(&arcade_selection.archive, 75 + i, px | py << 16, x | y << 16);
        packed = x * 4 & 255 | (y & 255) << 8 | (px >> 4 | py << 6) << 16;
        arcade_icons.tracks[i] = (MENU_SPRITE){(column >> 1) + 27, packed, 120, 88};
    }
    for (i = 0; i < 3; ++i)
    {
        x = positions[0][i];
        y = positions[1][i];
        arcade_texture_upload(&arcade_selection.archive, 83 + i, 0x01B00000 + (i << 16) | 0x3A0, x | y << 16);
        packed = x * 4 & 255 | (y & 255) << 8 | (0x6C00 + 64 * i | 0x3A) << 16;
        arcade_icons.short_tracks[i] = (MENU_SPRITE){29, packed, 120, 88};
    }
    language = arcade_status.language;
    if (language >= 6)
        game_failure("arcade language", language);
    if (!language)
        arcade_icons.makers[1] = arcade_icons.makers[11];
    if (language >= 2)
    {
        static const uint8 coordinates[4][8] = {
            {0,   0,  48,  0,  96,  0,  144, 0 },
            {192, 0,  0,   16, 48,  16, 96,  16},
            {144, 16, 192, 16, 0,   32, 48,  32},
            {96,  32, 144, 32, 192, 32, 0,   48},
        };
        for (i = 0; i < 4; ++i)
        {
            const uint8 *pair = &coordinates[language - 2][2 * i];
            MENU_SPRITE *badge = &arcade_icons.badges[i];
            badge->page = 15;
            badge->uv = badge->uv & 0xFFFF0000 | pair[0] | (pair[1] + 96 & 255) << 8;
        }
    }
    record = 3 * (arcade_status.language + 1) + 48;
    for (i = 0; i < 3; ++i)
    {
        px = 16 * (i & 3) + 896;
        py = (i >> 2) + 506;
        arcade_texture_upload(&arcade_selection.archive, record + i, px | py << 16, 0x00190000 * i | 0x3C0);
        packed = (25 * i & 255) << 8 | (px >> 4 | py << 6) << 16;
        arcade_icons.classes[i] = (MENU_SPRITE){15, packed, 208, 25};
    }
    arcade_texture_upload(&arcade_selection.archive, 86, 0x01F00380, 0x01000340);
    arcade_sequence_load();
    language = arcade_status.language;
    arcade_selection.sequence_active = 0;
    arcade_locale_load(language, 1);
    for (row = 0; row < 10; ++row)
    {
        for (column = 0; column < 4; ++column)
        {
            car = arcade_car_index(row, column);
            arcade_selection.variant_counts[row][column] = (uint8)arcade_color_count_get(car);
        }
    }
    return 0;
}

void arcade_font_init(void)
{
    arcade_font_defaults(5);
}
