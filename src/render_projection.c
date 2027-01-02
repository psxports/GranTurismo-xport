#include <string.h>

#include "game_state.h"
#include "hd.h"
#include "psx_gte.h"
#include "game_services.h"

/* GTMAIN.EXE 80070C84 */
sint32 light_pair_transform(const sint16 coefficients[3], const sint16 vector[3])
{
    uint32 second = (uint16)coefficients[2];
    gte_ctc2((uint16)coefficients[0] | (uint32)(uint16)coefficients[1] << 16, 16);
    gte_ctc2(second, 17);
    gte_lwc2(4, (uint16)vector[0] | (uint32)(uint16)vector[1] << 16);
    gte_lwc2(5, (uint16)vector[2]);
    xport_gte_execute(0x4D6012);
    return xport_gte_read_data(9);
}

GEOMETRY_WORKSPACE geometry_workspace;
const ROTATION identity_rotation = {
    .v = {4096, 0, 0, 0, 4096, 0, 0, 0, 4096}
};

void view_projection_bind(const SCENE_VIEW *view)
{
    xport_gte_write_control(26, (uint16)view->distance);
    xport_gte_write_control(24, (uint32)(uint16)view->center_x << 16);
    xport_gte_write_control(25, (uint32)(uint16)view->center_y << 16);
}

void preview_camera_set(SCENE_VIEW *view, sint16 yaw, sint16 pitch, sint16 roll)
{
    model_rotation(&view->rotation, yaw, pitch, roll);
    view->position[0] = 0;
    view->position[1] = 52428;
    view->position[2] = 0xFFF40000;
    model_rotate_vector(view->position, &view->rotation, view->position);
    model_orientation(view, &identity_rotation);
}

void preview_object_set(sint16 yaw, sint16 pitch, sint16 roll, uint32 x, uint32 y, uint32 z, uint32 offset_y)
{
    MODEL_POSE *object = &geometry_workspace.object;
    uint32 offset[3] = {0, offset_y, 0};
    uint32 position[3] = {x, y, z};
    render_context_init(object);
    model_rotation(&object->rotation, yaw, pitch, roll);
    model_rotate_vector(offset, &object->rotation, offset);
    vector_subtract(object->position, position, offset);
}

static const sint16 asin_angles[4096] = {
#include "asin_angles.inc"
};

static const sint16 atan_angles[4097] = {
#include "atan_angles.inc"
};

static const sint8 atan_sign[8] = {
    0,
    -1,
    -1,
    0,
    -1,
    0,
    0,
    -1,
};

static const sint16 atan_offset[8] = {
    0,
    1025,
    2049,
    1024,
    1,
    -1024,
    -2048,
    -1023,
};

/* GTMAIN.EXE 800722C4 */
/* GTMENU.EXE 8003EF48 */
/* GTOS.EXE 80038F60 */
sint32 angle_asin(sint16 value)
{
    if (value < -4095)
        return -1024;
    if (value >= 4096)
        return 1024;
    if (value >= 0)
        return asin_angles[value];
    return (sint16)(0u - asin_angles[((uint32)-value)]);
}

/* GTMAIN.EXE 80072348 */
/* GTMENU.EXE 8003EFCC */
/* GTOS.EXE 80038FE4 */
sint32 angle_atan(sint16 x, sint16 y)
{
    uint32 magnitude_y, magnitude_x, ratio, quadrant = 0;
    if (!(x | y))
        return 0;
    magnitude_y = y < 0 ? (uint32)-y : (uint32)y;
    magnitude_x = x < 0 ? (uint32)-x : (uint32)x;
    if (magnitude_y < magnitude_x)
        ratio = (magnitude_y << 12) / magnitude_x;
    else
        ratio = (magnitude_x << 12) / magnitude_y;
    if (x < 0)
        quadrant = 4;
    if (y < 0)
        quadrant |= 2;
    if (magnitude_y < magnitude_x)
        quadrant |= 1;
    return (sint16)((atan_angles[ratio] ^ (uint32)atan_sign[quadrant]) + atan_offset[quadrant]);
}

/* GTMAIN.EXE 8006B40C */
/* GTMENU.EXE 80033178 */
/* GTOS.EXE 8002D0C8 */
sint32 model_orientation(SCENE_VIEW *view, const ROTATION *reference)
{
    matrix_angles(view->angles, &view->rotation);
    sint32 result = matrix_transpose(&view->inverse, &view->rotation);
    if (reference)
    {
        result = matrix_multiply(&view->inverse, reference, &view->inverse);
    }
    return result;
}

static void remaining_math_gpf12(void)
{
    SVECTOR input;
    VECTOR output;
    input.vx = (sint16)xport_gte_read_data(9);
    input.vy = (sint16)xport_gte_read_data(10);
    input.vz = (sint16)xport_gte_read_data(11);
    input.pad = 0;
    gte_gpf12(&input, (sint16)xport_gte_read_data(8), &output);
}

static void remaining_math_square0(void)
{
    VECTOR input, output;
    input.vx = (sint16)xport_gte_read_data(9);
    input.vy = (sint16)xport_gte_read_data(10);
    input.vz = (sint16)xport_gte_read_data(11);
    input.pad = 0;
    Square0(&input, &output);
}

/* GTMAIN.EXE 80070774 */
sint32 matrix_scale_axes(ROTATION *out, const ROTATION *matrix, const COURSE_OBJECT *object)
{
    uint32 scale = (uint16)object->scale[0] | (uint32)(uint16)object->scale[1] << 16, a = matrix->word[0], b = matrix->word[1];
    uint32 high = (sint32)a >> 16, c, d, next_scale, component, result;
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, a);
    xport_gte_write_data(10, high);
    xport_gte_write_data(11, b);
    b = (sint32)b >> 16;
    scale = (sint32)scale >> 16;
    remaining_math_gpf12();
    c = matrix->word[2];
    d = matrix->word[3];
    high = (sint32)c >> 16;
    out->word[0] = xport_gte_read_data(9);
    component = xport_gte_read_data(10);
    out->word[1] = xport_gte_read_data(11);
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, b);
    xport_gte_write_data(10, c);
    xport_gte_write_data(11, high);
    out->v[1] = (uint16)component;
    next_scale = (uint16)object->scale[2] | (uint32)(uint16)object->radius << 16;
    remaining_math_gpf12();
    high = (sint32)d >> 16;
    a = matrix->word[4];
    component = xport_gte_read_data(9);
    out->word[2] = xport_gte_read_data(10);
    result = xport_gte_read_data(11);
    xport_gte_write_data(8, next_scale);
    xport_gte_write_data(9, d);
    xport_gte_write_data(10, high);
    xport_gte_write_data(11, a);
    out->v[3] = (uint16)component;
    out->v[5] = (uint16)result;
    remaining_math_gpf12();
    out->word[3] = xport_gte_read_data(9);
    component = xport_gte_read_data(10);
    out->word[4] = xport_gte_read_data(11);
    out->v[7] = (uint16)component;
    return result;
}

/* GTMAIN.EXE 80070830 */
/* GTOS.EXE 80031A94 */
sint32 race_model_range_index(const uint32 *distance, uint32 count, const uint32 position[3], sint32 divisor)
{
    sint32 denominator = divisor >> 4;
    sint32 quotient = denominator ? 0x01000000 / denominator : -1;
    uint32 a = position[0], b = position[1], c = position[2];
    uint32 index = 0;
    sint64 product;
    xport_gte_write_data(9, (sint32)a >> 14);
    xport_gte_write_data(10, (sint32)b >> 14);
    xport_gte_write_data(11, (sint32)c >> 14);
    remaining_math_square0();
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    product = ((sint32)(a + b + c)) * (sint64)quotient;
    if (!count)
        return -1;
    do
    {
        if ((sint32)((uint64)product >> 12) < (sint32)distance[index])
            return index;
        ++index;
    } while (index < count);
    return -1;
}

/* GTMAIN.EXE 8006B3E0 */
uint32 view_projection_prepare(SCENE_VIEW *view)
{
    projection_prepare(view);
    return view_rectangle_prepare(view);
}

/* GTMAIN.EXE 80078904 */
sint32 race_course_count_get(void)
{
    return system_catalog.course_count;
}

/* GTMAIN.EXE 8006E95C */
sint32 course_name_find(const char *name)
{
    for (uint32 index = 0; index < system_catalog.course_count; ++index)
    {
        if (!strcmp(name, race_course_name_get(index)))
            return index;
    }
    return -1;
}

/* GTMAIN.EXE 8006EAE8 */
const char *course_file_environment(void)
{
    return environment_value_get("course.file");
}

/* GTMAIN.EXE 8006C860 */
void text_flags_set(uint8 flags)
{
    race_text.color = race_text.color & 0xFFFFFF | (flags | 0x64u) << 24;
}

/* GTMAIN.EXE 8006C874 */
uint32 race_text_color_set(uint32 rgb)
{
    race_text.color = race_text.color & 0xFF000000 | rgb & 0xFFFFFF;
    return 0x800C007E;
}

/* GTMAIN.EXE 8006E3D4 */
const COURSE_LIGHTING *course_entry(uint32 index)
{
    return &catalog_course(index)->lighting;
}

/* GTMAIN.EXE 8006EA90 */
const char *race_course_name_get(uint32 index)
{
    return catalog_course(index)->code;
}

/* GTMAIN.EXE 8006EB0C */
/* GTOS.EXE 80031B4C */
/* GTMENU.EXE 800374F0 */
uint32 matrix_bind_packed_negation(const ROTATION *matrix)
{
    uint32 negated = 0 - matrix->word[2];
    uint32 word1 = matrix->word[1], word0 = matrix->word[0];
    uint32 word3 = matrix->word[3], word4 = matrix->word[4];
    uint32 result = negated & 65535;
    word1 = (word1 ^ 0xFFFF0000) + 65536;
    if (result)
        negated += 65536;
    gte_ctc2(word0, 0);
    gte_ctc2(word1, 1);
    gte_ctc2(negated, 2);
    gte_ctc2(word3, 3);
    gte_ctc2(word4, 4);
    return result;
}

/* GTMAIN.EXE 8006EB5C */
/* GTOS.EXE 80031D64 */
/* GTMENU.EXE 80037708 */
uint32 lighting_bind(void)
{
    rotation_load(&geometry_workspace.view.horizontal, 8);
    rotation_load(&geometry_workspace.view.vertical, 16);
    return geometry_workspace.view.vertical.word[4];
}

/* GTMAIN.EXE 8006D24C */
uint32 model_position(sint32 x, sint32 y, sint32 z)
{
    uint32 base_y, base_z, result;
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

/* GTMAIN.EXE 8006C364 */
sint32 resource_pair_value(uint32 key, const MODEL_COLORS *pairs)
{
    for (uint32 i = 0; i < pairs->count; ++i)
    {
        if (key == pairs->entries[i].index)
            return pairs->entries[i].code;
    }
    return 0;
}

/* GTMAIN.EXE 80072210 */
sint32 race_car_count_get(void)
{
    return system_catalog.model_count;
}

/* GTMAIN.EXE 8006E3E8 */
void course_car_filter(uint32 enabled)
{
    if (enabled)
        race_resources.car_offset = race_car_count_get();
    else
        race_resources.car_offset = 0;
}

static uint32 view_asr(uint32 value, uint32 shift)
{
    shift &= 31;
    if (!shift)
        return value;
    return value >> shift | ((value & 0x80000000) ? (~0u << (32 - shift)) : 0u);
}

/* GTMAIN.EXE 80079064 */
sint32 stream_name_find(const char *name)
{
    sint32 count = music_track_count_get(), index;
    if (count <= 0)
        return -1;
    for (index = 0; index < count; ++index)
    {
        const char *candidate = music_code_get(index);
        if (!strcmp(name, candidate))
            return index;
    }
    return -1;
}

CAR_TEXTURE car_texture_view(uint8 *data, uint32 size)
{
    CAR_TEXTURE image;
    if (size < 32864 || ((uintptr)data & 3) || memcmp(data, "@(#)GT-CTEX", 12))
        game_failure("car texture header", size);
    memcpy(&image.colors, data + 14, sizeof(image.colors));
    if (!image.colors || image.colors > 16 || size != 32864 + 512u * image.colors)
        game_failure("car texture palettes", image.colors);
    memcpy(image.tint_masks, data + 32, sizeof(image.tint_masks));
    image.pixels = (uint32 *)(data + 96);
    image.palettes = (uint32 *)(data + 32864);
    return image;
}

/* GTMAIN.EXE 80070EC0 */
/* GTMENU.EXE 80036C24 */
/* GTOS.EXE 8002BC3C */
void texture_page_upload(const CAR_TEXTURE *image, sint32 page)
{
    PSX_RECT rectangle;
    rectangle.x = (sint16)((page & 15u) << 6);
    rectangle.y = (sint16)(view_asr(page, 4) << 8);
    rectangle.w = 64;
    rectangle.h = 256;
    DrawSync(0);
    hd_car_texture(image, page);
    LoadImagePSX(&rectangle, image->pixels);
    DrawSync(0);
}

/* GTMAIN.EXE 80070F24 */
/* GTMENU.EXE 80036C88 */
/* GTOS.EXE 8002BCA0 */
void texture_palette_upload(const CAR_TEXTURE *image, sint32 palette, uint32 index)
{
    PSX_RECT rectangle;
    rectangle.x = (sint16)((palette & 63u) << 4);
    rectangle.y = (sint16)view_asr(palette, 6);
    rectangle.w = 64;
    rectangle.h = 4;
    if (index >= image->colors)
        game_failure("car palette index", index);
    DrawSync(0);
    LoadImagePSX(&rectangle, image->palettes + 128 * index);
    DrawSync(0);
}

/* GTMAIN.EXE 80079250 */
/* GTOS.EXE 800319FC */
/* GTMENU.EXE 800373A0 */
sint32 render_view_bind(const SCENE_VIEW *source)
{
    geometry_workspace.view = *source;
    return source->width;
}

/* GTMAIN.EXE 80070448 */
/* GTMENU.EXE 800331E0 */
/* GTOS.EXE 8002D130 */
uint32 render_view_copy(const SCENE_VIEW *source)
{
    render_view_bind(source);
    return source->inverse.word[4];
}

/* GTMAIN.EXE 80071FA4 */
sint32 projection_prepare(SCENE_VIEW *context)
{
    uint32 right = (uint16)context->right, left = (uint16)context->left;
    uint32 bottom = (uint16)context->bottom, top = (uint16)context->top;
    sint32 numerator, divisor, quotient;
    uint32 depth, result;
    sint64 product;
    context->width = (uint16)(right - left);
    context->height = (uint16)(bottom - top);
    projection_horizontal(context);
    projection_vertical(context);
    numerator = (uint32)context->distance << 13;
    divisor = context->width;
    if (!divisor)
        arithmetic_failure(7);
    if (divisor == -1 && (uint32)numerator == 0x80000000)
        arithmetic_failure(6);
    quotient = numerator / divisor;
    product = (sint64)quotient * quotient;
    depth = (uint16)context->distance;
    context->far_z = 0x7FFF;
    context->near_z = (uint16)(view_asr(((sint16)depth), 1) + 1);
    context->scale = quotient;
    context->scale_squared = (uint32)((uint64)product >> 12);
    /* Preserve LZCS and LZCR through the existing shared runtime */
    xport_gte_write_data(30, quotient);
    result = 31 - xport_gte_read_data(31);
    context->scale_exponent = result;
    return result;
}

/* GTMAIN.EXE 8007178C */
sint32 angle_atan_wide(sint32 x, sint32 y)
{
    uint32 a = x, b = y;
    uint32 magnitude = b ^ view_asr(b, 31) | a ^ view_asr(a, 31);
    sint32 shift;
    /* Preserve LZCS and LZCR through the existing shared runtime */
    xport_gte_write_data(30, magnitude);
    shift = 18 - xport_gte_read_data(31);
    if (shift > 0)
    {
        b = view_asr(b, shift);
        a = view_asr(a, shift);
    }
    return (sint16)angle_atan((sint16)a, (sint16)b);
}

/* GTMAIN.EXE 800704BC */
/* GTOS.EXE 8002D1A4 */
/* GTMENU.EXE 80033254 */
uint32 render_fog_set(uint32 rgb, uint32 near, uint32 far)
{
    uint32 first = rgb << 4 & 0xFF0, second = rgb >> 4 & 0xFF0;
    uint32 third = rgb >> 12 & 0xFF0;
    gte_ctc2(first, 21);
    gte_ctc2(second, 21);
    gte_ctc2(third, 21);
    gte_ctc2(near, 27);
    gte_ctc2(far, 28);
    geometry_workspace.fog_color[0] = first;
    geometry_workspace.fog_color[1] = second;
    geometry_workspace.fog_color[2] = third;
    geometry_workspace.fog_coefficient = (uint16)near;
    geometry_workspace.fog_offset = far;
    return second;
}
