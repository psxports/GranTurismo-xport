#include "batch.h"
#include "psx_spu.h"
#include "psx_gte.h"
#include "game_local_stack.h"
#include <string.h>
#include <stdio.h>

static const uint32 gtos_font_glyphs[4] = { 0x800532CCu, 0x8005574Cu, 0x8005B64Cu, 0x80060F4Cu };
static const uint32 gtos_font_kerning[4] = { 0x8005534Cu, 0x8005B24Cu, 0x80060B4Cu, 0x80066DCCu };

static uint32 gtos_leading_sign_bits(uint32 value)
{
    uint32 count = 0u;
    if (value & 0x80000000u) value = ~value;
    while (count < 32u && !(value & 0x80000000u)) { ++count; value <<= 1u; }
    return count;
}
void gtos_model_transform_identity(uint8 transform[40])
{
    memset(transform, 0, 40u);
    xport_store_le16(transform + 20u, 4096u);
    xport_store_le16(transform + 28u, 4096u);
    xport_store_le16(transform + 36u, 4096u);
}

void gtos_model_rotate_vector(uint32 output[3], const uint8 matrix[20], const uint32 input[3])
{
    uint32 low[3], middle[3], high[3], result[3], i;
    /* Split fixed-point coordinates before GTE rotation to retain their full range */
    for (i = 0u; i < 3u; ++i) {
        low[i] = input[i] & 4095u;
        middle[i] = ((uint32)((sint32)input[i] >> 12)) & 4095u;
        high[i] = (uint32)((sint32)input[i] >> 24);
    }
    gte_SetRotMatrix(matrix);
    gte_lwc2(0u, low[0] | (low[1] << 16u));
    gte_lwc2(1u, low[2]);
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i) result[i] = xport_gte_read_data(9u + i);
    gte_lwc2(0u, middle[0] | (middle[1] << 16u));
    gte_lwc2(1u, middle[2]);
    xport_gte_execute(0x406012u);
    for (i = 0u; i < 3u; ++i) result[i] += xport_gte_read_data(25u + i);
    gte_lwc2(0u, (high[0] & 65535u) | (high[1] << 16u));
    gte_lwc2(1u, high[2]);
    xport_gte_execute(0x406012u);
    for (i = 0u; i < 3u; ++i) output[i] = result[i] + (xport_gte_read_data(25u + i) << 12u);
}

void gtos_model_rotation(uint8 matrix[20], sint32 angle_x, sint32 angle_y, sint32 angle_z)
{
    uint32 table_x = 0x8004FB58u + 2u * ((uint32)angle_x & 4095u);
    uint32 table_y = 0x8004FB58u + 2u * ((uint32)angle_y & 4095u);
    uint32 table_z = 0x8004FB58u + 2u * ((uint32)angle_z & 4095u);
    sint32 sx = (sint16)r_u16(table_x), cx = (sint16)r_u16(table_x + 2048u);
    sint32 sy = (sint16)r_u16(table_y), cy = (sint16)r_u16(table_y + 2048u);
    sint32 sz = (sint16)r_u16(table_z), cz = (sint16)r_u16(table_z + 2048u);
    uint32 first[3], second[3], i;
    /* Use the game's lookup table and original intermediate rounding */
    gte_ctc2((uint32)cx, 0u);
    gte_ctc2((uint16)((sx * -sy) >> 12), 1u);
    gte_ctc2((uint32)cy << 16u, 2u);
    gte_ctc2((uint32)-sx, 3u);
    gte_ctc2((uint32)((cx * -sy) >> 12), 4u);
    gte_lwc2(0u, (uint16)cz);
    gte_lwc2(1u, (uint32)sz);
    xport_gte_execute(0x486012u);
    gte_lwc2(2u, (uint16)-sz);
    gte_lwc2(3u, (uint32)cz);
    for (i = 0u; i < 3u; ++i) first[i] = xport_gte_read_data(9u + i);
    xport_store_le16(matrix + 4u, (uint16)((sx * cy) >> 12));
    xport_store_le16(matrix, (uint16)first[0]);
    xport_store_le16(matrix + 6u, (uint16)first[1]);
    xport_gte_execute(0x48E012u);
    xport_store_le16(matrix + 12u, (uint16)first[2]);
    xport_store_le16(matrix + 10u, (uint16)sy);
    xport_store_le16(matrix + 16u, (uint16)((cx * cy) >> 12));
    for (i = 0u; i < 3u; ++i) second[i] = xport_gte_read_data(9u + i);
    xport_store_le16(matrix + 2u, (uint16)second[0]);
    xport_store_le16(matrix + 8u, (uint16)second[1]);
    xport_store_le16(matrix + 14u, (uint16)second[2]);
}

void gtos_model_transpose(uint8 output[20], const uint8 input[20])
{
    uint32 row, column;
    /* The original same-address branch writes each off-diagonal value back unchanged */
    if (output == input) return;
    for (row = 0u; row < 3u; ++row)
        for (column = 0u; column < 3u; ++column)
            xport_store_le16(output + 6u * row + 2u * column,
                xport_load_le16(input + 6u * column + 2u * row));
}

void gtos_model_multiply(uint8 output[20], const uint8 left[20], const uint8 right[20])
{
    uint32 column, row, results[3][3];
    uint32 packed[5];
    for (column = 0u; column < 5u; ++column) packed[column] = xport_load_le32(right + 4u * column);
    gte_SetRotMatrix(left);
    gte_lwc2(0u, (packed[0] & 65535u) | (packed[1] & 0xFFFF0000u));
    gte_lwc2(1u, packed[3]);
    xport_gte_execute(0x486012u);
    for (row = 0u; row < 3u; ++row) results[0][row] = xport_gte_read_data(9u + row);
    gte_lwc2(0u, (packed[0] >> 16u) | (packed[2] << 16u));
    gte_lwc2(1u, packed[3] >> 16u);
    xport_gte_execute(0x486012u);
    for (row = 0u; row < 3u; ++row) results[1][row] = xport_gte_read_data(9u + row);
    gte_lwc2(0u, (packed[1] & 65535u) | (packed[2] & 0xFFFF0000u));
    gte_lwc2(1u, packed[4]);
    xport_gte_execute(0x486012u);
    for (row = 0u; row < 3u; ++row) results[2][row] = xport_gte_read_data(9u + row);
    for (column = 0u; column < 3u; ++column)
        for (row = 0u; row < 3u; ++row)
            xport_store_le16(output + 6u * row + 2u * column, (uint16)results[column][row]);
}

uint32 sub_8002D798(uint32 context, uint32 model, sint32 roll, sint32 steering, sint32 yaw)
{
    uint32 index;
    FUNCTION_MARKER(0x8002D798, "GTOS.EXE");
    for (index = 0u; index < 4u; ++index) {
        uint32 dimensions = model + ((index & 2u) ? 52u : 48u);
        uint32 position = model + 16u + 8u * index;
        sint32 width = r_s16(dimensions), radius, numerator, scale, offset, x, y, z;
        uint32 angle, spin;
        numerator = (sint32)((uint32)width << 12u);
        radius = r_s16(dimensions + 2u);
        if (!radius) gt_draft_exception(7u);
        scale = numerator / radius;
        angle = (index & 2u) ? 0u : (uint32)steering;
        spin = (uint32)roll;
        if (index & 1u) {
            angle -= 1024u;
            spin = 0u - spin;
        } else angle += 1024u;
        sub_8002CEA4(context + 960u, (sint16)angle, (sint16)yaw, (sint16)spin);
        sub_800381D8(context, scale);
        x = r_s16(position);
        y = r_s16(position + 2u);
        z = r_s16(position + 4u);
        offset = (index & 1u) ? -width >> 1u : width >> 1u;
        sub_80038244(context, x + offset, y, z);
        sub_800382BC(context, (sint32)((uint32)radius << 4u), 0u);
    }
    return 0u;
}

uint32 sub_800382BC(uint32 context, sint32 radius, uint32 kind)
{
    uint32 x, y, z, cx, cy, cz, ax, ay, az, a, b, scale;
    uint32 table, cursor, packet, ordering, words[6], next[6], count, result, index;
    uint32 fourth, flags, sum, first_area, second_area, palette, page, link, old;
    sint32 radius_exponent, exponent, minimum, difference, shift, scale_shift, depth, winding;
    FUNCTION_MARKER(0x800382BC, "GTOS.EXE");
    x = r_u32(context + 940);
    cx = r_u32(context + 44);
    y = r_u32(context + 944);
    z = r_u32(context + 948);
    cy = r_u32(context + 48);
    cz = r_u32(context + 52);
    x -= cx; y -= cy; z -= cz;
    w_u32(context + 268, x);
    w_u32(context + 272, y);
    w_u32(context + 276, z);
    xport_gte_write_data(30, radius);
    radius_exponent = 31 - (sint32)xport_gte_read_data(31);
    ax = (sint32)x < 0 ? 0 - x : x;
    ay = (sint32)y < 0 ? 0 - y : y;
    az = (sint32)z < 0 ? 0 - z : z;
    xport_gte_write_data(30, ax | ay | az);
    exponent = 31 - (sint32)xport_gte_read_data(31);
    minimum = radius_exponent + 1;
    if (exponent < minimum) exponent = minimum;
    difference = exponent - minimum;
    shift = exponent - 13;
    if (shift < 0) shift = 0;
    x = (sint32)x >> (shift & 31);
    y = (sint32)y >> (shift & 31);
    z = (sint32)z >> (shift & 31);
    scale_shift = radius_exponent - 12;
    w_u16(context + 40, shift);
    w_u16(context + 42, difference);
    w_u16(context + 280, x);
    w_u16(context + 282, y);
    w_u16(context + 284, z);
    scale = radius;
    if (scale_shift > 0) scale = (sint32)scale >> (scale_shift & 31);
    else if (scale_shift < 0) scale <<= (0 - (uint32)scale_shift) & 31;
    gtmain_matrix_transpose(psx_addr(context + 248, 20), psx_addr(context + 960, 20));
    gtmain_matrix_scale_gte(psx_addr(context + 248, 20), psx_addr(context + 248, 20), (uint16)(0 - scale));
    gtmain_matrix_rotate_short(psx_addr(context + 56, 8), psx_addr(context + 248, 20), psx_addr(context + 280, 8));
    gtmain_matrix_bind_packed_negation(psx_addr(context + 64, 20));
    xport_gte_write_data(0, r_u32(context + 280));
    xport_gte_write_data(1, r_u32(context + 284));
    xport_gte_execute(0x486012);
    w_u32(context + 84, xport_gte_read_data(9));
    w_u32(context + 88, xport_gte_read_data(10));
    w_u32(context + 92, xport_gte_read_data(11));
    a = r_u32(context + 84); b = r_u32(context + 88);
    gte_ctc2(a, 5);
    a = r_u32(context + 92);
    gte_ctc2(b, 6); gte_ctc2(a, 7);
    gtmain_matrix_multiply(psx_addr(context + 96, 18), psx_addr(context + 64, 20), psx_addr(context + 960, 20));
    gtmain_matrix_scale_gte(psx_addr(context + 96, 18), psx_addr(context + 96, 20), (uint16)scale);
    gtmain_matrix_shift(psx_addr(context + 96, 18), psx_addr(context + 96, 18), difference);
    sub_80031D14(context, context + 96);
    gtmain_lighting_bind(context);
    table = r_u32(0x8006D668 + kind * 4);
    result = table;
    count = r_s16(table);
    cursor = table + 4;
    if (!count) return result;
    ordering = r_u32(context + 928);
    shift = r_u16(context + 40);
    winding = r_s16(context + 908);
    packet = r_u32(0x8007A024);
    for (index = 0; index < 6; ++index) words[index] = r_u32(cursor + index * 4);
    do {
        xport_gte_write_data(0, words[2]); xport_gte_write_data(1, words[3]);
        xport_gte_write_data(2, words[4]); xport_gte_write_data(3, words[5]);
        xport_gte_write_data(4, words[0]); xport_gte_write_data(5, words[1]);
        w_u8(packet + 12, words[1] >> 16); w_u8(packet + 13, words[1] >> 24);
        w_u8(packet + 20, words[3] >> 16); w_u8(packet + 21, words[3] >> 24);
        xport_gte_execute(0x280030);
        for (index = 0; index < 4; ++index) next[index] = r_u32(cursor + 32 + index * 4);
        fourth = r_u32(cursor + 28);
        flags = xport_gte_read_control(31);
        w_u32(packet + 16, xport_gte_read_data(12));
        sum = xport_gte_read_data(17);
        sum += xport_gte_read_data(18);
        sum += xport_gte_read_data(19);
        w_u8(packet + 36, words[5] >> 16); w_u8(packet + 37, words[5] >> 24);
        w_u8(packet + 28, fourth >> 16); w_u8(packet + 29, fourth >> 24);
        xport_gte_execute(0x1400006);
        xport_gte_write_data(0, r_u32(cursor + 24));
        xport_gte_write_data(1, fourth);
        first_area = xport_gte_read_data(24);
        palette = r_u16(context + 936);
        page = r_u16(context + 938);
        xport_gte_execute(0x180001);
        next[4] = r_u32(cursor + 48); next[5] = r_u32(cursor + 52);
        w_u32(packet + 4, 0x2D000000);
        w_u32(packet, 0x09000000);
        w_u16(packet + 14, palette);
        w_u16(packet + 22, page);
        if (!winding) first_area = 0 - first_area;
        result = flags | xport_gte_read_control(31);
        a = xport_gte_read_data(19);
        --count;
        xport_gte_execute(0x1400006);
        sum += a;
        if ((sint32)result >= 0) {
            depth = (sint32)(sum << (shift & 31)) >> 15;
            link = ordering + (depth >= 4096 ? 16380 : (uint32)depth << 2);
            second_area = xport_gte_read_data(24);
            w_u32(packet + 32, xport_gte_read_data(12));
            if (winding) second_area = 0 - second_area;
            result = first_area & second_area;
            w_u32(packet + 8, xport_gte_read_data(13));
            if ((sint32)result >= 0) {
                w_u32(packet + 24, xport_gte_read_data(14));
                result = packet << 8;
                old = r_u8(link);
                old |= r_u8(link + 1) << 8;
                old |= r_u8(link + 2) << 16;
                w_u8(link, packet); w_u8(link + 1, packet >> 8); w_u8(link + 2, packet >> 16);
                w_u8(packet, old); w_u8(packet + 1, old >> 8); w_u8(packet + 2, old >> 16);
                packet += 40;
            }
        }
        cursor += 32;
        for (index = 0; index < 6; ++index) words[index] = next[index];
    } while (count);
    w_u32(0x8007A024, packet);
    return result;
}

void gtos_model_wheel_scale(uint32 context, sint32 scale)
{
    uint32 i;
    /* GPF scales signed IR components by unsigned IR0 with a twelve-bit shift */
    for (i = 0u; i < 3u; ++i) {
        sint32 value = (sint32)(((sint64)(uint16)scale *
            (sint16)r_u16(context + 964u + 6u * i)) >> 12);
        if (value < -32768) value = -32768;
        if (value > 32767) value = 32767;
        w_u16(context + 964u + 6u * i, (uint16)value);
    }
    gtos_model_multiply(psx_addr(context + 960u, 20u), psx_addr(context + 884u, 20u), psx_addr(context + 960u, 20u));
}

uint32 gtos_model_wheel_position(uint32 context, sint32 x, sint32 y, sint32 z)
{
    uint32 vector[3] = { (uint32)x << 4u, (uint32)y << 4u, (uint32)z << 4u }, i;
    for (i = 0u; i < 3u; ++i) w_u32(context + 940u + 4u * i, vector[i]);
    gtos_model_rotate_vector(vector, psx_addr(context + 884u, 20u), vector);
    for (i = 0u; i < 3u; ++i) {
        w_u32(context + 940u + 4u * i, vector[i]);
    }
    for (i = 0u; i < 3u; ++i) w_u32(context + 940u + 4u * i, vector[i] + r_u32(context + 864u + 4u * i));
    return r_u32(context + 944u);
}

sint32 sub_8002D1E8(uint32 context, uint32 levels, uint32 mode)
{
    uint32 dx, dy, dz, x, y, z, base_x, base_y, base_z;
    uint32 ax, ay, az, temporary, metric, range, combined, model, clipping, scale = 4096;
    uint32 a, b, c, flags, xy0, xy1;
    sint32 detail, highest, precision, model_shift, coordinate_shift;
    sint32 x0, x1, y0, y1, z0, z1;
    FUNCTION_MARKER(0x8002D1E8, "GTOS.EXE");
    x = r_u32(context + 864); base_x = r_u32(context + 44);
    y = r_u32(context + 868); z = r_u32(context + 872);
    dx = x - base_x;
    base_y = r_u32(context + 48); base_z = r_u32(context + 52);
    w_u32(context + 268, dx);
    dy = y - base_y; dz = z - base_z;
    w_u32(context + 272, dy); w_u32(context + 276, dz);
    ax = (sint32)dx < 0 ? 0 - dx : dx;
    ay = (sint32)dy < 0 ? 0 - dy : dy;
    az = (sint32)dz < 0 ? 0 - dz : dz;
    if ((sint32)ax < (sint32)ay) { temporary = ax; ax = ay; ay = temporary; }
    if ((sint32)ax < (sint32)az) { temporary = ax; ax = az; az = temporary; }
    if ((sint32)ay < (sint32)az) { temporary = ay; ay = az; az = temporary; }
    metric = ax + (uint32)((sint32)ay >> 1) + (uint32)((sint32)az >> 2);
    range = r_u32(r_u32(context) + 28) << 4;
    detail = gtmain_model_range_index(levels, psx_addr(context + 268, 12), range);
    if (detail == -1) return -1;
    if (mode) detail = mode == 1 ? 0 : 2;
    model = r_u32(levels + 8 + 8 * (uint32)detail);
    ax = (sint32)dx < 0 ? 0 - dx : dx;
    ay = (sint32)dy < 0 ? 0 - dy : dy;
    az = (sint32)dz < 0 ? 0 - dz : dz;
    combined = ax | ay | az;
    xport_gte_write_data(30, combined);
    highest = 31 - (sint32)xport_gte_read_data(31);
    precision = r_s16(model + 76) + 1;
    if (highest < precision) highest = precision;
    model_shift = highest - precision;
    coordinate_shift = highest - 13;
    if (coordinate_shift < 0) coordinate_shift = 0;
    dx = (sint32)dx >> (coordinate_shift & 31);
    dy = (sint32)dy >> (coordinate_shift & 31);
    dz = (sint32)dz >> (coordinate_shift & 31);
    w_u16(context + 40, coordinate_shift); w_u16(context + 42, model_shift);
    w_u16(context + 280, dx); w_u16(context + 282, dy); w_u16(context + 284, dz);
    gtmain_matrix_bind_packed_negation(psx_addr(context + 64, 20));
    xport_gte_write_data(0, r_u32(context + 280));
    xport_gte_write_data(1, r_u32(context + 284));
    xport_gte_execute(0x486012);
    w_u32(context + 84, xport_gte_read_data(9));
    w_u32(context + 88, xport_gte_read_data(10));
    w_u32(context + 92, xport_gte_read_data(11));
    a = r_u32(context + 84); b = r_u32(context + 88);
    gte_ctc2(a, 5); c = r_u32(context + 92); gte_ctc2(b, 6); gte_ctc2(c, 7);
    gtmain_matrix_multiply(psx_addr(context + 948, 18), psx_addr(context + 64, 20), psx_addr(context + 884, 20));
    gtmain_matrix_scale_gte(psx_addr(context + 96, 18), psx_addr(context + 948, 20), scale);
    gtmain_matrix_shift(psx_addr(context + 96, 18), psx_addr(context + 96, 20), model_shift);
    sub_80031D14(context, context + 96);
    gtmain_lighting_bind(context);
    xy0 = r_u32(model + 60); xy1 = r_u32(model + 68);
    z0 = r_s16(model + 64); z1 = r_s16(model + 72);
    x0 = (sint16)xy0; y0 = (sint32)xy0 >> 16;
    x1 = (sint16)xy1; y1 = (sint32)xy1 >> 16;
    w_u16(context + 184, x0); w_u16(context + 186, y0); w_u16(context + 188, z0);
    w_u16(context + 192, x1); w_u16(context + 194, y0); w_u16(context + 196, z0);
    w_u16(context + 200, x0); w_u16(context + 202, y1); w_u16(context + 204, z0);
    w_u16(context + 208, x1); w_u16(context + 210, y1); w_u16(context + 212, z0);
    w_u16(context + 216, x0); w_u16(context + 218, y0); w_u16(context + 220, z1);
    w_u16(context + 224, x1); w_u16(context + 226, y0); w_u16(context + 228, z1);
    w_u16(context + 232, x0); w_u16(context + 234, y1); w_u16(context + 236, z1);
    w_u16(context + 240, x1); w_u16(context + 242, y1); w_u16(context + 244, z1);
    clipping = gtmain_model_bounds_classify(context, psx_addr(context + 184, 72), 8);
    if (clipping & 31) return -1;
    gtmain_matrix_transpose(psx_addr(context + 248, 18), psx_addr(context + 884, 20));
    gtmain_matrix_scale_gte(psx_addr(context + 248, 18), psx_addr(context + 248, 20), 0 - scale);
    gtmain_matrix_rotate_short(psx_addr(context + 56, 8), psx_addr(context + 248, 20), psx_addr(context + 280, 8));
    if (r_u32(context + 912)) {
        sint32 denominator = (sint32)(((sint64)((sint32)range >> 8) * 2560) >> 8);
        sint32 numerator = (uint32)((sint32)metric >> 8) << 12;
        sint32 attenuation, quotient, brightness;
        if (!denominator) gt_draft_failure("GTOS MIPS break 7", 0x8002D5E0);
        if (denominator == -1 && numerator == (sint32)0x80000000)
            gt_draft_failure("GTOS MIPS break 6", 0x8002D5F8);
        quotient = numerator / denominator;
        attenuation = 4096 - r_s16(context + 924);
        if (attenuation < 0) attenuation = 0;
        brightness = (sint32)((uint32)(80 - ((sint32)((uint32)quotient * 80) >> 12)) * (uint32)attenuation) >> 12;
        if (brightness < 0) brightness = 0;
        if (brightness >= 64) brightness = 64;
        temporary = brightness | ((uint32)brightness << 16) | ((uint32)brightness << 8);
        w_u32(context + 968, temporary | 0x26000000); w_u32(context + 972, temporary | 0x2E000000);
        gtmain_matrix_shift(psx_addr(context + 948, 18), psx_addr(context + 948, 20), r_s16(context + 910));
        if (!r_s16(context + 908)) gtmain_matrix_negate_axes(psx_addr(context + 948, 18), psx_addr(context + 948, 20));
        a = r_s16(context + 920); b = r_s16(context + 922);
        gte_ctc2(a, 13); gte_ctc2(b, 14);
        a = r_u32(context + 948); b = r_u32(context + 952);
        gte_ctc2(a, 8); a = r_u32(context + 956); gte_ctc2(b, 9);
        b = r_u32(context + 960); gte_ctc2(a, 10);
        a = r_u32(context + 964); gte_ctc2(b, 11); gte_ctc2(a, 12);
    }
    a = r_u32(context + 96); b = r_u32(context + 100);
    gte_ctc2(a, 0); a = r_u32(context + 104); gte_ctc2(b, 1);
    b = r_u32(context + 108); gte_ctc2(a, 2);
    a = r_u32(context + 112); gte_ctc2(b, 3); gte_ctc2(a, 4);
    w_u32(context + 936, model);
    a = r_u32(model); flags = r_u32(0x8007A024);
    w_u32(context + 940, a); a = r_u32(model + 4); w_u32(context + 944, a);
    w_u32(context + 932, flags);
    if ((clipping >> 16) & 63) sub_80033DDC(model, context);
    else gtos_model_polygons(model, context);
    flags = r_u32(context + 932); w_u32(0x8007A024, flags);
    return detail;
}

uint32 gtos_model_bind_geometry_rotation(uint32 context, const uint8 matrix[20])
{
    PsxGteSnapshot state;
    uint32 cells[9], i, result;
    gtos_model_geometry_rotation(matrix);
    psx_gte_snapshot(&state);
    for (i = 0u; i < 9u; ++i) cells[i] = (uint16)state.rotation.m[i / 3u][i % 3u];
    for (i = 0u; i < 4u; ++i)
        w_u32(context + 96u + 4u * i, cells[2u * i] | (cells[2u * i + 1u] << 16u));
    result = (uint32)(sint32)(sint16)cells[8];
    w_u32(context + 112u, result);
    return result;
}

uint32 gtos_model_clip_points(uint32 context, uint32 points, uint32 count)
{
    uint32 any = 0u, all = 0xFFFFFFFFu, screen_all = 0xFFFFFFFFu;
    uint32 near = r_u16(context + 8u), i;
    sint32 width = (sint16)r_u16(context + 4u), height = (sint16)r_u16(context + 6u);
    gte_lwc2(0u, r_u32(points)); gte_lwc2(1u, r_u32(points + 4u));
    xport_gte_execute(0x180001u);
    for (i = 0u; i < count; ++i) {
        PsxGteSnapshot state;
        uint32 next_xy = r_u32(points + 8u), next_z = r_u32(points + 12u);
        uint32 x = xport_gte_read_data(9u), y = xport_gte_read_data(10u);
        uint32 z = xport_gte_read_data(11u), screen = xport_gte_read_data(14u), bits, screen_bits = 0u;
        sint32 sx = (sint16)screen, sy = (sint16)(screen >> 16u);
        psx_gte_snapshot(&state);
        points += 8u;
        xport_gte_execute(0x4BE012u);
        gte_lwc2(2u, (x & 65535u) | (y << 16u)); gte_lwc2(3u, z);
        gte_lwc2(0u, next_xy); gte_lwc2(1u, next_z);
        bits = (z - near) >> 31u;
        if ((sint32)xport_gte_read_data(9u) < 0) bits |= 2u;
        if ((sint32)xport_gte_read_data(10u) < 0) bits |= 4u;
        xport_gte_execute(0x4CE012u);
        if ((sint32)state.flag < 0) bits |= 32u;
        if ((sint32)xport_gte_read_data(9u) < 0) bits |= 8u;
        if ((sint32)xport_gte_read_data(10u) < 0) bits |= 16u;
        xport_gte_execute(0x180001u);
        if (sx < 0) screen_bits |= 2u;
        if (sx >= width) screen_bits |= 4u;
        if (sy < 0) screen_bits |= 8u;
        if (sy >= height) screen_bits |= 16u;
        if ((sint32)state.flag < 0) screen_bits = 0u;
        any |= bits; all &= bits; screen_all &= screen_bits;
    }
    return all | screen_all | (any << 16u);
}

void gtos_model_clip_planes(uint32 context)
{
    uint32 i;
    for (i = 0u; i < 5u; ++i) gte_ctc2(r_u32(context + 116u + 4u * i), 8u + i);
    for (i = 0u; i < 5u; ++i) gte_ctc2(r_u32(context + 136u + 4u * i), 16u + i);
}

uint32 gtos_model_rotate_short(uint8 output[8], const uint8 matrix[20], const uint8 vector[8])
{
    uint32 y;
    gte_SetRotMatrix(matrix);
    gte_lwc2(0u, xport_load_le32(vector));
    gte_lwc2(1u, xport_load_le32(vector + 4u));
    xport_gte_execute(0x486012u);
    xport_store_le32(output, xport_gte_read_data(9u));
    y = xport_gte_read_data(10u);
    xport_store_le32(output + 4u, xport_gte_read_data(11u));
    xport_store_le16(output + 2u, (uint16)y);
    return y;
}

sint32 gtos_model_select_detail(uint32 levels, const uint32 displacement[3], sint32 range)
{
    sint32 divisor = range >> 4, reciprocal, distance;
    uint32 sum, index, count;
    if (!divisor) {
        gt_draft_unresolved_call(0x80031A94u, levels, (uint32)range, 0u, 0u, 0u, 0u, 0u, 0u);
        return -1;
    }
    reciprocal = 16777216 / divisor;
    sum = 0u;
    /* SQR uses the signed low halfword of each shifted input without scaling */
    for (index = 0u; index < 3u; ++index) {
        sint32 coordinate = (sint16)((sint32)displacement[index] >> 14);
        sum += (uint32)(coordinate * coordinate);
    }
    distance = (sint32)(((sint64)(sint32)sum * reciprocal) >> 12);
    count = r_u16(levels);
    for (index = 0u; index < count; ++index)
        if (distance < (sint32)r_u32(levels + 4u + 8u * index)) return (sint32)index;
    return -1;
}

void gtos_model_geometry_rotation(const uint8 matrix[20])
{
    uint32 words[5], i;
    for (i = 0u; i < 5u; ++i) words[i] = xport_load_le32(matrix + 4u * i);
    words[1] = (words[1] ^ 0xFFFF0000u) + 65536u;
    words[2] = 0u - words[2];
    if (words[2] & 65535u) words[2] += 65536u;
    for (i = 0u; i < 5u; ++i) gte_ctc2(words[i], i);
}

uint32 gtos_model_scale(uint8 output[20], const uint8 input[20], sint32 scale)
{
    uint32 column, row, result = 0u;
    uint32 commands[3] = { 0x486012u, 0x48E012u, 0x496012u };
    gte_SetRotMatrix(input);
    gte_lwc2(0u, (uint16)scale); gte_lwc2(1u, 0u);
    gte_lwc2(2u, (uint32)(uint16)scale << 16u); gte_lwc2(3u, 0u);
    gte_lwc2(4u, 0u); gte_lwc2(5u, (uint16)scale);
    for (column = 0u; column < 3u; ++column) {
        xport_gte_execute(commands[column]);
        for (row = 0u; row < 3u; ++row) {
            uint32 value = xport_gte_read_data(9u + row);
            xport_store_le16(output + 6u * row + 2u * column, (uint16)value);
            if (column == 2u && row == 0u) result = value;
        }
    }
    return result;
}

void gtos_model_shift(uint8 output[20], const uint8 input[20], sint32 shift)
{
    sint32 values[9];
    uint32 i, count = (shift < 0 ? 0u - (uint32)shift : (uint32)shift) & 31u;
    if (!shift && output == input) return;
    for (i = 0u; i < 9u; ++i) values[i] = (sint16)xport_load_le16(input + 2u * i);
    for (i = 0u; i < 9u; ++i) {
        uint32 value = shift < 0 ? (uint32)values[i] << count : (uint32)(values[i] >> count);
        xport_store_le16(output + 2u * i, (uint16)value);
    }
}

uint32 gtos_model_reflect(uint8 output[20], const uint8 input[20])
{
    uint32 middle, reflected, result;
    if (output != input) {
        xport_store_le32(output, xport_load_le32(input));
        xport_store_le32(output + 12u, xport_load_le32(input + 12u));
        xport_store_le32(output + 16u, xport_load_le32(input + 16u));
    }
    middle = xport_load_le32(input + 8u);
    result = (xport_load_le32(input + 4u) ^ 0xFFFF0000u) + 65536u;
    reflected = 0u - middle;
    if (reflected & 65535u) reflected += 65536u;
    xport_store_le32(output + 8u, reflected);
    xport_store_le32(output + 4u, result);
    return result;
}

uint32 gtos_model_reflected_rotation(const uint8 matrix[20])
{
    uint32 middle, result;
    gte_ctc2(xport_load_le32(matrix), 0u);
    gte_ctc2((xport_load_le32(matrix + 4u) ^ 0xFFFF0000u) + 65536u, 1u);
    middle = xport_load_le32(matrix + 8u);
    result = ((0u - middle) & 65535u) | ((0u - (middle >> 16u)) << 16u);
    gte_ctc2(result, 2u);
    gte_ctc2(xport_load_le32(matrix + 12u), 3u);
    gte_ctc2(xport_load_le32(matrix + 16u), 4u);
    return result;
}

void gtos_model_depth_cue(uint32 context, uint32 color, sint32 coefficient, uint32 offset)
{
    uint32 red = (color << 4u) & 0xFF0u, green = (color >> 4u) & 0xFF0u;
    uint32 blue = (color >> 12u) & 0xFF0u;
    /* Preserve the three writes to control register 21 from the original function */
    gte_ctc2(red, 21u); gte_ctc2(green, 21u); gte_ctc2(blue, 21u);
    gte_ctc2((uint32)coefficient, 27u); gte_ctc2(offset, 28u);
    w_u32(context + 12u, red); w_u32(context + 16u, green); w_u32(context + 20u, blue);
    w_u16(context + 34u, coefficient); w_u32(context + 36u, offset);
}

void gtos_model_camera_bind(uint32 context, uint32 camera)
{
    uint32 i;
    w_u32(context, camera);
    for (i = 0u; i < 10u; ++i) w_u32(context + 116u + 4u * i, r_u32(camera + 76u + 4u * i));
    w_u16(context + 8u, r_u16(camera + 116u));
    w_u16(context + 10u, r_u16(camera + 118u));
    w_u32(context + 24u, (uint32)(sint32)(sint16)r_u16(camera + 8u) << 16u);
    w_u32(context + 28u, (uint32)(sint32)(sint16)r_u16(camera + 10u) << 16u);
    w_u16(context + 32u, r_u16(camera + 12u));
    w_u16(context + 4u, r_u16(camera + 18u));
    w_u16(context + 6u, r_u16(camera + 20u));
}

void gtos_model_camera_context(uint32 context, uint32 camera)
{
    uint32 i;
    gtos_model_camera_bind(context, camera);
    for (i = 0u; i < 3u; ++i) w_u32(context + 44u + 4u * i, r_u32(camera + 120u + 4u * i));
    for (i = 0u; i < 5u; ++i) w_u32(context + 64u + 4u * i, r_u32(camera + 160u + 4u * i));
}

void gtos_model_screen_bounds(uint8 *camera)
{
    sint32 x0 = (sint16)xport_load_le16(camera), y0 = (sint16)xport_load_le16(camera + 2u);
    sint32 x1 = (sint16)xport_load_le16(camera + 4u), y1 = (sint16)xport_load_le16(camera + 6u);
    sint32 center_x = (sint16)xport_load_le16(camera + 8u), center_y = (sint16)xport_load_le16(camera + 10u);
    sint32 distance = (sint16)xport_load_le16(camera + 12u);
    sint32 left, right, top, bottom;
    if (!distance) {
        gt_draft_unresolved_call(0x8003160Cu, (uint32)x0, (uint32)y0, (uint32)x1,
            (uint32)y1, (uint32)center_x, (uint32)center_y, 0u, 0u);
        return;
    }
    left = (sint32)((uint32)(x0 - center_x) << 12u) / distance;
    right = (sint32)((uint32)(x1 - center_x) << 12u) / distance;
    top = (sint32)((uint32)(center_y - y0) << 12u) / distance;
    bottom = (sint32)((uint32)(center_y - y1) << 12u) / distance;
    xport_store_le16(camera + 46u, (uint16)y0);
    xport_store_le16(camera + 48u, (uint16)x1);
    xport_store_le16(camera + 50u, (uint16)y0);
    xport_store_le16(camera + 52u, (uint16)x0);
    xport_store_le16(camera + 54u, (uint16)y1);
    xport_store_le16(camera + 56u, (uint16)x1);
    xport_store_le16(camera + 58u, (uint16)y1);
    xport_store_le16(camera + 44u, (uint16)x0);
    xport_store_le16(camera + 36u, (uint16)left);
    xport_store_le16(camera + 40u, (uint16)right);
    xport_store_le16(camera + 38u, (uint16)top);
    xport_store_le16(camera + 42u, (uint16)bottom);
    xport_store_le16(camera + 60u, (uint16)x0);
    xport_store_le16(camera + 66u, (uint16)y0);
    xport_store_le16(camera + 68u, (uint16)x1);
    xport_store_le16(camera + 74u, (uint16)y1);
}

uint32 sub_8003A5C0(uint32 value, uint32 fractional_bits)
{
    uint32 digits = 16, root = 0, trial = 0, remainder = 0, i;
    FUNCTION_MARKER(0x8003A5C0, "GTOS.EXE");
    if (!value) return 0;
    if ((sint32)value >= 0) {
        xport_gte_write_data(30, value);
        digits = (((31 - xport_gte_read_data(31)) & ~1) + 2) >> 1;
    }
    value <<= (32 - 2 * digits) & 31;
    for (i = 0; i < digits; ++i) {
        uint32 candidate;
        root <<= 1;
        remainder = (remainder << 2) | (value >> 30);
        trial <<= 1;
        candidate = trial + 1;
        remainder -= candidate;
        value <<= 2;
        if ((sint32)remainder < 0) remainder += candidate;
        else { ++root; trial = candidate + 1; }
    }
    for (i = 0; i < fractional_bits; ++i) {
        uint32 candidate;
        remainder <<= 2;
        trial <<= 1;
        candidate = trial + 1;
        remainder -= candidate;
        root <<= 1;
        if ((sint32)remainder < 0) remainder += candidate;
        else { ++root; trial = candidate + 1; }
    }
    return root;
}

uint32 sub_8003A49C(sint16 output[2], const sint16 input[2])
{
    sint32 x = input[0], y = input[1];
    uint32 length = 0;
    FUNCTION_MARKER(0x8003A49C, "GTOS.EXE");
    if (x || y) {
        sint32 ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
        sint32 maximum = ax >= ay ? ax : ay, numerator, divisor;
        while (maximum < 4096) { maximum *= 2; x *= 2; y *= 2; }
        length = sub_8003A5C0((uint32)x * (uint32)x + (uint32)y * (uint32)y, 0);
        divisor = (sint32)length;
        numerator = (sint32)((uint32)x << 12);
        if (!divisor) gt_draft_exception(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000) gt_draft_exception(6);
        x = numerator / divisor;
        numerator = (sint32)((uint32)y << 12);
        if (!divisor) gt_draft_exception(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000) gt_draft_exception(6);
        y = numerator / divisor;
    }
    output[0] = (sint16)x; output[1] = (sint16)y;
    return length;
}

static void gtos_model_camera_planes(uint8 *camera, uint32 vertical)
{
    uint32 axis = vertical ? 2u : 0u, base = vertical ? 96u : 76u;
    sint32 first = (sint16)xport_load_le16(camera + axis);
    sint32 last = (sint16)xport_load_le16(camera + axis + 4u);
    sint32 center = (sint16)xport_load_le16(camera + axis + 8u);
    sint32 margin = (sint16)xport_load_le16(camera + (vertical ? 16u : 14u));
    sint16 vector[2];
    sint16 distance = (sint16)xport_load_le16(camera + 12u);
    vector[0] = (sint16)(first - center - margin); vector[1] = distance;
    sub_8003A49C(vector, vector);
    xport_store_le16(camera + base, vertical ? 0u : (uint16)vector[1]);
    xport_store_le16(camera + base + 2u, vertical ? (uint16)vector[1] : 0u);
    xport_store_le16(camera + base + 4u, (uint16)-vector[0]);
    vector[0] = (sint16)(last - center + margin); vector[1] = distance;
    sub_8003A49C(vector, vector);
    xport_store_le16(camera + base + 6u, vertical ? 0u : (uint16)-vector[1]);
    xport_store_le16(camera + base + 8u, vertical ? (uint16)-vector[1] : 0u);
    xport_store_le16(camera + base + 10u, (uint16)vector[0]);
    xport_store_le16(camera + base + 12u, 0u);
    xport_store_le16(camera + base + 14u, 0u);
    xport_store_le16(camera + base + 16u, vertical ? (uint16)-4096 : 4096u);
}

void gtos_model_camera_initialize(uint8 *camera)
{
    sint32 width, distance, coefficient;
    xport_store_le16(camera + 18u, (uint16)(xport_load_le16(camera + 4u) - xport_load_le16(camera)));
    xport_store_le16(camera + 20u, (uint16)(xport_load_le16(camera + 6u) - xport_load_le16(camera + 2u)));
    gtos_model_camera_planes(camera, 0u);
    gtos_model_camera_planes(camera, 1u);
    width = (sint16)xport_load_le16(camera + 18u);
    distance = (sint16)xport_load_le16(camera + 12u);
    if (!width) {
        gt_draft_unresolved_call(0x80031524u, (uint32)distance, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        return;
    }
    coefficient = (sint32)((uint32)distance << 13u) / width;
    xport_store_le16(camera + 118u, 32767u);
    xport_store_le16(camera + 116u, (uint16)((distance >> 1) + 1));
    xport_store_le32(camera + 24u, (uint32)coefficient);
    xport_store_le32(camera + 28u, (uint32)(((long long)coefficient * coefficient) >> 12));
    xport_store_le32(camera + 32u, 31u - gtos_leading_sign_bits((uint32)coefficient));
    gtos_model_screen_bounds(camera);
}

sint32 sub_80038F60(sint16 value)
{
    FUNCTION_MARKER(0x80038F60, "GTOS.EXE");
    if (value < -4095) return -1024;
    if (value >= 4096) return 1024;
    if (value < 0) return (sint16)(0 - r_u16(0x8006F698 + 2 * (uint32)-value));
    return r_s16(0x8006F698 + 2 * (uint32)value);
}

sint32 sub_80038FE4(sint16 y, sint16 x)
{
    sint32 ax, ay, ratio, offset, sign, angle;
    uint32 quadrant;
    FUNCTION_MARKER(0x80038FE4, "GTOS.EXE");
    if (!(x | y)) return 0;
    ax = x < 0 ? -x : x; ay = y < 0 ? -y : y;
    ratio = ax < ay ? (ax << 12) / ay : (ay << 12) / ax;
    quadrant = (y < 0 ? 4 : 0) | (x < 0 ? 2 : 0) | (ax < ay ? 1 : 0);
    offset = r_s16(0x8006F688 + 2 * quadrant);
    sign = r_s8(0x8006F680 + quadrant);
    angle = r_s16(0x8007169C + 2 * (uint32)ratio);
    return (sint16)((angle ^ sign) + offset);
}

void gtos_model_camera_orientation(uint8 *camera, const uint8 *adjustment)
{
    uint8 *matrix = camera + 140u;
    sint32 component = (sint16)xport_load_le16(matrix + 14u), roll = 0, yaw;
    sint32 magnitude = component < 0 ? -component : component;
    sint32 cosine = magnitude < 4096 ? (sint16)r_u16(0x8006D67Cu + 2u * (uint32)magnitude) : 0;
    xport_store_le16(camera + 132u, (uint16)sub_80038F60((sint16)xport_load_le16(matrix + 10u)));
    if (cosine) {
        roll = sub_80038FE4((sint16)xport_load_le16(matrix + 6u), (sint16)xport_load_le16(matrix + 8u));
        yaw = sub_80038FE4((sint16)xport_load_le16(matrix + 4u), (sint16)xport_load_le16(matrix + 16u));
    } else {
        yaw = sub_80038FE4((sint16)-xport_load_le16(matrix + 2u), (sint16)-xport_load_le16(matrix + 14u));
    }
    xport_store_le16(camera + 134u, (uint16)yaw);
    xport_store_le16(camera + 136u, (uint16)roll);
    gtos_model_transpose(camera + 160u, matrix);
    if (adjustment) gtos_model_multiply(camera + 160u, adjustment, camera + 160u);
}

static void gtos_packet_link(uint32 tag, uint32 packet)
{
    uint32 previous = r_u32(tag) & 0xFFFFFFu;
    w_u32(tag, (r_u32(tag) & 0xFF000000u) | (packet & 0xFFFFFFu));
    w_u32(packet, (r_u32(packet) & 0xFF000000u) | previous);
}

void gtos_menu_font(uint32 font, uint32 flags, uint32 color)
{
    static const uint16 heights[4] = { 6u, 8u, 12u, 24u };
    if (font < 4u) {
        w_u32(0x80079FF0u, gtos_font_glyphs[font]);
        w_u32(0x80079FF4u, gtos_font_kerning[font]);
        w_u16(0x8007A008u, r_u16(0x80079FF8u) + 64u * font);
        w_u16(0x8007A00Au, font);
        w_u16(0x8007A00Eu, heights[font]);
    }
    w_u8(0x80079FFFu, flags | 0x64u);
    w_u8(0x80079FFCu, color);
    w_u8(0x80079FFDu, color >> 8u);
    w_u8(0x80079FFEu, color >> 16u);
}

static uint32 gtos_font_advance(uint32 metrics, uint32 kerning, uint32 character, uint32 next)
{
    uint32 table = r_u32(kerning + 4u * character);
    uint32 packed = r_u32(table + ((next >> 1u) & 0x7Cu));
    return 1u + r_u8(metrics + 8u * character + 6u) - ((packed >> (4u * (next & 7u))) & 15u);
}

uint32 gtos_menu_text_width(uint32 font, uint32 text)
{
    uint32 width = 0u, character;
    if (font >= 4u) return 0u;
    while ((character = r_u8(text)) != 0u) {
        ++text;
        width += gtos_font_advance(gtos_font_glyphs[font], gtos_font_kerning[font], character,
            (uint32)(sint32)(sint8)r_u8(text));
    }
    return width;
}

static void gtos_menu_text_spacing(uint32 tag, sint32 x, sint32 y, uint32 text, uint32 spacing)
{
    uint32 packet = r_u32(0x8007A024u), mode_packet = packet;
    uint32 metrics = r_u32(0x80079FF0u), kerning = r_u32(0x80079FF4u), character;
    w_u32(packet, 0x01000000u);
    w_u32(packet + 4u, 0xE1000000u | r_u16(0x80079FFAu) | (r_u32(0x1F801814u) & 0x600u));
    gtos_packet_link(tag, packet);
    packet += 8u;
    while ((character = r_u8(text)) != 0u) {
        uint32 glyph = metrics + 8u * character, height = r_u8(glyph + 3u);
        if (height) {
            w_u32(packet, 0x04000000u);
            w_u32(packet + 4u, r_u32(0x80079FFCu));
            w_u16(packet + 8u, (uint32)x);
            w_u16(packet + 10u, (uint32)y + r_u8(glyph + 5u) - 4u);
            w_u16(packet + 12u, r_u16(glyph));
            w_u16(packet + 14u, r_u16(0x8007A008u));
            w_u16(packet + 16u, r_u8(glyph + 2u));
            w_u16(packet + 18u, height);
            gtos_packet_link(mode_packet, packet);
            packet += 20u;
        }
        ++text;
        x = (sint32)((uint32)x + gtos_font_advance(metrics, kerning, character,
            (uint32)(sint32)(sint8)r_u8(text)) - 1u + spacing);
    }
    w_u32(0x8007A024u, packet);
}

void gtos_menu_text(uint32 tag, sint32 x, sint32 y, uint32 text)
{
    gtos_menu_text_spacing(tag, x, y, text, 1u);
}

uint32 sub_8002A050(uint32 ordering, uint32 corners, uint32 color)
{
    uint32 first, second, packet, reverse_x, reverse_y, lane, mask, next;
    sint32 x0, y0, x1, y1;
    FUNCTION_MARKER(0x8002A050, "GTOS.EXE");
    first = r_u32(corners);
    second = r_u32(corners + 4);
    x0 = (sint16)first;
    y0 = (sint32)first >> 16;
    x1 = (sint16)second;
    y1 = (sint32)second >> 16;
    reverse_y = y1 < y0;
    if (reverse_y) ++y0;
    else ++y1;
    packet = r_u32(0x8007A024);
    w_u32(packet, 0x05000000);
    reverse_x = x1 < x0;
    if (reverse_x) ++x0;
    else ++x1;
    w_u32(packet + 4, color ^ 0x29000000);
    w_u16(packet + 8, x0);
    w_u16(packet + 10, y0);
    w_u16(packet + 12, x1);
    w_u16(packet + 14, y0);
    w_u16(packet + 16, x0);
    w_u16(packet + 18, y1);
    w_u16(packet + 20, x1);
    w_u16(packet + 22, y1);
    lane = (ordering + 2) & 3;
    mask = (1u << (lane + 1)) - 1;
    next = ((uint32)x1 & (0x00FFFFFFu >> (lane * 8))) |
        (r_masked_u32((ordering + 2) & ~3u, mask) << ((3 - lane) * 8));
    w_masked_u32((ordering + 2) & ~3u, (packet << 8) >> ((3 - lane) * 8), mask);
    w_masked_u32(packet, next >> 8, 7);
    w_u32(0x8007A024, packet + 24);
    return packet;
}

void gtos_menu_rectangle(uint32 tag, sint32 x0, sint32 y0, sint32 x1, sint32 y1, uint32 color)
{
    GT_LOCAL_STACK_FRAME frame = gtos_local_stack_push(0x20, 0x8002A050);
    uint32 corners = frame.address + 0x10;
    w_u32(corners, ((uint32)x0 & 0xFFFF) | ((uint32)y0 << 16));
    w_u32(corners + 4, ((uint32)x1 & 0xFFFF) | ((uint32)y1 << 16));
    sub_8002A050(tag, corners, color);
    gtos_local_stack_pop(frame);
}

void gtos_menu_outline(uint32 tag, sint32 x0, sint32 y0, sint32 x1, sint32 y1, uint32 color)
{
    uint32 first = r_u32(0x8007A024u), packet = first, count, i;
    sint32 coordinates[4][4], temporary;
    x0 = (sint16)x0; x1 = (sint16)x1;
    y0 = (sint16)y0; y1 = (sint16)y1;
    if (x1 < x0) { temporary = x0; x0 = x1; x1 = temporary; }
    if (y1 < y0) { temporary = y0; y0 = y1; y1 = temporary; }
    coordinates[0][0] = x0; coordinates[0][1] = y0;
    coordinates[0][2] = x1; coordinates[0][3] = y1;
    count = 1u;
    if (x0 != x1 && y0 != y1) {
        coordinates[0][3] = y0;
        coordinates[1][0] = x0; coordinates[1][1] = y1;
        coordinates[1][2] = x1; coordinates[1][3] = y1;
        count = 2u;
        if (y1 - y0 >= 2) {
            coordinates[2][0] = x0; coordinates[2][1] = y0 + 1;
            coordinates[2][2] = x0; coordinates[2][3] = y1 - 1;
            coordinates[3][0] = x1; coordinates[3][1] = y0 + 1;
            coordinates[3][2] = x1; coordinates[3][3] = y1 - 1;
            count = 4u;
        }
    }
    /* Keep the original top, bottom, left and right packet chain */
    for (i = 0u; i < count; ++i, packet += 16u) {
        uint32 next = i + 1u < count ? packet + 16u : r_u32(tag);
        w_u32(packet, 0x03000000u | (next & 0xFFFFFFu));
        w_u32(packet + 4u, color ^ 0x41000000u);
        w_u16(packet + 8u, coordinates[i][0]);
        w_u16(packet + 10u, coordinates[i][1]);
        w_u16(packet + 12u, coordinates[i][2]);
        w_u16(packet + 14u, coordinates[i][3]);
    }
    w_u32(tag, (r_u32(tag) & 0xFF000000u) | (first & 0xFFFFFFu));
    w_u32(0x8007A024u, packet);
}

void gtos_menu_clip(uint32 tag, uint32 offset, uint32 top_left, uint32 bottom_right)
{
    uint32 packet = r_u32(0x8007A024u);
    w_u32(packet, 0x03000000u);
    w_u32(packet + 4u, top_left | 0xE3000000u);
    w_u32(packet + 8u, bottom_right | 0xE4000000u);
    w_u32(packet + 12u, offset | 0xE5000000u);
    gtos_packet_link(tag, packet);
    w_u32(0x8007A024u, packet + 16u);
}

uint32 sub_80013CBC(uint32 index, sint32 intensity)
{
    uint32 address, red_product, green_product, blue_product;
    uint32 red, green, blue;
    FUNCTION_MARKER(0x80013CBC, "GTOS.EXE");
    address = 0x8004DBB0 + index * 3;
    red_product = (uint32)intensity * r_u8(address);
    green_product = (uint32)intensity * r_u8(address + 1);
    blue_product = (uint32)intensity * r_u8(address + 2);
    red = (uint8)((sint32)red_product / 255);
    green = (uint8)((sint32)green_product / 255);
    blue = (uint8)((sint32)blue_product / 255);
    return red | (green << 8) | (blue << 16);
}

static void gtos_menu_sprite(uint32 tag, uint32 xy, uint32 uv_clut, uint32 size, uint32 color)
{
    uint32 packet = r_u32(0x8007A024u);
    w_u32(packet, 0x04000000u);
    w_u32(packet + 4u, color ^ 0x65000000u);
    w_u32(packet + 8u, xy);
    w_u32(packet + 12u, uv_clut);
    w_u32(packet + 16u, size);
    gtos_packet_link(tag, packet);
    w_u32(0x8007A024u, packet + 20u);
}

static void gtos_menu_draw_mode(uint32 tag, uint32 mode)
{
    uint32 packet = r_u32(0x8007A024u);
    w_u32(packet, 0x01000000u);
    w_u32(packet + 4u, 0xE1000000u | (mode & 65535u));
    gtos_packet_link(tag, packet);
    w_u32(0x8007A024u, packet + 8u);
}

typedef struct GTOSListDrawOutput {
    sint16 offset;
    sint8 items[24];
    uint8 intensity[24];
    sint16 x[24], y[24];
} GTOSListDrawOutput;

uint32 sub_8001F314(uint32 ordering, uint32 descriptor, sint32 x, sint32 y,
    sint32 intensity, uint32 color_flag, uint32 reverse, uint32 lower_title)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 step, offset, fade, outline_intensity;
    sint16 left, middle_left, right;
    uint32 center, center16, text, width, title_y, text_y, corners, color, result;
    FUNCTION_MARKER(0x8001F314, "GTOS.EXE");
    frame = gtos_local_stack_push(0x18, 0x8001F314);
    corners = frame.address + 0x10;
    step = r_s8(descriptor + 13);
    if (step > 0) w_u8(descriptor + 13, step - 1);
    step = r_s8(descriptor + 13);
    offset = 160 * step / 12;
    center = reverse ? (uint32)x - (uint32)offset : (uint32)x + (uint32)offset;
    step = r_s8(descriptor + 13);
    fade = (sint32)((uint32)(intensity >> 1) * (uint32)(12 - step)) / 12;
    sub_8002B544(gtmain_menu_gray(fade));
    sub_8002B460(1);
    sub_8002B530(0);
    text = r_u32(descriptor);
    width = sub_8002B5D0(1, text);
    title_y = (sint16)y + (lower_title ? 20 : -12);
    center16 = (sint16)center;
    sub_8002B6E0(ordering, center16 - (uint32)((sint32)width >> 1), title_y, text);
    left = center - 96;
    middle_left = center - 1;
    text = r_u32(descriptor + 4);
    right = center + 95;
    width = sub_8002B5D0(1, text);
    text_y = (sint16)y + 3;
    sub_8002B6E0(ordering, center16 - (uint32)((sint32)(width + 96) >> 1), text_y, text);
    text = r_u32(descriptor + 8);
    width = sub_8002B5D0(1, text);
    sub_8002B6E0(ordering, center16 + (uint32)((sint32)(96 - width) >> 1), text_y, text);
    outline_intensity = (sint32)((uint32)fade * 51) >> 7;
    w_u16(corners, left);
    w_u16(corners + 2, y);
    w_u16(corners + 4, middle_left);
    w_u16(corners + 6, (uint32)y + 15);
    color = gtmain_menu_gray(outline_intensity);
    sub_8002CB00(ordering, corners, color);
    w_u16(corners, center);
    w_u16(corners + 2, y);
    w_u16(corners + 4, right);
    w_u16(corners + 6, (uint32)y + 15);
    color = gtmain_menu_gray(outline_intensity);
    sub_8002CB00(ordering, corners, color);
    if (!r_s8(descriptor + 13)) {
        if (r_s8(descriptor + 12)) {
            w_u16(corners, center);
            w_u16(corners + 4, right);
        } else {
            w_u16(corners, left);
            w_u16(corners + 4, middle_left);
        }
        w_u16(corners + 2, y);
        w_u16(corners + 6, (uint32)y + 15);
        color = sub_80013F2C(2, intensity) & 255;
        if (color_flag == 1) color <<= 16;
        sub_8002A050(ordering, corners, color);
    }
    w_u16(corners, center - 96);
    w_u16(corners + 2, y);
    w_u16(corners + 4, center + 95);
    w_u16(corners + 6, (uint32)y + 15);
    sub_8002A050(ordering, corners, 0x02000000);
    result = sub_8002A00C(ordering, 512);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_80013E60(sint32 intensity)
{
    uint32 address, red_product, green_product, blue_product;
    uint32 red, green, blue;
    FUNCTION_MARKER(0x80013E60, "GTOS.EXE");
    address = 0x8004DC30 + (uint32)r_s8(0x8004DC70) * 3;
    red_product = (uint32)intensity * r_u8(address);
    green_product = (uint32)intensity * r_u8(address + 1);
    blue_product = (uint32)intensity * r_u8(address + 2);
    red = (uint8)((sint32)red_product / 255);
    green = (uint8)((sint32)green_product / 255);
    blue = (uint8)((sint32)blue_product / 255);
    return red | (green << 8) | (blue << 16);
}

static void gtos_menu_arrow(uint32 tag, sint32 x, sint32 y, uint32 color, uint32 down)
{
    if (down) sub_8001EDAC(tag, x, y, color);
    else sub_8001ED64(tag, x, y, color);
}

uint32 sub_8001E4F4(uint32 image, uint32 ordering, sint32 x, sint32 y, uint32 intensity)
{
    uint32 color, texture, size;
    FUNCTION_MARKER(0x8001E4F4, "GTOS.EXE");
    color = (intensity & 255) * 0x010101 | 0x01000000;
    texture = r_u32(image + 4);
    size = r_u32(image + 12);
    sub_8002C26C(ordering, ((uint32)y << 16) | (uint16)x, texture, size, color);
    return sub_8002A00C(ordering, r_u16(image) | 0x220);
}

uint32 sub_8001E56C(uint32 descriptor, uint32 ordering, sint16 x, sint16 y, uint8 intensity, sint32 scale)
{
    uint32 width, uv, height, packet, product_x, product_y, u, v, result, clut;
    FUNCTION_MARKER(0x8001E56C, "GTOS.EXE");
    width = r_u16(descriptor + 8);
    uv = r_u32(descriptor + 4);
    product_x = (uint32)scale * width;
    height = r_u16(descriptor + 10);
    packet = r_u32(0x8007A024);
    w_u32(packet, 0x09000000);
    w_u32(packet + 4, (uint32)intensity * 0x010101 | 0x2C000000);
    w_u16(packet + 8, x);
    product_y = (uint32)scale * height;
    w_u16(packet + 10, y);
    w_u16(packet + 18, y);
    w_u16(packet + 24, x);
    w_u32(packet + 12, uv);
    w_u16(packet + 16, (uint32)(sint32)x + (uint32)((sint32)product_x >> 7));
    w_u16(packet + 32, (uint32)(sint32)x + (uint32)((sint32)product_x >> 7));
    u = uv & 255;
    v = (uv >> 8) & 255;
    w_u16(packet + 26, (uint32)(sint32)y + (uint32)((sint32)product_y >> 7));
    w_u16(packet + 34, (uint32)(sint32)y + (uint32)((sint32)product_y >> 7));
    width = r_u16(descriptor + 8);
    clut = (uint32)r_s16(descriptor);
    w_u32(packet + 20, ((u + width - 1) & 255) | (v << 8) | (clut << 16));
    height = r_u16(descriptor + 10);
    w_u32(packet + 28, u | (((v + height - 1) & 255) << 8));
    width = r_u16(descriptor + 8);
    height = r_u16(descriptor + 10);
    w_u32(packet + 36, ((u + width - 1) & 255) | (((v + height - 1) & 255) << 8));
    result = gt_packet_partial_ordering_link(ordering, packet);
    w_u32(0x8007A024, packet + 40);
    return result;
}

static void gtos_menu_horizontal_arrow(uint32 tag, sint32 x, sint32 y, uint32 color, uint32 right)
{
    if (right) sub_8001EDF4(tag, x, y, color);
    else sub_8001EE3C(tag, x, y, color);
}

uint32 sub_80024170(uint32 output, uint32 ordering, uint32 selector,
    sint32 x, sint32 y, sint32 intensity, uint32 flags)
{
    sint16 previous_x = x, current_x = x, previous_y = y, current_y = y;
    sint32 previous_intensity = 0, current_intensity = intensity;
    sint32 mode, stride, step, offset;
    uint32 color, descriptor, coordinate, orientation, result;
    FUNCTION_MARKER(0x80024170, "GTOS.EXE");
    color = sub_80013CBC(0, intensity);
    w_u8(output + 1, 255);
    mode = r_s8(selector + 14);
    if (mode) {
        w_u8(output + 1, r_u8(selector + 13));
        mode = r_s8(selector + 14);
        if (mode >= 1 && mode <= 4) {
            stride = r_s16(selector + (mode <= 2 ? 2 : 4));
            step = r_s8(selector + 15);
            offset = stride * step / 12;
            previous_intensity = (sint32)((uint32)intensity * (uint32)(12 - step)) / 12;
            if (mode == 1) {
                coordinate = (uint32)x + (uint32)offset;
                previous_x = coordinate;
                current_x = coordinate - (uint32)stride;
            } else if (mode == 2) {
                coordinate = (uint32)x - (uint32)offset;
                previous_x = coordinate;
                current_x = coordinate + (uint32)stride;
            } else if (mode == 3) {
                coordinate = (uint32)y + (uint32)offset;
                previous_y = coordinate;
                current_y = coordinate - (uint32)stride;
            } else {
                coordinate = (uint32)y - (uint32)offset;
                previous_y = coordinate;
                current_y = coordinate + (uint32)stride;
            }
        }
        step = r_s8(selector + 13);
        descriptor = r_u32(selector + 8) + (uint32)step * 12;
        sub_80023FD0(ordering, descriptor, previous_x, previous_y, previous_intensity >> 1);
        step = r_s8(selector + 15);
        current_intensity = 255 * step / 12;
    } else {
        orientation = r_u8(selector + 12);
        if (!(orientation & 32) && r_s8(0x8004DC79) && (flags & 1)) {
            orientation &= 31;
            if (orientation == 1) {
                offset = r_s16(selector + 4) >> 1;
                sub_8001ED64(ordering, (sint16)x, (sint16)y - offset - 12, color);
                offset = r_s16(selector + 4) >> 1;
                sub_8001EDAC(ordering, (sint16)x, (sint16)y + offset + 12, color);
            } else if (!orientation) {
                offset = r_s16(selector + 2) >> 1;
                sub_8001EE3C(ordering, (sint16)x - offset - 12, (sint16)y, color);
                offset = r_s16(selector + 2) >> 1;
                sub_8001EDF4(ordering, (sint16)x + offset + 12, (sint16)y, color);
            }
            sub_8002A00C(ordering, 544);
        }
    }
    step = r_s8(selector + 1);
    descriptor = r_u32(selector + 8) + (uint32)step * 12;
    sub_80023FD0(ordering, descriptor, current_x, current_y, current_intensity >> 1);
    result = r_u8(selector + 1);
    w_u16(output + 2, current_x);
    w_u16(output + 4, current_y);
    w_u8(output + 10, current_intensity);
    w_u16(output + 6, previous_x);
    w_u16(output + 8, previous_y);
    w_u8(output + 11, previous_intensity);
    w_u8(output, result);
    return result;
}

uint32 sub_80023FD0(uint32 ordering, uint32 descriptor, sint32 x, sint32 y, sint32 intensity)
{
    uint32 kind, sprite, width, height, scale, text, text_width;
    sint32 left, top;
    FUNCTION_MARKER(0x80023FD0, "GTOS.EXE");
    kind = r_u8(descriptor) & 63;
    if (!kind) {
        sprite = r_u32(descriptor + 4);
        width = r_u16(sprite + 8);
        scale = r_u32(descriptor + 8);
        height = r_u16(sprite + 10);
        left = (uint32)x - (uint32)((sint32)(scale * (width >> 1)) >> 7);
        top = (uint32)y - (uint32)((sint32)(scale * (height >> 1)) >> 7);
        return sub_8001E56C(sprite, ordering, (sint16)left, (sint16)top, intensity, scale);
    }
    if (kind == 1) {
        sprite = r_u32(descriptor + 4);
        width = r_u16(sprite + 8);
        height = r_u16(sprite + 10);
        left = (uint32)x - (width >> 1);
        top = (uint32)y - (height >> 1);
        return sub_8001E4F4(sprite, ordering, left, top, intensity);
    }
    if (kind != 2) return 2;
    sub_8002B544(gtmain_menu_gray(intensity));
    sub_8002B460(2);
    sub_8002B530(2);
    text = r_u32(descriptor + 8);
    sprite = r_u32(descriptor + 4);
    text_width = sub_8002B5D0(2, text);
    width = r_u16(sprite + 8);
    height = r_u16(sprite + 10);
    left = (uint32)x - (uint32)((sint32)(text_width + width) >> 1);
    top = (uint32)y - (height >> 1);
    sub_8002B6E0(ordering, (uint32)left + width, top, text);
    return sub_8001E4F4(sprite, ordering, left, top, intensity);
}

uint32 sub_800191F8(uint32 kind, uint32 ordering, sint32 x, sint32 y, uint32 intensity)
{
    uint32 image, width, second_width;
    FUNCTION_MARKER(0x800191F8, "GTOS.EXE");
    if (kind >= 5) return 0;
    switch (kind) {
    case 0: return 0x800192D0;
    case 4:
        width = r_u16(0x8004DEC8);
        second_width = r_u16(0x8004DEB8);
        sub_8001E4F4(0x8004DEC0, ordering,
            (sint32)((uint32)x - width - second_width), y, intensity);
        image = 0x8004DEB0;
        break;
    case 1: image = 0x8004DEB0; break;
    case 2: image = 0x8004DEC0; break;
    default: image = 0x8004DED0; break;
    }
    width = r_u16(image + 8);
    return sub_8001E4F4(image, ordering, (sint32)((uint32)x - width), y, intensity);
}

uint32 sub_80018E4C(uint32 ordering, sint32 x, sint32 y, sint32 intensity, sint32 value, sint32 limit)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, line, color, red, blue, result, width;
    sint32 amount, shade;
    FUNCTION_MARKER(0x80018E4C, "GTOS.EXE");
    amount = limit < value ? limit : value;
    shade = (sint32)((uint32)intensity * 40) / 255;
    frame = gtos_local_stack_push(0x18, 0x80018E4C);
    corners = frame.address + 0x10;
    for (line = 1; line <= 4; ++line) {
        w_u16(corners, (uint32)x + line * 8);
        w_u16(corners + 2, y);
        w_u16(corners + 4, (uint32)x + line * 8);
        w_u16(corners + 6, (uint32)y + 6);
        color = gtmain_menu_gray(shade);
        sub_8002A050(ordering, corners, color);
    }
    if (amount > 0) {
        width = (uint32)((sint32)((uint32)amount * 40) / 255);
        w_u16(corners, x);
        w_u16(corners + 2, y);
        w_u16(corners + 6, (uint32)y + 6);
        w_u16(corners + 4, (uint32)x + width - 1);
        red = (uint8)((sint32)((uint32)amount * (uint32)intensity) / 255);
        blue = (uint8)((sint32)((255u - (uint32)amount) * (uint32)intensity) / 255);
        sub_8002A050(ordering, corners, red | (blue << 16));
    }
    w_u16(corners, x);
    w_u16(corners + 2, y);
    w_u16(corners + 4, (uint32)x + 39);
    w_u16(corners + 6, (uint32)y + 6);
    color = gtmain_menu_gray((sint32)((uint32)intensity * 40) / 255);
    result = sub_8002A050(ordering, corners, color);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_80019084(uint32 ordering, uint32 rows, sint32 x, sint32 y, sint32 intensity, sint32 selected)
{
    uint32 row, counter, value;
    sint32 limit;
    FUNCTION_MARKER(0x80019084, "GTOS.EXE");
    row = rows + 4 * (uint32)selected;
    counter = r_u8(row);
    if (counter < 27) w_u8(row, counter + 1);
    counter = r_u8(row);
    limit = (sint32)counter - 12;
    if (limit < 0) limit = 0;
    limit *= 17;
    value = r_u8(row + 1);
    sub_80018E4C(ordering, (sint32)((uint32)x + 75), y, intensity, value, limit);
    value = r_u8(row + 2);
    sub_80018E4C(ordering, (sint32)((uint32)x + 75), (sint32)((uint32)y + 9), intensity, value, limit);
    value = r_u8(row + 3);
    sub_80018E4C(ordering, (sint32)((uint32)x + 75), (sint32)((uint32)y + 18), intensity, value, limit);
    sub_8002B544(gtmain_menu_gray(intensity >> 2));
    sub_8002B460(1);
    sub_8002B530(0);
    sub_8001F16C(ordering, (sint32)((uint32)x - 2), (sint32)((uint32)y - 1), 0x80078AAB, 0);
    sub_8001F16C(ordering, (sint32)((uint32)x - 2), (sint32)((uint32)y + 8), 0x80078AB9, 0);
    return sub_8001F16C(ordering, (sint32)((uint32)x - 2), (sint32)((uint32)y + 17), 0x80078AC6, 0);
}

uint32 sub_8001E1BC(uint32 destination, sint32 value, uint32 suffix)
{
    sint32 product, high, scaled, thousands;
    sint64 wide;
    FUNCTION_MARKER(0x8001E1BC, "GTOS.EXE");
    product = (sint32)((uint32)value * 1000);
    wide = (sint64)product * 0x2050C9F9;
    high = (sint32)((uint64)wide >> 32);
    scaled = (sint32)((uint32)(high >> 7) - (uint32)(product >> 31));
    wide = (sint64)scaled * 0x10624DD3;
    high = (sint32)((uint64)wide >> 32);
    thousands = (sint32)((uint32)(high >> 6) - (uint32)(scaled >> 31));
    return sub_8001E1FC(destination, scaled, suffix, thousands);
}

uint32 sub_8001E108(uint32 ordering, sint32 x, sint32 y, uint32 text, sint32 cell_width, sint32 font)
{
    sint32 character, gap;
    uint32 width;
    FUNCTION_MARKER(0x8001E108, "GTOS.EXE");
    character = r_s8(text);
    while (character) {
        w_u8(0x8004C210, character);
        ++text;
        width = sub_8002B5D0(font, 0x8004C210);
        gap = (sint32)((uint32)cell_width - width);
        sub_8002B6E0(ordering, (uint32)x + (uint32)(gap >> 1), y, 0x8004C210);
        x = (sint32)((uint32)x + (uint32)cell_width);
        character = r_s8(text);
    }
    return 0;
}

static void gtos_menu_character(uint32 tag, sint32 x, sint32 y, uint8 character)
{
    uint32 mode = r_u32(0x8007A024u), packet, glyph = r_u32(0x80079FF0u) + 8u * character;
    gtos_menu_draw_mode(tag, r_u16(0x80079FFAu) | (r_u32(0x1F801814u) & 0x600u));
    if (!r_u8(glyph + 3u)) return;
    packet = r_u32(0x8007A024u);
    w_u32(packet, 0x04000000u);
    w_u32(packet + 4u, r_u32(0x80079FFCu));
    w_u16(packet + 8u, x); w_u16(packet + 10u, y + r_u8(glyph + 5u) - 4);
    w_u16(packet + 12u, r_u16(glyph)); w_u16(packet + 14u, r_u16(0x8007A008u));
    w_u16(packet + 16u, r_u8(glyph + 2u)); w_u16(packet + 18u, r_u8(glyph + 3u));
    gtos_packet_link(mode, packet);
    w_u32(0x8007A024u, packet + 20u);
}

uint32 sub_800192F0(uint32 ordering, sint32 category, sint32 selected, sint32 number_x,
    sint32 number_y, sint32 class_x, sint32 class_y, sint32 intensity, uint32 small)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 data, flags, badge, label_font, class_font, text, width, result;
    FUNCTION_MARKER(0x800192F0, "GTOS.EXE");
    label_font = small ? 1 : 2;
    class_font = small ? 2 : 3;
    data = 0x8004DF2C + 40 * (uint32)category + 10 * (uint32)selected;
    flags = r_u8(data + 1);
    frame = gtos_local_stack_push(0x28, 0x800192F0);
    text = frame.address + 0x18;
    sub_8002B544(gtmain_menu_gray(intensity));
    sub_8002B460(2);
    sub_8002B530(0);
    sub_8001E1BC(text, r_s16(data + 8), 0x80077AEE);
    sub_8001E108(ordering, number_x, number_y, text, 10, 2);
    badge = 0x8004DEE0 + (flags & 0x30);
    width = r_u16(badge + 8);
    sub_8001E4F4(badge, ordering, (sint32)((uint32)number_x - width), number_y, intensity);
    w_u8(text, (flags >> 6) + 65);
    w_u8(text + 1, 0);
    sub_8002B544(gtmain_menu_gray(intensity >> 1));
    sub_8002B460(label_font);
    sub_8001F16C(ordering, class_x, class_y, 0x80078AA4, 0);
    width = sub_8001F1B4(label_font, 0x80078AA4, 0);
    sub_8002B460(class_font);
    sub_8002B544(gtmain_menu_gray(intensity));
    result = sub_8002B6E0(ordering, (uint32)class_x + width + 2, (uint32)class_y - 7, text);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_800194B8(uint32 ordering, uint32 output, uint32 rows, uint32 player,
    uint32 badges, sint32 badge_x, sint32 badge_y, sint32 number_x, sint32 number_y,
    uint32 small, sint32 class_x, sint32 class_y, sint32 stats_x, sint32 stats_y)
{
    uint32 intensity, flags;
    sint32 selected, category, position;
    FUNCTION_MARKER(0x800194B8, "GTOS.EXE");
    intensity = r_u8(output + 11) >> 1;
    selected = r_s8(output + 1);
    if (selected >= 0) {
        if (badges) {
            category = r_s8(0x800787D3 + player);
            position = r_s16(output + 6);
            flags = r_u8(0x8004DF2D + 40 * (uint32)category + 10 * (uint32)selected);
            sub_800191F8(flags & 15, ordering, (sint32)((uint32)position + (uint32)badge_x), badge_y, intensity);
        }
        if (r_s8(0x800792B0 + player) == 1) {
            category = r_s8(0x800787D3 + player);
            selected = r_s8(output + 1);
            position = r_s16(output + 6);
            sub_800192F0(ordering, category, selected, (sint32)((uint32)position + (uint32)number_x), number_y,
                (sint32)((uint32)r_s16(output + 6) + (uint32)class_x), class_y, intensity, small);
            position = r_s16(output + 6);
            flags = r_u8(output + 11);
            selected = r_s8(output + 1);
            sub_80019084(ordering, rows, (sint32)((uint32)position + (uint32)stats_x), stats_y, flags, selected);
        }
    }
    intensity = r_u8(output + 10) >> 1;
    if (badges) {
        selected = r_s8(output);
        category = r_s8(0x800787D3 + player);
        position = r_s16(output + 2);
        flags = r_u8(0x8004DF2D + 40 * (uint32)category + 10 * (uint32)selected);
        sub_800191F8(flags & 15, ordering, (sint32)((uint32)position + (uint32)badge_x), badge_y, intensity);
    }
    if (r_s8(0x800792B0 + player) != 1) return 1;
    category = r_s8(0x800787D3 + player);
    selected = r_s8(output);
    position = r_s16(output + 2);
    sub_800192F0(ordering, category, selected, (sint32)((uint32)position + (uint32)number_x), number_y,
        (sint32)((uint32)r_s16(output + 2) + (uint32)class_x), class_y, intensity, small);
    position = r_s16(output + 2);
    flags = r_u8(output + 10);
    selected = r_s8(output);
    return sub_80019084(ordering, rows, (sint32)((uint32)position + (uint32)stats_x), stats_y, flags, selected);
}

sint32 sub_80022BC0(uint32 ordering, uint32 selector, uint32 x, uint32 y,
    uint32 framebuffer, sint32 intensity, uint32 publish, uint32 output)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 count, half, selected, stride, spacing, start, end, target, total;
    sint32 first = 0, last = 0, offset = 0, remaining, direction, brightness, font;
    uint32 position, align, muted, cursor, index = 0, type, resource, width, scale;
    uint32 draw_x, color, corners;
    FUNCTION_MARKER(0x80022BC0, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x80022BC0);
    corners = frame.address + 0x18;
    sub_8002B530(0);
    count = r_s8(selector + 2);
    position = (uint16)y;
    half = count / 2;
    selected = r_s8(selector + 1);
    stride = r_s8(selector + 9);
    stride += r_s8(selector + 10);
    align = r_u8(selector + 8);
    muted = align & 0x20;
    align &= 0x1F;
    spacing = r_s8(selector + 3);
    start = selected - half;
    if (start < 0) start = 0;
    total = r_s8(selector);
    if (total < start + count) start = total - count;
    end = start + count;
    target = r_s8(selector + 12) - half;
    if (target < 0) target = 0;
    if (total < target + count) target = total - count;
    if (start != target) {
        w_u8(selector + 13, target < start ? 3 : 4);
        w_u8(selector + 14, 8);
    }
    if (r_s8(selector + 13)) {
        remaining = (sint8)(r_u8(selector + 14) - 1);
        w_u8(selector + 14, remaining);
        if (remaining > 0) {
            direction = r_s8(selector + 13);
            if (direction == 3) {
                --start;
                offset = stride * (8 - remaining) / 8;
                position -= (uint32)offset;
                first = start;
                last = end - 1;
            } else if (direction == 4) {
                ++end;
                offset = stride * remaining / 8;
                position -= (uint32)offset;
                last = start;
                first = end - 1;
            }
            offset -= stride;
        } else {
            w_u8(selector + 13, 0);
            w_u8(selector + 14, 0);
        }
    }
    target = start;
    cursor = r_u32(selector + 4) + (uint32)start * 8;
    while (start < end) {
        if (publish) w_u8(output + index + 2, start);
        brightness = intensity;
        if (r_u8(cursor) & 0x40) brightness >>= 1;
        if (r_s8(selector + 13)) {
            if (start == first)
                brightness = (sint32)((uint32)brightness * (uint32)r_s8(selector + 14)) / 8;
            else if (start == last)
                brightness = (sint32)((uint32)brightness -
                    (uint32)((sint32)((uint32)brightness * (uint32)r_s8(selector + 14)) / 8));
        }
        type = r_u8(cursor) & 0x3F;
        if (type < 2 || (type >= 4 && (type >= 12 || type < 10))) {
            color = start == selected && !muted ? sub_80013E60(brightness >> 1) :
                gtmain_menu_gray(brightness >> 1);
            sub_8002B544(color);
        } else if (start == selected && !muted) brightness = sub_80013F2C(0, brightness);
        type = r_u8(cursor) & 0x3F;
        draw_x = x;
        if (type == 8 || type == 9 || type == 10 || type == 11) {
            if (type == 9 || type == 11) position += (uint32)spacing;
        } else if (type == 2 || type == 3 || type == 6 || type == 7) {
            if (type == 6 || type == 7) position += (uint32)spacing;
            resource = r_u32(cursor + 4);
            if (type == 3 || type == 7) {
                if (!align || align == 2) {
                    width = r_u16(resource + 8);
                    scale = r_u8(cursor + 1);
                    draw_x = x - ((width * scale) >> (align ? 7 : 8));
                }
                scale = r_u8(cursor + 1);
                resource = r_u32(cursor + 4);
                sub_8001E56C(resource, ordering + 4, (sint16)draw_x, (sint16)position,
                    brightness >> 1, scale);
            } else {
                if (!align || align == 2) {
                    width = r_u16(resource + 8);
                    if (!align) width >>= 1;
                    draw_x = x - width;
                }
                sub_8001E4F4(resource, ordering + 4, (sint16)draw_x, (sint16)position,
                    brightness >> 1);
            }
        } else {
            if (type == 4 || type == 5 || type == 13) position += (uint32)spacing;
            resource = r_u32(cursor + 4);
            if (type == 12 || type == 13 || type == 14) {
                width = type == 14 ? sub_8002B5D0(2, resource) : 320;
                w_u16(corners, draw_x);
                w_u16(corners + 2, position + 17);
                w_u16(corners + 4, draw_x + width - 1);
                w_u16(corners + 6, position + 17);
                color = sub_80013CBC(r_u8(cursor + 1), brightness);
                sub_8002A050(ordering + 4, corners, color | 0x02000000);
                w_u16(corners, draw_x - 20);
                w_u16(corners + 2, position + 3);
                w_u16(corners + 4, draw_x - 10);
                w_u16(corners + 6, position + 13);
                color = sub_80013CBC(r_u8(cursor + 1), brightness);
                sub_8002A050(ordering + 4, corners, color);
                font = 2;
            } else font = type == 1 || type == 5 ? 2 : 3;
            sub_8002B460(font);
            if (!align || align == 2) {
                width = sub_8002B5D0(font, resource);
                if (!align) width = (sint32)width >> 1;
                draw_x = x - width;
            }
            sub_8002B6E0(ordering + 4, (sint16)draw_x, (sint16)position, resource);
        }
        if (publish) {
            w_u8(output + index + 0x1A, brightness >> 1);
            w_u16(output + 2 * index + 0x32, draw_x);
            w_u16(output + 2 * index + 0x62, position);
        }
        ++start;
        position += (uint32)stride;
        cursor += 8;
        ++index;
    }
    if (r_s8(0x8004DC79)) {
        color = sub_80013CBC(0, intensity);
        if (target) sub_8001ED64(ordering, x, y - 8, color);
        if (end != r_s8(selector))
            sub_8001EDAC(ordering, x, (uint32)(sint16)position + (uint32)offset + 9, color);
        sub_8002A00C(ordering, 544);
    }
    if (publish) {
        w_u16(output, offset);
        w_u8(output + index + 2, 255);
    }
    gtos_local_stack_pop(frame);
    return -1;
}

static void gtos_menu_background(uint32 tag, sint32 x, sint32 y, uint32 intensity)
{
    uint32 color = (intensity & 255u) * 0x010101u | 0x01000000u;
    gtos_menu_sprite(tag, ((uint32)y << 16u) | (uint16)x, 0x3FF00000u, 0x00F00100u, color);
    gtos_menu_draw_mode(tag, 684u);
    gtos_menu_sprite(tag, ((uint32)y << 16u) | (uint16)(x + 256), 0x3FF00000u, 0x00F00040u, color);
    gtos_menu_draw_mode(tag, 686u);
}

sint32 sub_80019F7C(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    sint32 half;
    FUNCTION_MARKER(0x80019F7C, "GTOS.EXE");
    frame = gtos_local_stack_push(0xB8, 0x80019F7C);
    sub_80022BC0(ordering + 4, 0x8004E174, x + 160, y + 88, framebuffer,
        intensity, 1, frame.address + 0x20);
    half = intensity >> 1;
    sub_80018080(ordering + 8, x, y, half, half, half);
    gtos_local_stack_pop(frame);
    return 0;
}

sint32 sub_80019D74(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 items, positions, palette, color;
    sint32 icon_y, half;
    FUNCTION_MARKER(0x80019D74, "GTOS.EXE");
    frame = gtos_local_stack_push(0xB8, 0x80019D74);
    sub_80022BC0(ordering + 4, 0x8004E0EC, x + 160, y + 56, framebuffer,
        intensity, 1, frame.address + 0x20);
    items = frame.address + 0x22;
    positions = frame.address + 0x82;
    palette = 0x8004E334;
    while (r_s8(items) >= 0) {
        color = r_u8(palette);
        ++palette;
        icon_y = r_s16(positions);
        positions += 2;
        ++items;
        sub_80019974(ordering, x + 48, icon_y + 5, color, intensity);
    }
    half = intensity >> 1;
    sub_80018080(ordering + 8, x, y, half, half, half);
    gtos_local_stack_pop(frame);
    return 0;
}

sint32 sub_8001A130(uint32 ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 output, index, level, first_width, second_width, position;
    sint32 item;
    FUNCTION_MARKER(0x8001A130, "GTOS.EXE");
    frame = gtos_local_stack_push(0xB8, 0x8001A130);
    output = frame.address + 0x20;
    sub_80022BC0(ordering, 0x8004E14C, x + 160, y + 60, framebuffer,
        intensity, 1, output);
    if (!r_u8(0x8007ABDD)) {
        index = 0;
        item = r_s8(output + 2);
        while (item >= 0) {
            if (item == 1) {
                level = r_u8(output + 0x1A + index);
                first_width = r_u16(0x8004DD78);
                second_width = r_u16(0x8004DE28);
                if (r_s8(0x8004E14D) == 1) level = sub_80013F2C(0, level);
                position = output + 2 * index;
                x = r_s16(position + 0x32);
                y = r_s16(position + 0x62);
                sub_8001E4F4(0x8004DD70, ordering + 4, x - ((first_width + second_width) >> 1),
                    y, level);
                x = r_s16(position + 0x32);
                y = r_s16(position + 0x62);
                sub_8001E4F4(0x8004DE20, ordering + 4,
                    x - (uint32)((sint32)(second_width - first_width) >> 1), y, level);
            }
            ++index;
            item = r_s8(output + 2 + index);
        }
    }
    gtos_local_stack_pop(frame);
    return 0;
}

uint32 sub_8001C340(uint32 tag, sint32 x, sint32 y, sint32 rotation,
    uint32 model, uint32 page, uint32 palette, uint32 texture, uint32 color,
    sint32 distance, uint32 flags)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 camera, vector, matrix, word, first, second, height, result;
    uint32 context = 0x1F800000;
    sint32 high, low;
    FUNCTION_MARKER(0x8001C340, "GTOS.EXE");
    frame = gtos_local_stack_push(0x110, 0x8001C340);
    camera = frame.address + 0x18;
    vector = frame.address + 0x90;
    matrix = frame.address + 0xA4;
    w_u16(camera + 4, 320);
    w_u16(camera, 0);
    w_u16(camera + 2, 0);
    w_u16(camera + 6, 240);
    w_u16(camera + 8, x);
    w_u16(camera + 10, y);
    w_u16(camera + 14, 64);
    w_u16(camera + 16, 64);
    w_u16(camera + 12, distance);
    sub_8002CE3C(camera);
    sub_8002CE3C(camera);
    sub_8002CE68(vector);
    sub_8002CEA4(matrix, (sint16)((uint32)rotation + 2048), r_s16(0x8004E524), 0);
    w_u32(vector, 0);
    w_u32(vector + 4, 52428);
    w_u32(vector + 8, 0xFFF40000);
    gtmain_model_rotate_vector(psx_addr(vector, 12), psx_addr(matrix, 20), psx_addr(vector, 12));
    sub_8002D0C8(camera, 0x8004FB44);
    sub_8002D130(context, camera);
    gtmain_render_fog_set(context, 0, 256, 0);
    word = r_u16(context + 32);
    first = r_u32(context + 24);
    gte_ctc2(word, 26);
    second = r_u32(context + 28);
    gte_ctc2(first, 24);
    gte_ctc2(second, 25);
    w_u32(context + 916, (color & 65535) | ((texture | 32) << 16));
    w_u16(context + 920, 64);
    w_u16(context + 922, 64);
    w_u16(context + 924, 0);
    w_u32(context + 904, (palette & 65535) << 16);
    w_u32(context + 912, 0x10000000);
    w_u16(context + 910, 6);
    sub_8002CE68(context + 864);
    high = r_s16(model + 50);
    low = r_s16(model + 18);
    w_u16(context + 908, 0);
    height = ((uint32)high - (uint32)low) << 4;
    w_u32(context + 928, tag);
    w_u32(context + 868, height);
    sub_8002D1E8(context, model + 60, 1);
    word = r_s16(0x8004E526);
    w_u16(context + 936, palette);
    w_u16(context + 938, page);
    sub_8002D798(context, model, (sint32)word, 0, 0);
    w_u32(context + 868, 0);
    sub_8002D91C(context, r_u32(model + 56));
    if (flags & 1) {
        w_u32(context + 868, 0u - height);
        gtmain_matrix_negate_axes(psx_addr(context + 884, 20), psx_addr(context + 884, 20));
        w_u16(context + 908, 65535);
        w_u32(context + 928, tag + 8192);
        sub_8002D1E8(context, model + 60, 1);
        word = r_s16(0x8004E526);
        w_u16(context + 936, palette);
        w_u16(context + 938, page);
        sub_8002D798(context, model, (sint32)word, 0, 0);
    }
    result = flags & 2;
    if (result) {
        uint32 value[3], magnitude = 0, i, center, previous, next, packet;
        uint32 sin_value, cos_value, shadow_tag = tag + 4096;
        sint32 highest, table_shift, coordinate_shift;
        sub_8002CEA4(matrix, 0, r_s16(0x8004E524), 0);
        w_u32(vector, 0);
        w_u32(vector + 4, 52428);
        w_u32(vector + 8, 0xFFF40000);
        gtmain_model_rotate_vector(psx_addr(vector, 12), psx_addr(matrix, 20), psx_addr(vector, 12));
        sub_8002D0C8(camera, 0x8004FB44);
        value[0] = 0u - r_u32(vector);
        value[1] = 0u - r_u32(vector + 4);
        value[2] = 0u - r_u32(vector + 8);
        for (i = 0; i < 3; ++i)
            magnitude |= (sint32)value[i] < 0 ? 0u - value[i] : value[i];
        gte_lwc2(30, magnitude);
        highest = 31 - (sint32)xport_gte_read_data(31);
        if (highest < 18) highest = 18;
        table_shift = highest - 18;
        coordinate_shift = highest - 12;
        gte_lwc2(0, ((uint32)((sint32)value[0] >> coordinate_shift) & 65535) |
            ((uint32)((sint32)value[1] >> coordinate_shift) << 16));
        gte_lwc2(1, (sint32)value[2] >> coordinate_shift);
        gtmain_matrix_bind_negated_axes(psx_addr(frame.address + 0xB8, 20));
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
        sin_value = (uint16)(r_s16(0x8004FB58) >> table_shift);
        cos_value = r_s16(0x80050358) >> table_shift;
        center = xport_gte_read_data(14);
        gte_lwc2(0, sin_value);
        gte_lwc2(1, cos_value);
        xport_gte_execute(0x180001);
        packet = r_u32(0x8007A024);
        sin_value = (uint16)(r_s16(0x8004FBD8) >> table_shift);
        cos_value = r_s16(0x800503D8) >> table_shift;
        previous = xport_gte_read_data(14);
        for (i = 64; i <= 4096; i += 64) {
            uint32 angle = (i + 64) & 4095;
            gte_lwc2(0, sin_value);
            gte_lwc2(1, cos_value);
            xport_gte_execute(0x180001);
            sin_value = (uint16)(r_s16(0x8004FB58 + 2 * angle) >> table_shift);
            cos_value = r_s16(0x80050358 + 2 * angle) >> table_shift;
            next = xport_gte_read_data(14);
            w_u32(packet, 0x06000000);
            w_u32(packet + 16, previous);
            w_u32(packet + 4, 0x32404040);
            w_u32(packet + 8, center);
            w_u32(packet + 12, 0);
            w_u32(packet + 20, 0);
            w_u32(packet + 24, next);
            word = r_masked_u32(shadow_tag, 7);
            w_masked_u32(shadow_tag, packet, 7);
            w_masked_u32(packet, word, 7);
            previous = next;
            packet += 28;
        }
        w_u32(0x8007A024, packet);
        sub_8002A00C(shadow_tag, 544);
        if (!(flags & 4)) {
            sub_8002A050(shadow_tag, 0x8004E528, 0x02000000);
            sub_8002A00C(shadow_tag, 512);
        }
        result = sub_8002A00C(tag + 4096, 576);
    }
    gtos_local_stack_pop(frame);
    return result;
}

uint32 gtos_arcade_car_model(uint32 tag, sint32 x, sint32 y, uint32 player,
    sint32 selected, sint32 rotation, sint32 distance, uint32 flags)
{
    FUNCTION_MARKER(0x8001813C, "GTOS.EXE");
    if (!r_s8(0x800762D4 + player))
        return sub_8001E56C(0x8004DB18, tag, (sint32)((uint32)x - (r_u16(0x8004DB20) >> 1)), y, 128, 128);
    if (r_s8(0x800762D6 + player) == 8) {
        uint32 model = player == 1 ? 0x80140F7C : 0x8013AF7C;
        uint32 palette = (((uint32)selected << 8) + 0x4000) | (player == 1 ? 32 : 24);
        return sub_8001C340(tag, x, y, rotation, model, player == 1 ? 23 : 21,
            palette & 65535, 29, 0x7C38, distance, flags);
    }
    return 8;
}

uint32 sub_8001A694(uint32 tag, sint32 x, sint32 y, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 output, image, offset, level, color;
    uint32 x_bits = x, y_bits = y;
    sint32 mode, selected, category, coordinate, rotation;
    FUNCTION_MARKER(0x8001A694, "GTOS.EXE");
    frame = gtos_local_stack_push(0x60, 0x8001A694);
    output = frame.address + 0x38;
    mode = r_s8(0x800792B0);
    sub_80024170(output, tag, 0x8004E414, (sint32)(x_bits + 160),
        (sint32)(y_bits + 94), intensity, mode == 1);
    if (mode != 1)
        sub_8001F314(tag, mode == 2 ? 0x8004E464 : 0x8004E474,
            (sint32)(x_bits + 160), (sint32)(y_bits + 200), intensity, mode == 2, 0, 0);
    sub_800194B8(tag, output, 0x800792A0, 0, 1, 128, (sint32)(y_bits + 118),
        -32, (sint32)(y_bits + 208), 0, -144, (sint32)(y_bits + 208), 27, (sint32)(y_bits + 198));
    selected = r_s8(output + 1);
    if (selected >= 0) {
        level = r_u8(output + 11) >> 1;
        category = r_s8(0x800787D3);
        offset = 40u * (uint32)category + 10u * (uint32)selected;
        image = 0x8004DD60 + 16u * (uint32)r_s8(0x8004DF2C + offset);
        coordinate = r_s16(output + 6);
        offset = r_u16(image + 8) >> 1;
        sub_8001E4F4(image, tag, (sint32)((uint32)coordinate - offset), (sint32)(y_bits + 46), level);
    }
    level = r_u8(output + 10) >> 1;
    selected = r_s8(output);
    category = r_s8(0x800787D3);
    offset = 40u * (uint32)category + 10u * (uint32)selected;
    image = 0x8004DD60 + 16u * (uint32)r_s8(0x8004DF2C + offset);
    coordinate = r_s16(output + 2);
    offset = r_u16(image + 8) >> 1;
    sub_8001E4F4(image, tag, (sint32)((uint32)coordinate - offset), (sint32)(y_bits + 46), level);
    if (r_s8(0x800792B0) == 1) {
        color = sub_80013CBC(0, intensity);
        if (r_s8(0x80079278) >= 2) {
            if (r_s8(0x8004DC79)) {
                coordinate = r_s16(output + 2);
                sub_8001ED64(tag, (sint32)((uint32)coordinate - 136), (sint32)(y_bits + 180), color);
                coordinate = r_s16(output + 2);
                sub_8001EDAC(tag, (sint32)((uint32)coordinate - 136), (sint32)(y_bits + 204), color);
            }
            sub_8002B544(gtmain_menu_gray(intensity >> 2));
            sub_8002B460(1);
            sub_8002B530(0);
            coordinate = r_s16(output + 2);
            sub_8001F16C(tag, (sint32)((uint32)coordinate - 144), (sint32)(y_bits + 188), 0x80078B1B, 0);
        }
    }
    coordinate = r_s16(output + 2);
    selected = r_s8(0x80079270);
    rotation = r_s16(0x80079274);
    gtos_arcade_car_model(tag, coordinate, (sint32)(y_bits + 148), 0, selected, rotation, 570, 3);
    rotation = (sint16)(r_u16(0x80079274) + 10);
    w_u16(0x80079274, rotation);
    if (rotation >= 4096) w_u16(0x80079274, 0);
    gtos_local_stack_pop(frame);
    return 0;
}

uint32 sub_8001ACE0(uint32 tag, sint32 x, sint32 y,
    uint32 intensity, uint32 record, uint32 line_color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 milliseconds, name, car_width, name_width, gap, result;
    uint32 x_bits = x, y_bits = y;
    FUNCTION_MARKER(0x8001ACE0, "GTOS.EXE");
    frame = gtos_local_stack_push(0x58, 0x8001ACE0);
    sub_8002B544(sub_80013CBC(0, intensity));
    milliseconds = r_u32(record + 4);
    if (!milliseconds) {
        result = sub_8001F16C(tag, (sint32)(x_bits - 40), y, 0x80078C46, 0);
    } else {
        sub_8002C9B4(frame.address + 0x20, milliseconds);
        sub_8001E32C(tag, (sint32)(x_bits - 40), y, frame.address + 0x20);
        sub_8002B544(gtmain_menu_gray(intensity));
        name = sub_8002BC10(r_u16(record + 8));
        car_width = sub_8001F1B4(1, name, 0);
        name_width = sub_8001F1B4(1, record, 1);
        sub_8001F16C(tag, (sint32)(x_bits - (car_width - 128)), (sint32)(y_bits + 10), name, 0);
        sub_8001F16C(tag, (sint32)(x_bits - 120), (sint32)(y_bits + 10), record, 1);
        gap = 246 - name_width - car_width;
        result = name_width - 120;
        if ((sint32)(gap - 2) > 0) {
            uint32 first_x = x_bits + result;
            uint32 packed_y = (y_bits + 17) << 16;
            w_u32(frame.address + 0x18, packed_y | ((first_x + 2) & 65535));
            w_u32(frame.address + 0x1C, packed_y | ((first_x + gap - 1) & 65535));
            result = sub_8002CB00(tag, frame.address + 0x18, line_color);
        }
    }
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001AE80(uint32 tag, sint32 x, sint32 y, uint32 intensity,
    sint32 selected, uint32 preview, sint32 vertical, uint32 parity_offset)
{
    sint32 mode;
    uint32 record, color, text, width, result;
    uint32 x_bits = x, y_bits = y;
    FUNCTION_MARKER(0x8001AE80, "GTOS.EXE");
    mode = r_s8(0x800787D1);
    record = mode == 1 ? 0x80080F1C + 180u * (uint32)selected :
        mode == 6 ? 0x800814BC + 180u * (uint32)selected : 0x80080DDC + 40u * (uint32)selected;
    color = sub_80013CBC(r_u8(0x8004E3C4), intensity);
    sub_8002B544(sub_80013CBC(7, intensity));
    sub_8002B460(1);
    sub_8002B530(0);
    if (r_s8(0x800787D1) != 2) {
        sub_8001F16C(tag, (sint32)(x_bits - 144), (sint32)(y_bits + 176), 0x80078C0A, 0);
        sub_8001F16C(tag, (sint32)(x_bits - 144), (sint32)(y_bits + 200), 0x80078C18, 0);
        sub_8001ACE0(tag, x, (sint32)(y_bits + 176), intensity, record + 20, color);
        sub_8001ACE0(tag, x, (sint32)(y_bits + 200), intensity, record, color);
    }
    sub_8002B460(2);
    sub_8002B544(gtmain_menu_gray(intensity));
    mode = r_s8(0x800787D1);
    text = r_u32((mode == 6 ? 0x8004E220 : 0x8004E18C) + 4u * (uint32)selected);
    width = sub_8002B5D0(2, text);
    result = sub_8002B6E0(tag, x_bits - (uint32)((sint32)width >> 1), y_bits + 68, text);
    if (preview) {
        uint32 parity = (parity_offset + (uint32)selected) & 1;
        uint32 xy = ((y_bits + (uint32)vertical + 88) << 16) | ((x_bits - 16) & 65535);
        uint32 uv = 20480u * parity | ((0x7DC0u | ((896u + 16u * parity) >> 4)) << 16);
        sub_8002C26C(tag + 8, xy, uv, 0x005000A0, 0x01000000 | (intensity & 255) * 0x010101);
        return sub_8002A00C(tag + 8, 570);
    }
    return result;
}

uint32 sub_8001B14C(uint32 tag, sint32 x, sint32 y, uint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 output, list = 0x8004E20C, labels = 0x80078750, parity_offset = 36;
    uint32 level, second_tag, xy;
    uint32 y_bits = y;
    sint32 mode, vertical = 0, previous, label_index, coordinate, visible;
    FUNCTION_MARKER(0x8001B14C, "GTOS.EXE");
    frame = gtos_local_stack_push(0x50, 0x8001B14C);
    output = frame.address + 0x20;
    mode = r_s8(0x800787D1);
    if (mode == 2) vertical = 16;
    else if (mode == 6) { list = 0x8004E250; labels = 0x800786F0; parity_offset = 44; }
    sub_80024170(output, tag, list, (sint32)((uint32)x + 160), (sint32)(y_bits + 62), (sint32)intensity, 1);
    previous = r_s8(output + 1);
    if (previous >= 0) {
        level = r_u8(output + 11) >> 1;
        coordinate = r_s16(output + 6);
        sub_8001AE80(tag, coordinate, y, level, previous, 0, vertical, parity_offset);
        label_index = r_s8(output + 1);
        coordinate = r_s16(output + 6);
        sub_8001E4F4(labels + 16u * (uint32)label_index, tag, (sint32)((uint32)coordinate - 144),
            (sint32)(y_bits + (uint32)vertical + 84), level);
    }
    level = r_u8(output + 10) >> 1;
    visible = sub_80018ADC();
    second_tag = tag + 4;
    coordinate = r_s16(output + 2);
    label_index = r_s8(output);
    sub_8001AE80(second_tag, coordinate, y, level, label_index, (uint32)visible >> 31, vertical, parity_offset);
    label_index = r_s8(output);
    coordinate = r_s16(output + 2);
    sub_8001E4F4(labels + 16u * (uint32)label_index, second_tag, (sint32)((uint32)coordinate - 144),
        (sint32)(y_bits + (uint32)vertical + 84), level);
    if (visible >= 0) {
        coordinate = r_s16(output + 2);
        xy = ((y_bits + (uint32)vertical + 88) << 16) | (((uint32)coordinate - 16) & 65535);
        sub_8002C26C(second_tag, xy, 0x3FF00000 | (((uint32)visible << 15) & 0x8000), 0x005000A0, 0);
        sub_8002A00C(second_tag, 807);
    }
    gtos_local_stack_pop(frame);
    return 0;
}

static void gtos_page_draw_rectangle(uint32 ordering, uint32 corners, uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color)
{
    w_u16(corners, x0);
    w_u16(corners + 2, y0);
    w_u16(corners + 4, x1);
    w_u16(corners + 6, y1);
    sub_8002A050(ordering, corners, color);
}

uint32 gtos_menu_page_draw(uint32 state, sint32 x, sint32 y, uint32 previous)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 tag, framebuffer, descriptor, text, font_style, corners, color, result;
    uint32 xb = x, yb = y, title_x, title_y, centered = 0, flags, kind, row, position;
    sint32 distance, intensity, width, alignment, depth;
    FUNCTION_MARKER(0x8001E6D0, "GTOS.EXE");
    frame = gtos_local_stack_push(8, 0x8001E6D0);
    corners = frame.address;
    tag = r_u32(state + 184) + 4;
    framebuffer = r_u32(0x8007A13C) == 0 ? 240 : 0;
    font_style = r_u8(state + 274);
    distance = y;
    if (distance < 0) distance = 0 - (uint32)distance;
    if (distance >= 181) distance = 180;
    depth = r_s8(state + 256);
    descriptor = r_u32(state + 192 + (uint32)depth * 4);
    intensity = (sint32)((180 - (uint32)distance) * 255) / 180;
    if (previous == 1) descriptor = r_u32(state + 188);
    text = r_u32(descriptor + 4);
    if (text) {
        if (font_style) {
            sub_8002B460(3);
            sub_8002B530(2);
            sub_8002B544(gtmain_menu_gray(intensity >> 1));
            width = sub_8002B5D0(3, text);
            title_x = xb + ((sint32)(320 - (uint32)width) >> 1);
            alignment = r_s8(descriptor + 1);
            title_y = yb + 17;
            if (!alignment) title_x = xb + 16;
            else if (alignment == 3) {
                title_y = yb + 109;
                centered = 1;
            }
            sub_8002B6E0(tag + 16, title_x, title_y, text);
            gtos_page_draw_rectangle(tag + 16, corners, title_x, title_y + 24,
                title_x + (uint32)width - 1, title_y + 24, (uint8)intensity);
        } else {
            width = sub_8001F1B4(3, text, 0);
            alignment = r_s8(descriptor + 1);
            title_x = xb + 16;
            if (alignment == 2) title_x = xb - ((uint32)(width >> 1) - 160);
            else if (alignment) title_x = xb - ((uint32)width - 304);
            title_y = yb + 19;
            gtos_page_draw_rectangle(tag + 16, corners, title_x, title_y + 19,
                title_x + (uint32)width - 1, title_y + 19, (uint8)intensity);
            sub_8002B460(3);
            sub_8002B530(2);
            sub_8002B544(gtmain_menu_gray(intensity >> 1));
            sub_8001F16C(tag + 16, title_x, yb + 14, text, 0);
        }
        color = sub_80013CBC(r_u8(descriptor + 24), intensity);
        if (centered) {
            gtos_page_draw_rectangle(tag + 16, corners, xb, title_y + 13,
                title_x - 3, title_y + 14, color);
            gtos_page_draw_rectangle(tag + 16, corners, xb - (title_x - xb - 322),
                title_y + 13, xb + 319, title_y + 14, color);
        } else {
            gtos_page_draw_rectangle(tag + 16, corners, xb, yb, xb + 319, yb + 27, color);
        }
        sub_8001E694(gtos_page_callback_resolve(r_u32(descriptor + 12)),
            tag + 32, x, y, framebuffer, intensity, color);
        if (!font_style) {
            sub_8002E720(tag + 64, framebuffer << 11, framebuffer << 10,
                ((framebuffer + 207) << 10) | 319);
            if (!previous) {
                kind = r_u8(state + 258) & 15;
                if (kind == 2 || kind == 3) {
                    uint32 texture = r_u32(0x8004EDFC);
                    uint32 size = r_u32(0x8004EDF8);
                    sub_8002C26C(tag, kind == 2 ? 0xD00070 : 0xD00078, texture, size, 0x808080);
                }
                row = (r_u8(r_u32(state + 152) + 1) & 240) == 32;
                flags = r_u8(state + 258);
                position = 192;
                if (flags & 16) {
                    position = 160;
                    row += 2;
                }
                {
                    uint32 texture = r_u32(0x8004EDBC + row * 16);
                    uint32 size = r_u32(0x8004EDB8 + row * 16);
                    sub_8002C26C(tag, position | 0xD00000, texture, size, 0x808080);
                }
            }
            gtos_page_draw_rectangle(tag, corners, 0, 208, 319, 208, 0x333333);
            sub_8002A00C(tag, (uint16)((sint32)(sint8)(r_u8(0x8004EDB1) | 32) | 512));
        }
        sub_8002E720(tag + 16, framebuffer << 11, framebuffer << 10,
            ((framebuffer + 239) << 10) | 319);
    }
    result = sub_8002E720(tag + 16360, framebuffer << 11, framebuffer << 10,
        ((framebuffer + 239) << 10) | 319);
    gtos_local_stack_pop(frame);
    return result;
}

void gtos_data_unpack(uint32 output, uint32 input, uint32 bytes)
{
    uint32 offset, source_capacity;
    if ((sint32)bytes <= 0) return;
    offset = input & 0x1FFFFFFF;
    if (offset < 0x200000) source_capacity = 0x200000 - offset;
    else if (offset >= 0x1F800000 && offset < 0x1F800400)
        source_capacity = 0x1F800400 - offset;
    else {
        gt_draft_failure("GTOS LZ source memory", 0x8002BFE8);
        return;
    }
    gtmain_lz_decode(psx_addr(output, bytes), bytes,
        psx_addr(input, source_capacity), source_capacity, (sint32)bytes);
}

static void gtos_tim_block(uint32 block, uint32 position, uint32 size)
{
    PSX_RECT rect;
    if (position == 0xFFFFFFFFu) position = r_u32(block + 4u);
    if (size == 0xFFFFFFFFu) size = r_u32(block + 8u);
    rect.x = (sint16)position; rect.y = (sint16)(position >> 16u);
    rect.w = (sint16)size; rect.h = (sint16)(size >> 16u);
    DrawSync(0);
    LoadImagePSX(&rect, (uint32 *)psx_addr(block + 12u, (uint32)(uint16)rect.w * (uint16)rect.h * 2u));
    DrawSync(0);
}

uint32 sub_80019758(uint32 index)
{
    uint32 parity;
    FUNCTION_MARKER(0x80019758, "GTOS.EXE");
    parity = index & 1;
    sub_8002BB30(r_u32(0x800787E0), index, 0x8008CF7C);
    return sub_8002B9BC(0x8008CF7C, (896 + 16 * parity) | 0x01F70000,
        0xFFFFFFFF, ((256 + 80 * parity) << 16) | 640, 0xFFFFFFFF, 1);
}

uint32 sub_80018D08(sint32 category, sint32 selected, uint32 player)
{
    uint32 record, archive;
    sint32 index;
    FUNCTION_MARKER(0x80018D08, "GTOS.EXE");
    record = 0x8004DF2C + (uint32)category * 40 + (uint32)selected * 10;
    archive = r_u32(0x800787E0);
    index = r_s16(record + 6);
    sub_8002BB30(archive, index, 0x8008CF7C);
    return sub_8002B9BC(0x8008CF7C, (896 + 16 * player) | 0x01FF0000,
        0xFFFFFFFF, ((256 + 48 * player) << 16) | 896, 0xFFFFFFFF, 1);
}

uint32 sub_800127A8(void)
{
    sint16 positions[2][3];
    sint32 x, y;
    uint32 pair, archive, row, i, column, band, px, py, clut, packed;
    uint32 language, left, right, high, low, record, sequence, end, cursor, car;
    FUNCTION_MARKER(0x800127A8, "GTOS.EXE");
    (void)r_u32(0x8004B700);
    pair = r_u32(0x8004B700);
    positions[0][0] = (sint16)pair;
    positions[0][1] = (sint16)(pair >> 16);
    positions[0][2] = r_s16(0x8004B704);
    (void)r_u32(0x8004B708);
    pair = r_u32(0x8004B708);
    positions[1][0] = (sint16)pair;
    positions[1][1] = (sint16)(pair >> 16);
    positions[1][2] = r_s16(0x8004B70C);
    sub_8002AE2C(128);
    sub_80018594();
    archive = sub_80029DD4(sub_80041010(0x8004B710), 0x8009E77C, 0, 0);
    sub_8002BB30(archive, 72, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x00F003C0, 0xFFFFFFFF, 0x006003C0, 0xFFFFFFFF, 1);
    sub_8002BB30(archive, 47, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x00FF0300, 0xFFFFFFFF, 0x300, 0xFFFFFFFF, 1);
    sub_8002BB30(archive, 74, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x01F003C0, 0xFFFFFFFF, 0x010003C0, 0xFFFFFFFF, 1);
    sub_8002BB30(archive, 73, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x01F00240, 0xFFFFFFFF, 0x01000240, 0xFFFFFFFF, 1);
    for (i = 0; i < 8; ++i) {
        sub_8002BB30(archive, 75 + i, 0x8013AF7C);
        column = i & 3;
        band = (i & 4) >> 2;
        px = 16 * column + 896;
        py = (i >> 2) + 504;
        x = 32 * column + 704;
        y = 88 * band + 256;
        sub_8002B9BC(0x8013AF7C, px | (py << 16), 0xFFFFFFFF,
            (uint32)x | ((uint32)y << 16), 0xFFFFFFFF, 1);
        row = 0x80078750 + 16 * i;
        packed = (((uint32)x * 4) & 255) | (((uint32)y & 255) << 8) |
            (((px >> 4) | (py << 6)) << 16);
        w_u16(row + 8, 120);
        w_u16(row, (column >> 1) + 27);
        w_u32(row + 4, packed);
        w_u16(row + 10, 88);
        w_u32(row + 12, 0x00580078);
    }
    for (i = 0; i < 3; ++i) {
        sub_8002BB30(archive, 83 + i, 0x8013AF7C);
        x = positions[0][i];
        y = positions[1][i];
        sub_8002B9BC(0x8013AF7C, (0x01B00000 + (i << 16)) | 0x3A0,
            0xFFFFFFFF, (uint32)x | ((uint32)y << 16), 0xFFFFFFFF, 1);
        clut = (0x6C00 + 64 * i) | 0x3A;
        row = 0x800786F0 + 16 * i;
        w_u16(row, 29);
        w_u16(row + 8, 120);
        w_u32(row + 4, (((uint32)x * 4) & 255) | (((uint32)y & 255) << 8) | (clut << 16));
        w_u16(row + 10, 88);
        w_u32(row + 12, 0x00580078);
    }
    language = r_u8(0x8007ABDD);
    if (!language) {
        left = r_u32(0x8004DE10);
        right = r_u32(0x8004DE14);
        w_u32(0x8004DD70, left);
        w_u32(0x8004DD74, right);
        left = r_u32(0x8004DE18);
        right = r_u32(0x8004DE1C);
        w_u32(0x8004DD78, left);
        w_u32(0x8004DD7C, right);
        language = r_u8(0x8007ABDD);
    }
    if (language >= 2) {
        for (i = 0; i < 4; ++i) {
            row = 0x8004DEE0 + 16 * i;
            w_u16(row, 15);
            language = r_u8(0x8007ABDD);
            packed = r_u32(row + 4) & 0xFFFF0000;
            pair = 0x8004DB5C + ((language - 2) << 3) + 2 * i;
            high = r_u8(pair + 1);
            low = r_u8(pair);
            w_u32(row + 4, packed | low | (((high + 96) & 255) << 8));
        }
    }
    record = 3 * (r_u8(0x8007ABDD) + 1) + 48;
    for (i = 0; i < 3; ++i) {
        sub_8002BB30(archive, record + i, 0x8013AF7C);
        px = 16 * (i & 3) + 896;
        py = (i >> 2) + 506;
        sub_8002B9BC(0x8013AF7C, px | (py << 16), 0xFFFFFFFF,
            (0x00190000 * i) | 0x3C0, 0xFFFFFFFF, 1);
        row = 0x80078720 + 16 * i;
        w_u16(row, 15);
        w_u16(row + 8, 208);
        w_u32(row + 4, (((25 * i) & 255) << 8) | (((px >> 4) | (py << 6)) << 16));
        w_u16(row + 10, 25);
        w_u32(row + 12, 0x001900D0);
    }
    sub_8002BB30(archive, 86, 0x8013AF7C);
    sub_8002B9BC(0x8013AF7C, 0x01F00380, 0xFFFFFFFF, 0x01000340, 0xFFFFFFFF, 1);
    sub_8002BB30(archive, 88, 0x8009877C);
    sequence = gtmenu_sequence_relocate(0x8009877C);
    language = r_u8(0x8007ABDD);
    w_u32(0x80076294, sequence);
    w_u8(0x80076298, 0);
    record = 2 * (language + 1);
    sub_8002BB30(archive, record + 89, 0x80078890);
    sub_8002BB30(archive, record + 90, 0x80076ED0);
    end = r_u32(0x8009E9C0);
    w_u32(0x800787E0, archive);
    end = (end + 0x8009E77F) & ~3u;
    w_u32(0x800786E4, end);
    w_u32(0x800786E0, end + 0x20000);
    printf("data top  adr = %x\n", 0x8009E77Cu);
    printf("data last adr = %x\n", end);
    printf("temp  1st adr = %x\n", end + 0x20000);
    printf("temp last adr = %x\n", end + 0x40000);
    cursor = end + 0x40000;
    for (i = 0; i < 4; ++i) {
        printf("movie read queue  %d : <%x>\n", (sint32)i, cursor);
        w_u32(0x80079240 + 4 * i, cursor);
        cursor += 10080;
    }
    cursor = (cursor + 3) & ~3u;
    w_u32(0x8007925C, cursor);
    printf("movie run level queue <%x>\n", cursor);
    w_u32(0x80079254, cursor + 0x10000);
    printf("movie DCT queue <%x>\n", cursor + 0x10000);
    for (row = 0; row < 10; ++row) {
        for (column = 0; column < 4; ++column) {
            car = sub_80012590(row, column);
            w_u8(0x80078560 + 4 * row + column, sub_8002BB70(car));
        }
    }
    return 0;
}

void gtos_arcade_font_init(void)
{
    uint32 input = 0x800671F8u, written = 0u, flags = 0u, remaining = 0u;
    uint8 pixels[32768];
    PSX_RECT rect = { 320, 0, 64, 256 };
    if (!input)
        gt_draft_unresolved_call(0x80030F48u, input, 5u, 0u, 0u, 0u, 0u, 0u, 0u);
    DrawSync(0);
    while (written < sizeof(pixels)) {
        if (!remaining) { flags = r_u8(input++); remaining = 8u; }
        if (flags & 1u) {
            uint32 length = r_u8(input++) + 3u, part = r_u8(input++), distance = part & 127u;
            if (part & 128u) distance = (distance << 8u) | r_u8(input++);
            ++distance;
            if (distance > written)
                gt_draft_unresolved_call(0x8002BFE8u, distance, written, 0u, 0u, 0u, 0u, 0u, 0u);
            while (length-- && written < sizeof(pixels)) { pixels[written] = pixels[written - distance]; ++written; }
        } else pixels[written++] = r_u8(input++);
        flags >>= 1u; --remaining;
    }
    LoadImagePSX(&rect, (uint32 *)pixels);
    memset(psx_addr(0x80079FF0u, 32u), 0, 32u);
    w_u16(0x80079FF8u, 20u);
    w_u8(0x80079FFFu, 100u);
    w_u32(0x80079FF8u, (r_u32(0x80079FF8u) & 0xFE00FFFFu) | 0x00250000u);
    w_u8(0x80079FFCu, 128u); w_u8(0x80079FFDu, 128u); w_u8(0x80079FFEu, 128u);
    DrawSync(0);
    /* Select the original font-one glyph and mapping tables */
    w_u32(0x80079FF0u, 0x8005574Cu);
    w_u32(0x80079FF4u, 0x8005B24Cu);
    w_u16(0x8007A008u, r_u16(0x80079FF8u) + 64u);
    w_u16(0x8007A00Au, 1u);
    w_u16(0x8007A00Eu, 8u);
    w_u8(0x80079FFFu, 100u);
    w_u8(0x80079FFEu, 128u);
}
