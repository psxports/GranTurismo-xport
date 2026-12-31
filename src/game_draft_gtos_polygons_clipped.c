#include "batch.h"
#include "psx_gte.h"

static void clipped_vector(uint32 slot, uint32 address)
{
    gte_lwc2(slot * 2, r_u32(address));
    gte_lwc2(slot * 2 + 1, r_u32(address + 4));
}

static void clipped_save_vector(uint32 slot, uint32 address)
{
    w_u32(address, xport_gte_read_data(slot * 2));
    w_u32(address + 4, xport_gte_read_data(slot * 2 + 1));
}

static void clipped_link(uint32 tag, uint32 packet)
{
    uint32 old = r_u8(tag);
    old |= r_u8(tag + 1) << 8;
    old |= r_u8(tag + 2) << 16;
    w_u8(tag, packet); w_u8(tag + 1, packet >> 8); w_u8(tag + 2, packet >> 16);
    w_u8(packet, old); w_u8(packet + 1, old >> 8); w_u8(packet + 2, old >> 16);
}

static void clipped_chain_next(uint32 packet, uint32 next)
{
    w_u8(packet, next); w_u8(packet + 1, next >> 8); w_u8(packet + 2, next >> 16);
}

static uint32 clipped_facing_overflow(uint32 context, uint32 winding, uint32 *result)
{
    sint32 x = r_s16(context + 56), y = r_s16(context + 58), z = r_s16(context + 60);
    sint32 first, second, third, px, py, pz;
    uint32 a, b, c, restore0, restore2, restore4;
    first = r_s16(context + 356);
    second = r_s16(context + 358);
    gte_ctc2(first - x, 0);
    third = r_s16(context + 360);
    gte_ctc2(second - y, 2);
    px = r_s16(context + 388);
    gte_ctc2(third - z, 4);
    py = r_s16(context + 390);
    xport_gte_write_data(9, px - x);
    pz = r_s16(context + 392);
    xport_gte_write_data(10, py - y);
    xport_gte_write_data(11, pz - z);
    first = r_s16(context + 324);
    second = r_s16(context + 326);
    xport_gte_execute(0x170000C);
    third = r_s16(context + 328);
    first -= x; second -= y; third -= z;
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    xport_gte_write_data(9, first);
    xport_gte_write_data(10, second);
    xport_gte_write_data(11, third);
    gte_ctc2((a & 4095) | ((b & 4095) << 16), 16);
    a = (sint32)a >> 12; b = (sint32)b >> 12;
    gte_ctc2((c & 4095) | ((a & 4095) << 16), 17);
    c = (sint32)c >> 12; a = (sint32)a >> 12;
    gte_ctc2((b & 4095) | ((c & 4095) << 16), 18);
    b = (sint32)b >> 12; c = (sint32)c >> 12;
    gte_ctc2((a & 65535) | (b << 16), 19);
    gte_ctc2(c, 20);
    restore0 = r_u32(context + 96);
    restore2 = r_u32(context + 104);
    xport_gte_execute(0x45E012);
    restore4 = r_u32(context + 112);
    gte_ctc2(restore0, 0);
    gte_ctc2(restore2, 2);
    gte_ctc2(restore4, 4);
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    *result = (sint32)(b + (uint32)((sint32)a >> 12)) >> 12;
    return (c + *result) ^ winding;
}

static uint32 clipped_screen(uint32 context, uint32 count, uint32 *flags, uint32 *result)
{
    uint32 axis, i;
    for (axis = 0; axis < 2; ++axis) {
        sint32 minimum = r_s16(context + 332 + axis * 2);
        sint32 maximum = minimum;
        for (i = 1; i < count; ++i) {
            sint32 value = r_s16(context + 332 + i * 32 + axis * 2);
            if (value < minimum) minimum = value;
            if (value > maximum) maximum = value;
        }
        sint32 limit = r_s16(context + 4 + axis * 2);
        *result = (uint32)minimum;
        if (maximum <= 0) return 0;
        *result = (axis ? 511 : 1023) - (uint32)(maximum - minimum);
        if (minimum >= limit) return 0;
        *flags |= *result;
    }
    return 1;
}

static uint32 clipped_restore_lights(uint32 context)
{
    sint32 first = r_s16(context + 920), second = r_s16(context + 922);
    uint32 a, b, result;
    gte_ctc2(first, 13); gte_ctc2(second, 14);
    a = r_u32(context + 948); b = r_u32(context + 952);
    gte_ctc2(a, 8); a = r_u32(context + 956); gte_ctc2(b, 9);
    b = r_u32(context + 960); gte_ctc2(a, 10);
    result = r_u32(context + 964); gte_ctc2(b, 11); gte_ctc2(result, 12);
    return result;
}

static void clipped_save_polygon(uint32 context, uint32 count)
{
    if (count == 3) {
        clipped_save_vector(0, context + 388);
        clipped_save_vector(1, context + 356);
    } else {
        clipped_save_vector(0, context + 420);
        clipped_save_vector(1, context + 388);
    }
    clipped_save_vector(2, context + 324);
}

static uint32 clipped_project_run(uint32 vertex, uint32 near_depth, sint32 width, sint32 height, uint32 count, uint32 depth_register, uint32 screen_first, uint32 *minimum, uint32 *maximum)
{
    uint32 common = 65535;
    do {
        uint32 flags = xport_gte_read_control(31), depth, bits;
        sint32 x, y;
        if (screen_first) w_u32(vertex + 12, xport_gte_read_data(14));
        depth = xport_gte_read_data(depth_register);
        if (!screen_first) w_u32(vertex + 12, xport_gte_read_data(14));
        clipped_vector(0, vertex + 20);
        x = r_s16(vertex + 12); y = r_s16(vertex + 14);
        xport_gte_execute(0x180001);
        bits = (sint32)depth < (sint32)near_depth;
        if (x < 0) bits |= 2;
        if (width < x) bits |= 4;
        if (y < 0) bits |= 8;
        if (height < y) bits |= 16;
        if ((sint32)flags < 0) bits |= 32;
        w_u16(vertex, bits);
        if ((sint32)depth < (sint32)*minimum) *minimum = depth;
        if ((sint32)*maximum < (sint32)depth) *maximum = depth;
        common &= bits;
        vertex += 16;
    } while (--count);
    return common;
}

static void clipped_textured_triangle_subdivide(uint32 context)
{
    uint32 list = context + 204, pool = context + 352;
    uint32 minimum = 0, maximum = 0, near_depth, common, current, color, clut, texture;
    uint32 first, second, third, a, b, c, old, begin, end, last, tag, offset;
    sint32 width, height, depth = 0, child;
    clipped_vector(0, context + 308);
    xport_gte_execute(0x180001);
    near_depth = r_u16(context + 8);
    width = r_s16(context + 4); height = r_s16(context + 6);
    current = r_u32(context + 172);
    w_u32(context + 208, context + 320); w_u32(context + 212, context + 336);
    color = r_u32(context + 156);
    w_u32(context + 204, context + 304);
    w_u32(context + 176, current); w_u32(context + 180, current);
    w_u32(context + 160, color | 0x08000000);
    common = clipped_project_run(context + 304, near_depth, width, height, 3, 11, 0, &minimum, &maximum);
    a = r_u16(context + 188);
    if (common & 31) return;
    if ((sint32)(maximum - (uint32)((sint32)(maximum - minimum) >> ((a + 1) & 31))) < (sint32)near_depth) return;
triangle_level:
    first = r_u32(list); second = r_u32(list + 4); third = r_u32(list + 8);
    for (offset = 4; offset <= 8; offset += 2) {
        sint32 x = r_s16(first + offset), y = r_s16(second + offset), z = r_s16(third + offset);
        w_u16(pool + offset, (x + y) >> 1);
        w_u16(pool + 16 + offset, (y + z) >> 1);
        w_u16(pool + 32 + offset, (z + x) >> 1);
    }
    clipped_vector(0, pool + 4);
    width = r_s16(context + 4); height = r_s16(context + 6);
    xport_gte_execute(0x180001);
    for (offset = 2; offset <= 3; ++offset) {
        a = r_u8(first + offset); b = r_u8(second + offset); c = r_u8(third + offset);
        w_u8(pool + offset, (a + b) >> 1);
        w_u8(pool + 16 + offset, (b + c) >> 1);
        w_u8(pool + 32 + offset, (c + a) >> 1);
    }
    near_depth = r_u16(context + 8);
    minimum = maximum = 0;
    clipped_project_run(pool, near_depth, width, height, 3, 19, 0, &minimum, &maximum);
    current = r_u32(context + 180);
    color = r_u32(context + 156);
    clut = (uint32)r_u16(context + 164) << 16;
    texture = r_u32(context + 164);
    for (child = 2; child >= 0; --child) {
        uint32 middle, previous = child ? child - 1 : 2, area;
        first = r_u32(list + (uint32)child * 4);
        middle = pool + previous * 16;
        third = r_u32(list + previous * 4);
        a = r_u16(first); b = r_u16(middle); c = r_u16(third);
        if ((a | b | c) & 32) continue;
        xport_gte_write_data(12, r_u32(first + 12));
        xport_gte_write_data(13, r_u32(middle + 12));
        xport_gte_write_data(14, r_u32(third + 12));
        w_u8(current + 3, 7);
        a = r_u16(third + 2);
        xport_gte_execute(0x1400006);
        clut = (clut & 0xFFFF0000) | r_u16(first + 2);
        w_u32(current + 28, a);
        texture = (texture & 0xFFFF0000) | r_u16(middle + 2);
        w_u32(current + 12, clut); w_u32(current + 20, texture);
        clipped_chain_next(current, current + 32);
        area = xport_gte_read_data(24);
        w_u32(current + 8, xport_gte_read_data(12));
        w_u32(current + 16, xport_gte_read_data(13));
        if (area) {
            w_u32(current + 24, xport_gte_read_data(14));
            w_u32(current + 4, color);
            w_u32(context + 176, current);
            current += 32;
        }
    }
    w_u32(context + 180, current);
    child = 3;
triangle_children:
    while (child >= 0) {
        uint32 can_descend, area, threshold;
        sint32 previous = child - 1;
        if (child == 3) { first = pool; second = pool + 16; third = pool + 32; }
        else {
            first = r_u32(list + (uint32)child * 4);
            second = pool + (uint32)child * 16;
            if (previous < 0) previous = 2;
            third = pool + (uint32)previous * 16;
        }
        a = r_u16(first); b = r_u16(second); c = r_u16(third);
        --child;
        if ((a & b & c) & 31) continue;
        can_descend = depth < r_u16(context + 188);
        if ((a | b | c) & 32) {
            w_u32(list + 12, first);
            if (!can_descend) continue;
        } else {
            current = r_u32(context + 180);
            xport_gte_write_data(12, r_u32(second + 12));
            xport_gte_write_data(13, r_u32(first + 12));
            xport_gte_write_data(14, r_u32(third + 12));
            clut = (uint32)r_u16(context + 164) << 16;
            texture = r_u32(context + 164);
            xport_gte_execute(0x1400006);
            color = r_u32(context + 156);
            clut |= r_u16(second + 2);
            w_u32(current + 4, color);
            texture = (texture & 0xFFFF0000) | r_u16(first + 2);
            w_u32(current + 12, clut);
            a = (color & 0xFFFF0000) | r_u16(third + 2);
            w_u32(current + 20, texture); w_u32(current + 28, a);
            area = xport_gte_read_data(24);
            threshold = r_u32(context + 184);
            w_u32(current + 8, xport_gte_read_data(12));
            if ((sint32)area < 0) area = 0 - area;
            w_u32(list + 12, first);
            if (!(can_descend && (sint32)threshold < (sint32)area)) {
                w_u32(current + 16, xport_gte_read_data(13));
                w_u32(current + 24, xport_gte_read_data(14));
                w_u8(current + 3, 7); clipped_chain_next(current, current + 32);
                w_u32(context + 176, current); w_u32(context + 180, current + 32);
                continue;
            }
        }
        list += 12; pool += 48;
        w_u8(context + 196 + (uint32)depth, child);
        ++depth;
        w_u32(list + 4, second); w_u32(list + 8, third);
        goto triangle_level;
    }
    --depth;
    child = r_s8(context + 196 + (uint32)depth);
    list -= 12; pool -= 48;
    if (depth >= 0) goto triangle_children;
    tag = r_u32(context + 168); begin = r_u32(context + 172);
    end = r_u32(context + 180); last = r_u32(context + 176);
    if (begin != end) {
        old = r_u8(tag); old |= r_u8(tag + 1) << 8; old |= r_u8(tag + 2) << 16;
        clipped_chain_next(tag, begin); clipped_chain_next(last, old);
    }
}

static void clipped_textured_quad_subdivide(uint32 context)
{
    uint32 list = context + 204, pool = context + 368;
    uint32 minimum = 0, maximum = 0, near_depth, common, current, color, clut, texture;
    uint32 first, second, third, fourth, a, b, c, d, offset, tag, begin, end, last, old;
    sint32 width, height, depth = 0, child;
    clipped_vector(0, context + 308);
    xport_gte_execute(0x180001);
    near_depth = r_u16(context + 8);
    width = r_s16(context + 4); height = r_s16(context + 6);
    current = r_u32(context + 172); color = r_u32(context + 156);
    w_u32(context + 208, context + 320); w_u32(context + 212, context + 336);
    w_u32(context + 204, context + 304); w_u32(context + 216, context + 352);
    w_u32(context + 176, current); w_u32(context + 180, current);
    w_u32(context + 160, color & 0xF7FFFFFF);
    common = clipped_project_run(context + 304, near_depth, width, height, 4, 11, 1, &minimum, &maximum);
    a = r_u16(context + 188);
    if (common & 31) return;
    if ((sint32)(maximum - (uint32)((sint32)(maximum - minimum) >> ((a + 1) & 31))) < (sint32)near_depth) return;
quad_level:
    second = r_u32(list + 4); third = r_u32(list + 8);
    first = r_u32(list); fourth = r_u32(list + 12);
    for (offset = 4; offset <= 8; offset += 2) {
        sint32 y = r_s16(second + offset), z = r_s16(third + offset);
        sint32 x = r_s16(first + offset), w = r_s16(fourth + offset);
        w_u16(pool + 32 + offset, (y + z) >> 1);
        w_u16(pool + 64 + offset, (w + x) >> 1);
        w_u16(pool + 16 + offset, (x + y) >> 1);
        w_u16(pool + 48 + offset, (z + w) >> 1);
        w_u16(pool + offset, (x + y + z + w) >> 2);
    }
    clipped_vector(0, pool + 4);
    width = r_s16(context + 4); height = r_s16(context + 6);
    xport_gte_execute(0x180001);
    for (offset = 2; offset <= 3; ++offset) {
        a = r_u8(second + offset); b = r_u8(third + offset);
        c = r_u8(first + offset); d = r_u8(fourth + offset);
        w_u8(pool + 32 + offset, (a + b) >> 1);
        w_u8(pool + 64 + offset, (d + c) >> 1);
        w_u8(pool + 16 + offset, (c + a) >> 1);
        w_u8(pool + 48 + offset, (b + d) >> 1);
        w_u8(pool + offset, (c + a + b + d) >> 2);
    }
    near_depth = r_u16(context + 8);
    minimum = maximum = 0;
    clipped_project_run(pool, near_depth, width, height, 5, 11, 1, &minimum, &maximum);
    current = r_u32(context + 180);
    clut = (uint32)r_u16(context + 164) << 16;
    texture = r_u32(context + 164);
    for (child = 3; child >= 0; --child) {
        uint32 index = 3 - child, area;
        second = r_u32(list + index * 4 + 4);
        first = r_u32(list + index * 4);
        third = pool + index * 16 + 16;
        if (!child) second = r_u32(list);
        a = r_u16(first); b = r_u16(second); c = r_u16(third);
        if ((a | b | c) & 32) continue;
        xport_gte_write_data(12, r_u32(first + 12));
        xport_gte_write_data(13, r_u32(second + 12));
        xport_gte_write_data(14, r_u32(third + 12));
        xport_gte_execute(0x1400006);
        color = r_u32(context + 160);
        clut = (clut & 0xFFFF0000) | r_u16(first + 2);
        w_u32(current + 4, color);
        texture = (texture & 0xFFFF0000) | r_u16(second + 2);
        w_u32(current + 12, clut);
        a = (color & 0xFFFF0000) | r_u16(third + 2);
        w_u32(current + 20, texture); w_u32(current + 28, a);
        area = xport_gte_read_data(24);
        w_u32(current + 8, xport_gte_read_data(12));
        w_u32(current + 16, xport_gte_read_data(13));
        if (area) {
            w_u32(current + 24, xport_gte_read_data(14));
            w_u8(current + 3, 7); clipped_chain_next(current, current + 32);
            w_u32(context + 176, current); current += 32;
        }
    }
    w_u32(context + 180, current); child = 3;
quad_children:
    while (child >= 0) {
        uint32 previous = (uint32)(child - 1) & 3, can_descend, area, area1, threshold;
        if (child & 1) {
            first = pool + 16 + previous * 16;
            second = r_u32(list + (uint32)child * 4);
            third = pool + 16 + (uint32)child * 16; fourth = pool;
        } else {
            first = r_u32(list + (uint32)child * 4);
            second = pool + 16 + (uint32)child * 16;
            third = pool; fourth = pool + 16 + previous * 16;
        }
        a = r_u16(first); b = r_u16(second); c = r_u16(third); d = r_u16(fourth);
        --child;
        if ((a & b & c & d) & 31) continue;
        can_descend = depth < r_u16(context + 188);
        if ((a | b | c | d) & 32) {
            w_u32(list + 16, first);
            if (!can_descend) continue;
        } else {
            xport_gte_write_data(12, r_u32(second + 12));
            xport_gte_write_data(13, r_u32(first + 12));
            xport_gte_write_data(14, r_u32(third + 12));
            current = r_u32(context + 180);
            clut = (uint32)r_u16(context + 164) << 16;
            xport_gte_execute(0x1400006);
            texture = r_u32(context + 164);
            clut |= r_u16(second + 2);
            texture = (texture & 0xFFFF0000) | r_u16(first + 2);
            w_u32(current + 12, clut);
            clut = (clut & 0xFFFF0000) | r_u16(third + 2);
            w_u32(current + 20, texture);
            texture = (texture & 0xFFFF0000) | r_u16(fourth + 2);
            w_u32(current + 28, clut);
            area = xport_gte_read_data(24);
            xport_gte_write_data(12, r_u32(fourth + 12));
            w_u32(current + 36, texture);
            color = r_u32(context + 156); a = r_u32(second + 12);
            xport_gte_execute(0x1400006);
            w_u32(current + 8, a); w_u32(current + 4, color);
            w_u8(current + 3, 9); clipped_chain_next(current, current + 40);
            threshold = r_u32(context + 184);
            area1 = xport_gte_read_data(24);
            w_u32(current + 32, xport_gte_read_data(12));
            area -= area1;
            w_u32(current + 16, xport_gte_read_data(13));
            if ((sint32)area < 0) area = 0 - area;
            w_u32(current + 24, xport_gte_read_data(14));
            w_u32(list + 16, first);
            if (!(can_descend && (sint32)threshold < (sint32)area)) {
                w_u32(context + 176, current); w_u32(context + 180, current + 40);
                continue;
            }
        }
        pool += 80; list += 16;
        w_u8(context + 196 + (uint32)depth, child); ++depth;
        w_u32(list + 4, second); w_u32(list + 8, third); w_u32(list + 12, fourth);
        goto quad_level;
    }
    --depth; child = r_s8(context + 196 + (uint32)depth);
    list -= 16; pool -= 80;
    if (depth >= 0) goto quad_children;
    tag = r_u32(context + 168); begin = r_u32(context + 172);
    end = r_u32(context + 180); last = r_u32(context + 176);
    if (begin != end) {
        old = r_u8(tag); old |= r_u8(tag + 1) << 8; old |= r_u8(tag + 2) << 16;
        clipped_chain_next(tag, begin); clipped_chain_next(last, old);
    }
}

uint32 gt_clipped_model_triangles(uint32 model, uint32 context, uint32 *source_io, uint32 *model_io, uint32 result, uint32 material, GT_CLIPPED_TEXTURE_DRAW texture_clip)
{
    uint32 gouraud = material == 1 || material == 3, textured = material == 2;
    uint32 textured_gouraud = material == 3;
    uint32 stride = textured_gouraud ? 36 : textured ? 28 : gouraud ? 24 : 16;
    uint32 remaining = r_u16(model + 44 + material * 4);
    uint32 source = material ? r_u32(context + 992) : *source_io;
    uint32 packed, vertices, va, vb, vc, packet;
    *source_io = source;
    if (!remaining) return result;
    packed = r_u32(source);
    packet = r_u32(context + 932);
    vertices = r_u32(context + 940);
    va = vertices + ((packed & 511) << 3);
    vb = vertices + ((packed >> 6) & 0xFF8);
    result = (packed >> 15) & 0xFF8;
    vc = vertices + result;
    do {
        uint32 first = packed, auxiliary, ordering, flags, near_depth;
        uint32 d0, d1, d2, area, facing, depth, reflection, shift;
        uint32 uv0 = 0, uv1 = 0, uv2 = 0, bias;
        sint32 minimum, maximum, winding;
        clipped_vector(0, vc); clipped_vector(1, vb); clipped_vector(2, va);
        vertices = r_u32(context + 940);
        xport_gte_execute(0x280030);
        packed = r_u32(source + stride);
        auxiliary = r_u32(source + 4);
        va = vertices + ((packed & 511) << 3);
        vb = vertices + ((packed >> 6) & 0xFF8);
        vc = vertices + ((packed >> 15) & 0xFF8);
        ordering = r_u32(context + 928);
        shift = r_u16(context + 40);
        flags = xport_gte_read_control(31);
        d0 = xport_gte_read_data(17);
        d1 = xport_gte_read_data(18);
        d2 = xport_gte_read_data(19);
        near_depth = r_u16(context + 8);
        winding = r_s16(context + 908);
        xport_gte_execute(0x1400006);
        minimum = maximum = (sint32)d0;
        if ((sint32)d1 < minimum) minimum = d1;
        if (maximum < (sint32)d1) maximum = d1;
        if ((sint32)d2 < minimum) minimum = d2;
        if (maximum < (sint32)d2) maximum = d2;
        --remaining;
        area = xport_gte_read_data(24);
        if (winding) area = 0 - area;
        result = minimum;
        if (maximum < (sint32)near_depth) goto flat_next;
        depth = (uint32)(auxiliary >> 31 ? maximum : minimum) << (shift & 31);
        facing = area & first;
        if ((sint32)flags < 0) {
            facing = 0;
            if ((sint32)first < 0) {
                clipped_save_polygon(context, 3);
                facing = clipped_facing_overflow(context, winding, &result);
            }
        }
        depth = (sint32)depth >> 13;
        if ((sint32)facing < 0) goto flat_next;
        reflection = r_u32(context + 912) & first;
        if (textured && (sint32)area < 0) area = 0 - area;
        if ((sint32)depth >= 4096) depth = 4095;
        result = depth << 2;
        ordering += result;
        w_u32(context + 396, xport_gte_read_data(12));
        w_u32(context + 364, xport_gte_read_data(13));
        w_u32(context + 332, xport_gte_read_data(14));
        if (!clipped_screen(context, 3, &flags, &result)) goto flat_next;
        if (reflection) {
            uint32 normals, third_index, first_u, first_v, second_u, second_v;
            uint32 third_u, third_v, color, texture, normal0, normal1, normal2, clip_result;
            clipped_save_vector(0, context + 388);
            clipped_save_vector(1, context + 356);
            if ((sint32)flags < 0) {
                clipped_save_vector(2, context + 324);
                clipped_save_vector(0, context + 788);
                clipped_save_vector(1, context + 780);
                clipped_save_vector(2, context + 772);
            }
            normals = r_u32(context + 944);
            third_index = r_u32(source + 8);
            normal0 = normals + ((auxiliary >> 6) & 0x1FF8);
            normal1 = normals + ((auxiliary >> 16) & 0x1FF8);
            clipped_vector(0, normal0);
            xport_gte_execute(0x4A2012);
            color = r_u32(context + 968);
            clipped_vector(1, normal1);
            first_u = xport_gte_read_data(9);
            first_v = xport_gte_read_data(10);
            w_u8(packet + 12, first_u); w_u8(packet + 13, first_v);
            xport_gte_execute(0x4AA012);
            normal2 = normals + ((third_index & 1023) << 3);
            clipped_vector(0, normal2);
            second_u = xport_gte_read_data(9);
            second_v = xport_gte_read_data(10);
            w_u8(packet + 20, second_u); w_u8(packet + 21, second_v);
            xport_gte_execute(0x4A2012);
            texture = r_u32(context + 916);
            if ((sint32)flags >= 0) {
                w_u32(packet, 0x07000000);
                w_u32(packet + 4, color);
                w_u16(packet + 14, texture); w_u16(packet + 22, texture >> 16);
            } else {
                w_u16(context + 184, 3);
                w_u16(context + 336, (first_u << 7) | 64);
                w_u16(context + 338, (first_v << 7) | 64);
                w_u16(context + 368, (second_u << 7) | 64);
                w_u32(context + 168, ordering); w_u32(context + 172, packet);
                w_u32(context + 156, color);
                w_u16(context + 164, texture); w_u16(context + 166, texture >> 16);
                w_u16(context + 370, (second_v << 7) | 64);
            }
            third_u = xport_gte_read_data(9);
            third_v = xport_gte_read_data(10);
            w_u8(packet + 28, third_u); w_u8(packet + 29, third_v);
            if ((sint32)flags >= 0) {
                w_u32(packet + 24, xport_gte_read_data(12));
                w_u32(packet + 16, xport_gte_read_data(13));
                w_u32(packet + 8, xport_gte_read_data(14));
                result = packet << 8;
                clipped_link(ordering, packet);
                packet += 32;
                if (textured) {
                    clipped_vector(0, context + 388);
                    clipped_vector(1, context + 356);
                }
            } else {
                w_u16(context + 400, (third_u << 7) | 64);
                w_u16(context + 402, (third_v << 7) | 64);
                w_u32(context + 996, remaining); w_u32(context + 1000, packed);
                clip_result = texture_clip(context);
                packet = r_u32(context + 180);
                remaining = r_u32(context + 996); packed = r_u32(context + 1000);
                flags = 0xFFFFFFFF;
                if (!clip_result) goto flat_restore;
                clipped_vector(0, context + 788);
                clipped_vector(1, context + 780);
                clipped_vector(2, context + 772);
                if (textured) area = 800;
            }
        }
        xport_gte_write_data(6, r_u32(source + 12));
        if (gouraud) {
            xport_gte_write_data(20, r_u32(source + (textured_gouraud ? 28 : 16)));
            xport_gte_write_data(21, r_u32(source + (textured_gouraud ? 32 : 20)));
        }
        if (textured || textured_gouraud) {
            uv0 = r_u32(source + 16);
            bias = r_u32(context + 904);
            uv1 = r_u32(source + 20); uv2 = r_u32(source + 24);
            uv0 += bias;
            if (textured && (sint32)area >= 800) flags = 0xFFFFFFFF;
        }
        if ((sint32)flags < 0) {
            if (textured) w_u16(context + 188, 5);
            w_u32(context + 996, remaining); w_u32(context + 1000, packed);
            w_u32(context + 168, ordering); w_u32(context + 172, packet);
            if (textured) {
                w_u32(context + 184, 1152);
                w_u32(context + 156, xport_gte_read_data(6));
                w_u32(context + 164, uv1); w_u16(context + 164, uv0 >> 16);
                clipped_save_vector(0, context + 340);
                clipped_save_vector(1, context + 324);
                clipped_save_vector(2, context + 308);
                w_u16(context + 306, uv0); w_u16(context + 322, uv1); w_u16(context + 338, uv2);
                clipped_textured_triangle_subdivide(context);
            } else {
                w_u16(context + 184, 3);
                clipped_save_polygon(context, 3);
                if (textured_gouraud) {
                    w_u32(context + 164, uv1); w_u16(context + 164, uv0 >> 16);
                    w_u16(context + 336, ((uv0 << 7) & 0x7F80) | 64);
                    w_u16(context + 338, ((uv0 >> 1) & 0x7F80) | 64);
                    w_u16(context + 368, ((uv1 << 7) & 0x7F80) | 64);
                    w_u16(context + 370, ((uv1 >> 1) & 0x7F80) | 64);
                    w_u16(context + 400, ((uv2 << 7) & 0x7F80) | 64);
                    w_u16(context + 402, ((uv2 >> 1) & 0x7F80) | 64);
                }
                w_u32(context + 156, xport_gte_read_data(6));
                if (gouraud) {
                    w_u32(context + 340, xport_gte_read_data(6));
                    w_u32(context + 372, xport_gte_read_data(20));
                    w_u32(context + 404, xport_gte_read_data(21));
                    if (textured_gouraud) gtmain_polygon_clip_textured_gouraud(context);
                    else gtmain_polygon_clip_gouraud(context);
                } else gtmain_polygon_clip_flat(context);
            }
            packet = r_u32(context + 180);
            remaining = r_u32(context + 996); packed = r_u32(context + 1000);
flat_restore:
            result = clipped_restore_lights(context);
        } else {
            w_u32(packet, textured_gouraud ? 0x09000000 : textured ? 0x07000000 : gouraud ? 0x06000000 : 0x04000000);
            if (textured || textured_gouraud) {
                w_u32(packet + 12, uv0);
                w_u32(packet + (textured_gouraud ? 24 : 20), uv1);
                w_u32(packet + (textured_gouraud ? 36 : 28), uv2);
            }
            w_u32(packet + 8, xport_gte_read_data(14));
            w_u32(packet + (textured_gouraud ? 20 : material ? 16 : 12), xport_gte_read_data(13));
            w_u32(packet + (textured_gouraud ? 32 : material ? 24 : 16), xport_gte_read_data(12));
            w_u32(packet + 4, xport_gte_read_data(6));
            if (gouraud) {
                w_u32(packet + (textured_gouraud ? 16 : 12), xport_gte_read_data(20));
                w_u32(packet + (textured_gouraud ? 28 : 20), xport_gte_read_data(21));
            }
            result = packet << 8;
            clipped_link(ordering, packet);
            packet += textured_gouraud ? 40 : textured ? 32 : gouraud ? 28 : 20;
        }
flat_next:
        source += stride;
    } while (remaining);
    *model_io = r_u32(context + 936);
    w_u32(context + 992, source);
    w_u32(context + 932, packet);
    *source_io = source;
    return result;
}

uint32 gt_clipped_model_quads(uint32 model, uint32 context, uint32 *source_io, uint32 *model_io, uint32 result, uint32 material, GT_CLIPPED_TEXTURE_DRAW texture_clip)
{
    uint32 gouraud = material == 1 || material == 3, textured = material == 2;
    uint32 textured_gouraud = material == 3;
    uint32 remaining = r_u16(model + 46 + material * 4), source = r_u32(context + 992);
    uint32 packet, packed, vertices, va, vb, vc;
    *source_io = source;
    if (!remaining) return result;
    packet = r_u32(context + 932);
    packed = r_u32(source);
    vertices = r_u32(context + 940);
    va = vertices + ((packed & 511) << 3);
    vb = vertices + ((packed >> 6) & 0xFF8);
    result = (packed >> 15) & 0xFF8;
    vc = vertices + result;
    do {
        uint32 first = packed, auxiliary, xy, z, flags, ordering, area0, area1;
        uint32 d0, d1, d2, d3, near_depth, shift, depth, facing, reflection, area = 0;
        uint32 uv0 = 0, uv1 = 0, uv2 = 0, bias;
        sint32 winding, minimum, maximum;
        clipped_vector(0, vb); clipped_vector(1, vc);
        clipped_save_vector(0, context + 356);
        clipped_vector(2, va);
        vertices = r_u32(context + 940);
        xport_gte_execute(0x280030);
        auxiliary = r_u32(source + 4);
        packed = r_u32(source + (textured_gouraud ? 40 : material ? 28 : 16));
        result = vertices + ((auxiliary & 511) << 3);
        xy = r_u32(result); z = r_u32(result + 4);
        w_u32(context + 1004, xport_gte_read_data(12));
        w_u32(context + 364, xport_gte_read_data(12));
        flags = xport_gte_read_control(31);
        winding = r_s16(context + 908);
        ordering = r_u32(context + 928);
        xport_gte_execute(0x1400006);
        va = vertices + ((packed & 511) << 3);
        vb = vertices + ((packed >> 6) & 0xFF8);
        xport_gte_write_data(0, xy); xport_gte_write_data(1, z);
        area0 = xport_gte_read_data(24);
        d0 = xport_gte_read_data(17); d1 = xport_gte_read_data(18); d2 = xport_gte_read_data(19);
        near_depth = r_u16(context + 8); shift = r_u16(context + 40);
        xport_gte_execute(0x180001);
        vc = vertices + ((packed >> 15) & 0xFF8);
        if (!winding) area0 = 0 - area0;
        minimum = maximum = (sint32)d0;
        if ((sint32)d1 < minimum) minimum = d1;
        if (maximum < (sint32)d1) maximum = d1;
        if ((sint32)d2 < minimum) minimum = d2;
        if (maximum < (sint32)d2) maximum = d2;
        --remaining;
        flags |= xport_gte_read_control(31);
        d3 = xport_gte_read_data(19);
        xport_gte_execute(0x1400006);
        if (maximum < (sint32)d3) maximum = d3;
        if ((sint32)d3 < minimum) minimum = d3;
        result = maximum < (sint32)near_depth;
        if (result) goto quad_next;
        depth = (uint32)(auxiliary >> 31 ? maximum : minimum) << (shift & 31);
        area1 = xport_gte_read_data(24);
        if (winding) area1 = 0 - area1;
        facing = first & area0 & area1;
        if ((sint32)flags < 0) {
            facing = 0;
            if ((sint32)first < 0) {
                clipped_save_vector(1, context + 388);
                clipped_save_vector(2, context + 324);
                facing = clipped_facing_overflow(context, winding, &result);
            }
        }
        depth = (sint32)depth >> 13;
        if ((sint32)facing < 0) goto quad_next;
        reflection = r_u32(context + 912) & first;
        if ((sint32)depth >= 4096) depth = 4095;
        result = depth << 2;
        ordering += result;
        w_u32(context + 396, xport_gte_read_data(12));
        w_u32(context + 332, xport_gte_read_data(13));
        w_u32(context + 428, xport_gte_read_data(14));
        if (textured) {
            if ((sint32)area0 < 0) area0 = 0 - area0;
            if ((sint32)area1 < 0) area1 = 0 - area1;
            area = area0 + area1;
        }
        if (!clipped_screen(context, 4, &flags, &result)) goto quad_next;
        if (reflection) {
            uint32 normals, indices, u0, v0, u1, v1, u2, v2, u3, v3;
            uint32 a, b, texture, color, clip_result;
            clipped_save_vector(0, context + 420);
            clipped_save_vector(1, context + 388);
            if ((sint32)flags < 0) {
                clipped_save_vector(2, context + 324);
                clipped_save_vector(0, context + 796);
                clipped_save_vector(1, context + 788);
                clipped_save_vector(2, context + 772);
                a = r_u32(context + 356); b = r_u32(context + 360);
                w_u32(context + 780, a); w_u32(context + 784, b);
            }
            normals = r_u32(context + 944);
            indices = r_u32(source + 8);
            clipped_vector(0, normals + ((auxiliary >> 6) & 0x1FF8));
            xport_gte_execute(0x4A2012);
            clipped_vector(1, normals + ((auxiliary >> 16) & 0x1FF8));
            u0 = xport_gte_read_data(9); v0 = xport_gte_read_data(10);
            w_u8(packet + 12, u0); w_u8(packet + 13, v0);
            xport_gte_execute(0x4AA012);
            clipped_vector(0, normals + ((indices & 1023) << 3));
            u1 = xport_gte_read_data(9); v1 = xport_gte_read_data(10);
            w_u8(packet + 20, u1); w_u8(packet + 21, v1);
            xport_gte_execute(0x4A2012);
            clipped_vector(1, normals + ((indices >> 7) & 0x1FF8));
            u2 = xport_gte_read_data(9); v2 = xport_gte_read_data(10);
            w_u8(packet + 36, u2); w_u8(packet + 37, v2);
            xport_gte_execute(0x4AA012);
            texture = r_u32(context + 916);
            color = r_u32(context + 972);
            if ((sint32)flags < 0) {
                w_u16(context + 336, (u0 << 7) | 64); w_u16(context + 338, (v0 << 7) | 64);
                w_u16(context + 368, (u1 << 7) | 64); w_u16(context + 370, (v1 << 7) | 64);
                w_u16(context + 400, (u2 << 7) | 64); w_u16(context + 402, (v2 << 7) | 64);
                w_u32(context + 168, ordering); w_u32(context + 172, packet);
                w_u16(context + 184, 4); w_u32(context + 156, color);
                w_u16(context + 164, texture); w_u16(context + 166, texture >> 16);
            } else {
                w_u32(packet + 4, color); w_u32(packet, 0x09000000);
                w_u16(packet + 22, texture >> 16); w_u16(packet + 14, texture);
            }
            u3 = xport_gte_read_data(9); v3 = xport_gte_read_data(10);
            w_u8(packet + 28, u3); w_u8(packet + 29, v3);
            if ((sint32)flags >= 0) {
                a = r_u32(context + 1004);
                w_u32(packet + 32, xport_gte_read_data(12));
                w_u32(packet + 8, xport_gte_read_data(13));
                w_u32(packet + 24, xport_gte_read_data(14));
                w_u32(packet + 16, a);
                result = packet << 8;
                clipped_link(ordering, packet);
                packet += 40;
                if (textured) {
                    clipped_vector(0, context + 420);
                    clipped_vector(1, context + 388);
                }
            } else {
                w_u16(context + 432, (u3 << 7) | 64); w_u16(context + 434, (v3 << 7) | 64);
                w_u32(context + 992, source); w_u32(context + 996, remaining); w_u32(context + 1000, packed);
                w_u32(context + 976, va); w_u32(context + 980, vb); w_u32(context + 984, vc);
                clip_result = texture_clip(context);
                packet = r_u32(context + 180);
                source = r_u32(context + 992); remaining = r_u32(context + 996); packed = r_u32(context + 1000);
                va = r_u32(context + 976); vb = r_u32(context + 980); vc = r_u32(context + 984);
                flags = 0xFFFFFFFF;
                if (!clip_result) goto quad_restore;
                clipped_vector(0, context + 796);
                clipped_vector(1, context + 788);
                clipped_vector(2, context + 772);
                a = r_u32(context + 780); b = r_u32(context + 784);
                if (textured) area = 1568;
                w_u32(context + 356, a); w_u32(context + 360, b);
            }
        }
        xport_gte_write_data(6, r_u32(source + 12));
        if (gouraud) {
            xport_gte_write_data(20, r_u32(source + (textured_gouraud ? 28 : 16)));
            xport_gte_write_data(21, r_u32(source + (textured_gouraud ? 32 : 20)));
            xport_gte_write_data(22, r_u32(source + (textured_gouraud ? 36 : 24)));
        }
        if (textured || textured_gouraud) {
            uv0 = r_u32(source + 16); bias = r_u32(context + 904);
            if (textured_gouraud) { uv2 = r_u32(source + 24); uv1 = r_u32(source + 20); }
            else { uv1 = r_u32(source + 20); uv2 = r_u32(source + 24); }
            uv0 += bias;
            if (textured && (sint32)area >= 1568) flags = 0xFFFFFFFF;
        }
        if ((sint32)flags < 0) {
            uint32 saved_xy = 0, saved_z = 0;
            if (textured) {
                saved_xy = r_u32(context + 356); saved_z = r_u32(context + 360);
                w_u16(context + 188, 5);
            }
            w_u32(context + 992, source); w_u32(context + 996, remaining); w_u32(context + 1000, packed);
            w_u32(context + 976, va); w_u32(context + 980, vb); w_u32(context + 984, vc);
            w_u32(context + 168, ordering); w_u32(context + 172, packet);
            if (textured) {
                w_u32(context + 184, 2048);
                w_u32(context + 324, saved_xy); w_u32(context + 328, saved_z);
                w_u32(context + 156, xport_gte_read_data(6));
                w_u32(context + 164, uv1); w_u16(context + 164, uv0 >> 16);
                w_u16(context + 306, uv0); w_u16(context + 322, uv1); w_u16(context + 338, uv2);
                w_u32(context + 352, uv2);
                clipped_save_vector(0, context + 356);
                clipped_save_vector(1, context + 340);
                clipped_save_vector(2, context + 308);
                clipped_textured_quad_subdivide(context);
            } else {
                w_u16(context + 184, 4);
                if (textured_gouraud) {
                    w_u32(context + 164, uv1); w_u16(context + 164, uv0 >> 16);
                    w_u16(context + 336, ((uv0 << 7) & 0x7F80) | 64);
                    w_u16(context + 338, ((uv0 >> 1) & 0x7F80) | 64);
                    w_u16(context + 368, ((uv1 << 7) & 0x7F80) | 64);
                    w_u16(context + 370, ((uv1 >> 1) & 0x7F80) | 64);
                    w_u16(context + 432, (((uv2 >> 16) << 7) & 0x7F80) | 64);
                    w_u16(context + 400, ((uv2 << 7) & 0x7F80) | 64);
                    w_u16(context + 402, ((uv2 >> 1) & 0x7F80) | 64);
                    w_u16(context + 434, ((uv2 >> 17) & 0x7F80) | 64);
                }
                clipped_save_vector(0, context + 420); clipped_save_vector(1, context + 388); clipped_save_vector(2, context + 324);
                w_u32(context + 156, xport_gte_read_data(6));
                if (gouraud) {
                    w_u32(context + 340, xport_gte_read_data(6));
                    w_u32(context + 372, xport_gte_read_data(20));
                    w_u32(context + 404, xport_gte_read_data(21));
                    w_u32(context + 436, xport_gte_read_data(22));
                    if (textured_gouraud) gtmain_polygon_clip_textured_gouraud(context);
                    else gtmain_polygon_clip_gouraud(context);
                } else gtmain_polygon_clip_flat(context);
            }
            packet = r_u32(context + 180);
            source = r_u32(context + 992); remaining = r_u32(context + 996); packed = r_u32(context + 1000);
            va = r_u32(context + 976); vb = r_u32(context + 980); vc = r_u32(context + 984);
quad_restore:
            result = clipped_restore_lights(context);
        } else {
            uint32 saved_screen;
            w_u32(packet, textured_gouraud ? 0x0C000000 : textured ? 0x09000000 : gouraud ? 0x08000000 : 0x05000000);
            if (textured || textured_gouraud) {
                w_u32(packet + 12, uv0);
                w_u32(packet + (textured_gouraud ? 24 : 20), uv1);
                w_u32(packet + (textured_gouraud ? 48 : 36), uv2);
                w_u16(packet + (textured_gouraud ? 36 : 28), uv2 >> 16);
            }
            saved_screen = r_u32(context + 1004);
            w_u32(packet + (textured_gouraud ? 44 : material ? 32 : 20), xport_gte_read_data(12));
            w_u32(packet + 8, xport_gte_read_data(13));
            w_u32(packet + (textured_gouraud ? 32 : material ? 24 : 16), xport_gte_read_data(14));
            w_u32(packet + (textured_gouraud ? 20 : material ? 16 : 12), saved_screen);
            w_u32(packet + 4, xport_gte_read_data(6));
            if (gouraud) {
                w_u32(packet + (textured_gouraud ? 16 : 12), xport_gte_read_data(20));
                w_u32(packet + (textured_gouraud ? 40 : 28), xport_gte_read_data(21));
                w_u32(packet + (textured_gouraud ? 28 : 20), xport_gte_read_data(22));
            }
            result = packet << 8;
            clipped_link(ordering, packet);
            packet += textured_gouraud ? 52 : textured ? 40 : gouraud ? 36 : 24;
        }
quad_next:
        source += textured_gouraud ? 40 : material ? 28 : 16;
    } while (remaining);
    if (!textured_gouraud) *model_io = r_u32(context + 936);
    w_u32(context + 992, source); w_u32(context + 932, packet);
    *source_io = source;
    return result;
}

/* original GTOS polygon streams and inline subdivision, audited from full MIPS */
uint32 sub_80033DDC(uint32 model, uint32 context)
{
    uint32 source, result;
    FUNCTION_MARKER(0x80033DDC, "GTOS.EXE");
    source = r_u32(model + 8); result = source;
    w_u32(context + 992, source);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 0, gtos_model_clip_texture);
    result = gt_clipped_model_quads(model, context, &source, &model, result, 0, gtos_model_clip_texture);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 1, gtos_model_clip_texture);
    result = gt_clipped_model_quads(model, context, &source, &model, result, 1, gtos_model_clip_texture);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 2, gtos_model_clip_texture);
    result = gt_clipped_model_quads(model, context, &source, &model, result, 2, gtos_model_clip_texture);
    result = gt_clipped_model_triangles(model, context, &source, &model, result, 3, gtos_model_clip_texture);
    return gt_clipped_model_quads(model, context, &source, &model, result, 3, gtos_model_clip_texture);
}
