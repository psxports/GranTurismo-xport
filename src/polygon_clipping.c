#include "game_services.h"
#include "game_state.h"
#include "psx_gte.h"
#include "polygon_clipping.h"

static void clip_intersection(CLIP_VERTEX *point, const CLIP_VERTEX *inside, const CLIP_VERTEX *outside, uint32 plane, uint32 textured, uint32 gouraud)
{
    uint32 distance = inside->distance[plane];
    uint32 a = inside->position.xy, b = outside->position.xy;
    gte_ctc2(distance, 26);
    gte_ctc2(distance - outside->distance[plane], 4);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 4096);
    xport_gte_execute(0x180001);
    gte_ctc2(a, 8);
    gte_ctc2(b, 10);
    gte_ctc2(a & 0xFFFF0000 | b & 0xFFFF, 9);
    gte_ctc2(inside->position.z, 11);
    gte_ctc2(outside->position.z, 12);
    uint32 fraction = (sint32)xport_gte_read_data(24) >> 4;
    gte_ctc2((uint16)geometry_workspace.view.distance, 26);
    xport_gte_write_data(2, 4096 - fraction & 0xFFFF);
    xport_gte_write_data(3, fraction);
    xport_gte_execute(0x4AE012);
    if (textured)
    {
        gte_ctc2(inside->u, 16);
        gte_ctc2(inside->v, 19);
        gte_ctc2(outside->u, 17);
        gte_ctc2(outside->v, 20);
    }
    uint32 x = xport_gte_read_data(9), y = xport_gte_read_data(10), z = xport_gte_read_data(11);
    if (gouraud)
        xport_gte_write_data(8, fraction);
    if (!plane)
        z = geometry_workspace.view.near_z;
    if (textured)
        xport_gte_execute(0x4CE012);
    point->position.xy = (uint16)x | y << 16;
    point->position.z = (uint16)z;
    gte_ctc2(4096, 4);
    model_vector_load(0, &point->position);
    if (textured)
    {
        point->u = (uint16)xport_gte_read_data(9);
        point->v = (uint16)xport_gte_read_data(11);
    }
    xport_gte_execute(0x180001);
    rotation_load(&geometry_workspace.view.horizontal, 8);
    gte_ctc2(geometry_workspace.view.vertical.word[0], 16);
    point->screen = xport_gte_read_data(14);
    gte_ctc2(geometry_workspace.view.vertical.word[1], 17);
    xport_gte_execute(0x4A6012);
    for (uint32 i = 2; i < 5; ++i)
    {
        gte_ctc2(geometry_workspace.view.vertical.word[i], 16 + i);
    }
    a = xport_gte_read_data(9);
    b = xport_gte_read_data(10);
    xport_gte_execute(0x4C6012);
    if (gouraud)
    {
        xport_gte_write_data(6, outside->color);
        gte_ctc2((inside->color & 255) << 4, 21);
        gte_ctc2(inside->color >> 4 & 0xFF0, 22);
        gte_ctc2(inside->color >> 12 & 0xFF0, 23);
    }
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    if (gouraud)
        xport_gte_execute(0x780010);
    point->distance[1] = (sint16)a;
    point->distance[2] = (sint16)b;
    point->distance[3] = (sint16)x;
    point->distance[4] = (sint16)y;
    point->flags = (a >> 31) << 1 | (b >> 31) << 2 | (x >> 31) << 3 | (y >> 31) << 4;
    if (gouraud)
        point->color = xport_gte_read_data(22);
}

void polygon_clip_restore(void)
{
    gte_ctc2(geometry_workspace.fog_coefficient, 27);
    gte_ctc2(geometry_workspace.fog_offset, 28);
    for (uint32 i = 0; i < 3; ++i)
    {
        gte_ctc2(geometry_workspace.fog_color[i], 21 + i);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        gte_ctc2(geometry_workspace.origin[i], 5 + i);
    }
    rotation_load(&geometry_workspace.transform, 0);
}

uint32 polygon_clip_vertices(CLIP_VERTEX *vertices[15], uint32 textured, uint32 gouraud)
{
    POLYGON_CHAIN *chain = &geometry_workspace.chain;
    uint32 every = 0xFFFFFFFF, either = 0;
    uint32 count = chain->clip_count;
    if (count != 3 && count != 4)
        game_failure("polygon vertex count", count);
    CLIP_VERTEX *pool = geometry_workspace.clip;
    model_vector_load(0, &pool->position);
    xport_gte_execute(0x180001);
    rotation_load(&geometry_workspace.view.horizontal, 8);
    rotation_load(&geometry_workspace.view.vertical, 16);
    chain->last = chain->cursor = chain->first;
    for (uint32 i = 0; i < count; ++i)
    {
        CLIP_VERTEX *point = vertices[i] = &pool[i];
        uint32 x = xport_gte_read_data(9), y = xport_gte_read_data(10), z = xport_gte_read_data(11);
        point->screen = xport_gte_read_data(14);
        xport_gte_execute(0x4BE012);
        point->position.xy = (uint16)x | y << 16;
        point->position.z = (uint16)z;
        model_vector_load(0, &point->position);
        uint32 left = xport_gte_read_data(9), right = xport_gte_read_data(10);
        z -= geometry_workspace.view.near_z;
        xport_gte_execute(0x4C6012);
        uint32 top = xport_gte_read_data(9), bottom = xport_gte_read_data(10);
        model_vector_load(0, &pool[i + 1].position);
        xport_gte_execute(0x180001);
        point->distance[0] = (sint16)z;
        point->distance[1] = (sint16)left;
        point->distance[2] = (sint16)right;
        point->distance[3] = (sint16)top;
        point->distance[4] = (sint16)bottom;
        point->flags = z >> 31 | (left >> 31) << 1 | (right >> 31) << 2 | (top >> 31) << 3 | (bottom >> 31) << 4;
        every &= point->flags;
        either |= point->flags;
    }
    if (every)
        return 0;
    gte_ctc2(1, 27);
    gte_ctc2(0, 28);
    gte_ctc2(0, 5);
    gte_ctc2(0, 6);
    gte_ctc2(0, 7);
    gte_ctc2(4096, 0);
    gte_ctc2(0, 1);
    gte_ctc2(4096, 2);
    gte_ctc2(0, 3);
    gte_ctc2(4096, 4);

    /* four corners plus two intersections per plane and one closing pointer */
    CLIP_VERTEX *other[15], **input = vertices, **output = other;
    uint32 used = count;
    for (uint32 plane = 0; plane < 5 && either; ++plane)
    {
        uint32 mask = 1u << plane;
        if (!(either & mask))
            continue;
        either &= ~mask;
        input[count] = input[0];
        uint32 written = 0, budget = 2;
        for (uint32 i = 0; i < count; ++i)
        {
            CLIP_VERTEX *a = input[i], *b = input[i + 1];
            if (!(a->flags & mask))
                output[written++] = a;
            if ((a->flags ^ b->flags) & mask && budget)
            {
                --budget;
                CLIP_VERTEX *inside = (a->flags & mask) ? b : a;
                CLIP_VERTEX *outside = (a->flags & mask) ? a : b;
                if (inside->distance[plane])
                {
                    CLIP_VERTEX *point = &pool[used++];
                    clip_intersection(point, inside, outside, plane, textured, gouraud);
                    output[written++] = point;
                }
            }
        }
        chain->clip_count = (sint16)written;
        if (written < 3)
        {
            polygon_clip_restore();
            return 0;
        }
        count = written;
        CLIP_VERTEX **swap = input;
        input = output;
        output = swap;
    }
    if (input != vertices)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            vertices[i] = input[i];
        }
    }
    return count;
}

static void polygon_store_data(uint32 index, uint8 *destination)
{
    ((uint32 *)destination)[0] = xport_gte_read_data(index);
}

static uint32 polygon_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 polygon_uv(const SPLIT_VERTEX *point, uint32 carrier)
{
    return carrier & 0xFFFF0000 | point->uv;
}

static uint32 polygon_area(const SPLIT_VERTEX *a, const SPLIT_VERTEX *b, const SPLIT_VERTEX *c)
{
    gte_lwc2(12, a->screen);
    gte_lwc2(13, b->screen);
    gte_lwc2(14, c->screen);
    xport_gte_execute(0x1400006);
    return xport_gte_read_data(24);
}

static void polygon_chain_accept(uint8 *packet, uint32 bytes)
{
    geometry_workspace.chain.last = packet;
    geometry_workspace.chain.cursor = packet + bytes;
}

static void polygon_chain_tag(uint8 *packet, uint32 bytes)
{
    packet[3] = (uint8)(bytes / 4 - 1);
    ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + bytes;
}

void polygon_midpoints(SPLIT_VERTEX *const points[], SPLIT_VERTEX *pool, uint32 quad, uint32 clipped)
{
    uint32 count = quad ? 4 : 3;
    SPLIT_VERTEX *edges = pool + (quad != 0);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 sum = 0;
        for (uint32 i = 0; i < count; ++i)
        {
            sint32 a = points[i]->position.v[axis];
            sint32 b = points[(i + 1) % count]->position.v[axis];
            edges[i].position.v[axis] = (sint16)((a + b) >> 1);
            sum += a;
        }
        if (quad)
            pool->position.v[axis] = (sint16)(sum >> 2);
    }
    if (!clipped)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            model_vector_load(2 * i, &pool[i].position);
        }
        xport_gte_execute(0x280030);
    }
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 sum = 0;
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 a = points[i]->texel[axis];
            uint32 b = points[(i + 1) % count]->texel[axis];
            edges[i].texel[axis] = (uint8)((a + b) >> 1);
            sum += a;
        }
        if (quad)
            pool->texel[axis] = (uint8)(sum >> 2);
        if (!axis && !clipped)
        {
            for (uint32 i = 0; i < 3; ++i)
            {
                pool[i].screen = xport_gte_read_data(12 + i);
            }
            if (quad)
            {
                model_vector_load(2, &pool[3].position);
                model_vector_load(4, &pool[4].position);
                xport_gte_execute(0x280030);
            }
        }
    }
    if (quad && !clipped)
    {
        pool[3].screen = xport_gte_read_data(13);
        pool[4].screen = xport_gte_read_data(14);
    }
}

void polygon_positions_save(uint32 quad)
{
    SPLIT_VERTEX *points = geometry_workspace.split;
    points[quad ? 3 : 2].position.xy = xport_gte_read_data(0);
    points[quad ? 3 : 2].position.z = xport_gte_read_data(1);
    points[quad ? 2 : 1].position.xy = xport_gte_read_data(2);
    points[quad ? 2 : 1].position.z = xport_gte_read_data(3);
    points[0].position.xy = xport_gte_read_data(4);
    points[0].position.z = xport_gte_read_data(5);
}

void polygon_split_setup(uint8 *table, uint8 *packet, uint32 quad, uint32 uv0, uint32 uv1, uint32 uv2, uint32 color)
{
    POLYGON_CHAIN *chain = &geometry_workspace.chain;
    SPLIT_VERTEX *points = geometry_workspace.split;
    chain->split_depth = 5;
    chain->ordering = table;
    chain->first = packet;
    chain->split_area = quad ? 2048 : 1152;
    chain->color = color;
    chain->texture = uv1;
    chain->clut = (uint16)(uv0 >> 16);
    points[0].uv = (uint16)uv0;
    points[1].uv = (uint16)uv1;
    points[2].uv = (uint16)uv2;
    if (quad)
        points[3].uv = (uint16)(uv2 >> 16);
    points[2].screen = xport_gte_read_data(12);
    points[quad ? 0 : 1].screen = xport_gte_read_data(13);
    points[quad ? 3 : 0].screen = xport_gte_read_data(14);
}

static void polygon_triangle_split(SPLIT_VERTEX *const p[3], uint32 depth)
{
    SPLIT_VERTEX pool[3] = {0}, *m[3] = {pool, pool + 1, pool + 2};
    uint8 *packet;
    uint32 area, carrier_a, carrier_b;
    sint32 child;
    polygon_midpoints(p, pool, 0, 0);
    carrier_a = (geometry_workspace.chain.texture & 0xFFFF) << 16;
    carrier_b = geometry_workspace.chain.texture;
    packet = geometry_workspace.chain.cursor;
    for (child = 2; child >= 0; --child)
    {
        uint32 previous = child == 0 ? 2 : child - 1u;
        area = polygon_area(p[child], m[previous], p[previous]);
        packet[3] = (uint8)7;
        /* preserve the unused upper half of the original UV word */
        ((uint32 *)packet)[7] = polygon_uv(p[previous], 0x1F800000);
        ((uint32 *)packet)[3] = polygon_uv(p[child], carrier_a);
        ((uint32 *)packet)[5] = polygon_uv(m[previous], carrier_b);
        polygon_chain_tag(packet, 32);
        polygon_store_data(12, packet + 8);
        polygon_store_data(13, packet + 16);
        if (area != 0)
        {
            polygon_store_data(14, packet + 24);
            ((uint32 *)packet)[1] = geometry_workspace.chain.color;
            geometry_workspace.chain.last = packet;
            packet += 32u;
        }
    }
    geometry_workspace.chain.cursor = packet;
    for (child = 3; child >= 0; --child)
    {
        SPLIT_VERTEX *a, *b, *c;
        if (child == 3)
        {
            a = m[1];
            b = m[0];
            c = m[2];
        }
        else
        {
            a = m[child];
            b = p[child];
            c = m[child == 0 ? 2 : child - 1];
        }
        area = polygon_area(a, b, c);
        packet = geometry_workspace.chain.cursor;
        ((uint32 *)packet)[3] = polygon_uv(a, carrier_a);
        ((uint32 *)packet)[5] = polygon_uv(b, carrier_b);
        polygon_store_data(12, packet + 8);
        polygon_store_data(13, packet + 16);
        polygon_store_data(14, packet + 24);
        if ((sint32)polygon_abs(area) >= (sint32)geometry_workspace.chain.split_area && depth < geometry_workspace.chain.split_depth)
        {
            SPLIT_VERTEX *next[] = {b, a, c};
            polygon_triangle_split(next, depth + 1);
        }
        else
        {
            ((uint32 *)packet)[1] = geometry_workspace.chain.color;
            ((uint32 *)packet)[7] = polygon_uv(c, carrier_b);
            polygon_chain_tag(packet, 32);
            polygon_chain_accept(packet, 32);
        }
    }
}

static void polygon_quad_split(SPLIT_VERTEX *const p[4], uint32 depth)
{
    SPLIT_VERTEX pool[5] = {0}, *mids = pool, *edge[4] = {pool + 1, pool + 2, pool + 3, pool + 4};
    uint8 *packet;
    uint32 i, first, second, carrier_a, carrier_b;
    sint32 child;
    polygon_midpoints(p, pool, 1, 0);
    carrier_a = (geometry_workspace.chain.texture & 0xFFFF) << 16;
    carrier_b = geometry_workspace.chain.texture;
    packet = geometry_workspace.chain.cursor;
    for (i = 0; i < 4; ++i)
    {
        uint32 area = polygon_area(p[i], p[i + 1 & 3], edge[i]);
        ((uint32 *)packet)[1] = geometry_workspace.chain.alternate_color;
        ((uint32 *)packet)[3] = polygon_uv(p[i], carrier_a);
        ((uint32 *)packet)[5] = polygon_uv(p[i + 1 & 3], carrier_b);
        ((uint32 *)packet)[7] = polygon_uv(edge[i], geometry_workspace.chain.alternate_color);
        polygon_store_data(12, packet + 8);
        polygon_store_data(13, packet + 16);
        if (area != 0)
        {
            polygon_store_data(14, packet + 24);
            polygon_chain_tag(packet, 32);
            geometry_workspace.chain.last = packet;
            packet += 32u;
        }
    }
    geometry_workspace.chain.cursor = packet;
    for (child = 3; child >= 0; --child)
    {
        SPLIT_VERTEX *a, *b, *c, *d;
        uint32 previous = child - 1u & 3;
        if (child & 1)
        {
            a = p[child];
            b = edge[previous];
            c = edge[child];
            d = mids;
        }
        else
        {
            a = edge[child];
            b = p[child];
            c = mids;
            d = edge[previous];
        }
        first = polygon_area(a, b, c);
        packet = geometry_workspace.chain.cursor;
        ((uint32 *)packet)[1] = geometry_workspace.chain.color;
        ((uint32 *)packet)[3] = polygon_uv(a, carrier_a);
        ((uint32 *)packet)[5] = polygon_uv(b, carrier_b);
        ((uint32 *)packet)[7] = polygon_uv(c, carrier_a);
        gte_lwc2(12, d->screen);
        xport_gte_execute(0x1400006);
        second = xport_gte_read_data(24);
        ((uint32 *)packet)[9] = polygon_uv(d, carrier_b);
        ((uint32 *)packet)[2] = a->screen;
        polygon_chain_tag(packet, 40);
        polygon_store_data(13, packet + 16);
        if ((sint32)polygon_abs(first - second) >= (sint32)geometry_workspace.chain.split_area && depth < geometry_workspace.chain.split_depth)
        {
            SPLIT_VERTEX *next[] = {b, a, c, d};
            polygon_quad_split(next, depth + 1);
        }
        else
        {
            polygon_store_data(14, packet + 24);
            polygon_store_data(12, packet + 32);
            polygon_chain_accept(packet, 40);
        }
    }
}

uint8 *polygon_subdivide(uint32 quad)
{
    SPLIT_VERTEX *p = geometry_workspace.split;
    SPLIT_VERTEX *points[] = {p, p + 1, p + 2, p + 3};
    uint8 *table = geometry_workspace.chain.ordering;
    uint8 *packet = geometry_workspace.chain.first;
    geometry_workspace.chain.last = packet;
    geometry_workspace.chain.cursor = packet;
    geometry_workspace.chain.alternate_color = quad ? geometry_workspace.chain.color & 0xF7FFFFFF : geometry_workspace.chain.color | 0x08000000;
    if (quad)
        polygon_quad_split(points, 0);
    else
        polygon_triangle_split(points, 0);
    AddPrims(table, geometry_workspace.chain.first, geometry_workspace.chain.last);
    return geometry_workspace.chain.cursor;
}

static uint8 *polygon_overlay(const MODEL_VECTOR *normal_base, const uint32 *record, uint8 *packet, uint8 *table, int quad)
{
    uint32 word1 = record[1], word2 = record[2];
    uint32 packed = geometry_workspace.reflection_texture;
    if (quad)
    {
        polygon_store_data(12, packet + 32);
        polygon_store_data(13, packet + 8);
        polygon_store_data(14, packet + 24);
        ((uint32 *)packet)[4] = geometry_workspace.split[1].screen;
    }
    else
    {
        polygon_store_data(12, packet + 24);
        polygon_store_data(13, packet + 16);
        polygon_store_data(14, packet + 8);
    }
    model_vector_load(0, normal_base + (word1 >> 9 & 1023));
    xport_gte_execute(0x4A2012);
    model_vector_load(2, normal_base + (word1 >> 19 & 1023));
    packet[12] = (uint8)xport_gte_read_data(9);
    packet[13] = (uint8)xport_gte_read_data(10);
    xport_gte_execute(0x4AA012);
    model_vector_load(4, normal_base + (word2 & 1023));
    packet[20] = (uint8)xport_gte_read_data(9);
    packet[21] = (uint8)xport_gte_read_data(10);
    xport_gte_execute(0x4B2012);
    if (quad)
    {
        model_vector_load(0, normal_base + (word2 >> 10 & 1023));
        packet[36] = (uint8)xport_gte_read_data(9);
        packet[37] = (uint8)xport_gte_read_data(10);
        xport_gte_execute(0x4A2012);
    }
    ((uint32 *)packet)[0] = quad ? 0x09000000 : 0x07000000;
    ((uint16 *)packet)[7] = (uint16)packed;
    ((uint32 *)packet)[1] = geometry_workspace.reflection_color[quad != 0];
    ((uint16 *)packet)[11] = (uint16)(packed >> 16);
    packet[28] = (uint8)xport_gte_read_data(9);
    packet[29] = (uint8)xport_gte_read_data(10);
    AddPrim(table, packet);
    return packet + (quad ? 40 : 32);
}

/* GTOS.EXE 80031F64 */
uint32 model_polygons(const CAR_MESH *model)
{
    static const uint8 packet_bytes[8] = {20, 24, 28, 36, 32, 40, 40, 52};
    uint32 result = 0, group;
    for (group = 0; group < 8; ++group)
    {
        uint32 count = model->count[group];
        uint8 *packet;
        const uint32 *record = model->records[group];
        int quad = (group & 1) != 0;
        if (count == 0)
            continue;
        packet = geometry_workspace.draw_cursor;
        while (count-- != 0u)
        {
            uint32 word1, depth, area0, area1 = 0, uv0 = 0, uv1 = 0, uv2 = 0;
            uint32 flags = record[0];
            const MODEL_VECTOR *address0 = model->vertices + (flags & 511);
            const MODEL_VECTOR *address1 = model->vertices + (flags >> 9 & 511);
            const MODEL_VECTOR *address2 = model->vertices + (flags >> 18 & 511);
            uint8 *table;
            uint32 overlay, i;
            sint32 bucket;
            if (quad)
            {
                model_vector_load(0, address1);
                model_vector_load(2, address2);
                model_vector_load(4, address0);
                if (group == 5)
                {
                    geometry_workspace.split[1].position.xy = xport_gte_read_data(0);
                    geometry_workspace.split[1].position.z = xport_gte_read_data(1);
                }
            }
            else
            {
                model_vector_load(0, address2);
                model_vector_load(2, address1);
                model_vector_load(4, address0);
            }
            xport_gte_execute(0x280030);
            word1 = record[1];
            xport_gte_execute(0x1400006);
            area0 = xport_gte_read_data(24);
            depth = xport_gte_read_data(17);
            for (i = 18; i <= (quad ? 19 : 18u); ++i)
            {
                uint32 value = xport_gte_read_data(i);
                if ((sint32)depth < (sint32)value == (int)(word1 >> 31))
                    depth = value;
            }
            if (quad)
            {
                model_vector_load(0, model->vertices + (word1 & 511));
                geometry_workspace.split[1].screen = xport_gte_read_data(12);
                xport_gte_execute(0x180001);
                gte_lwc2(6, record[3]);
                if ((sint32)depth < (sint32)xport_gte_read_data(19) == (int)(word1 >> 31))
                    depth = xport_gte_read_data(19);
                xport_gte_execute(0x1400006);
                area1 = xport_gte_read_data(24);
                area0 = 0 - area0;
                if (geometry_workspace.winding != 0)
                {
                    area0 = 0 - area0;
                    area1 = 0 - area1;
                }
                result = group == 5 ? area1 : area1 & area0 & flags;
            }
            else
            {
                gte_lwc2(6, record[3]);
                if (geometry_workspace.winding != 0)
                    area0 = 0 - area0;
                result = depth;
            }
            if (((quad ? area1 & area0 : area0) & flags & 0x80000000) == 0)
            {
                if (!quad)
                {
                    uint32 value = xport_gte_read_data(19);
                    if ((sint32)depth < (sint32)value == (int)(word1 >> 31))
                        depth = value;
                }
                bucket = (sint32)(depth << (geometry_workspace.depth_shift & 31u)) >> 13;
                if (bucket >= 4096)
                    bucket = 4095;
                table = geometry_workspace.draw_ordering + bucket * 4;
                overlay = flags & geometry_workspace.reflection_mask;
                if ((group == 4 || group == 5) && (overlay != 0 || (sint32)(quad ? polygon_abs(area0) + polygon_abs(area1) : polygon_abs(area0)) >= (quad ? 1568 : 800)))
                {
                    polygon_positions_save(quad);
                }
                if (overlay != 0)
                    packet = polygon_overlay(model->normals, record, packet, table, quad);
                if (group >= 4)
                {
                    uv0 = record[4] + geometry_workspace.palette_bias;
                    uv1 = record[5];
                    uv2 = record[6];
                }
                if ((group == 4 || group == 5) && (sint32)(quad ? polygon_abs(area0) + polygon_abs(area1) : polygon_abs(area0)) >= (quad ? 1568 : 800))
                {
                    polygon_split_setup(table, packet, quad, uv0, uv1, uv2, xport_gte_read_data(6));
                    packet = polygon_subdivide(quad);
                    result = gpu_packet_link((uintptr)geometry_workspace.chain.first) << 8;
                }
                else
                {
                    if (group == 2 || group == 3 || group == 6 || group == 7)
                    {
                        uint32 base = group < 4 ? 16 : 28;
                        gte_lwc2(20, record[base / 4]);
                        gte_lwc2(21, record[base / 4 + 1]);
                        if (quad)
                            gte_lwc2(22, record[base / 4 + 2]);
                    }
                    ((uint32 *)packet)[0] = (packet_bytes[group] / 4 - 1u) << 24;
                    AddPrim(table, packet);
                    switch (group)
                    {
                        case 0u:
                            polygon_store_data(12, packet + 16);
                            polygon_store_data(13, packet + 12);
                            polygon_store_data(14, packet + 8);
                            result = gpu_packet_link((uintptr)packet) << 8;
                            break;
                        case 1u:
                            polygon_store_data(12, packet + 20);
                            polygon_store_data(13, packet + 8);
                            polygon_store_data(14, packet + 16);
                            result = geometry_workspace.split[1].screen;
                            ((uint32 *)packet)[3] = result;
                            break;
                        case 2u:
                            polygon_store_data(12, packet + 24);
                            polygon_store_data(13, packet + 16);
                            polygon_store_data(14, packet + 8);
                            polygon_store_data(20, packet + 12);
                            polygon_store_data(21, packet + 20);
                            result = gpu_packet_link((uintptr)packet) << 8;
                            break;
                        case 3u:
                            polygon_store_data(12, packet + 32);
                            polygon_store_data(13, packet + 8);
                            polygon_store_data(14, packet + 24);
                            result = geometry_workspace.split[1].screen;
                            ((uint32 *)packet)[4] = result;
                            polygon_store_data(20, packet + 12);
                            polygon_store_data(21, packet + 28);
                            polygon_store_data(22, packet + 20);
                            break;
                        case 4u:
                            ((uint32 *)packet)[3] = uv0;
                            ((uint32 *)packet)[5] = uv1;
                            ((uint32 *)packet)[7] = uv2;
                            polygon_store_data(12, packet + 24);
                            polygon_store_data(13, packet + 16);
                            polygon_store_data(14, packet + 8);
                            result = gpu_packet_link((uintptr)packet) << 8;
                            break;
                        case 5u:
                            ((uint32 *)packet)[3] = uv0;
                            ((uint32 *)packet)[5] = uv1;
                            ((uint32 *)packet)[9] = uv2;
                            ((uint16 *)packet)[14] = (uint16)(uv2 >> 16);
                            polygon_store_data(12, packet + 32);
                            polygon_store_data(13, packet + 8);
                            polygon_store_data(14, packet + 24);
                            result = geometry_workspace.split[1].screen;
                            ((uint32 *)packet)[4] = result;
                            break;
                        case 6u:
                            ((uint32 *)packet)[3] = uv0;
                            ((uint32 *)packet)[6] = uv1;
                            ((uint32 *)packet)[9] = uv2;
                            polygon_store_data(12, packet + 32);
                            polygon_store_data(13, packet + 20);
                            polygon_store_data(14, packet + 8);
                            polygon_store_data(20, packet + 16);
                            polygon_store_data(21, packet + 28);
                            result = gpu_packet_link((uintptr)packet) << 8;
                            break;
                        default:
                            ((uint32 *)packet)[3] = uv0;
                            ((uint32 *)packet)[6] = uv1;
                            ((uint32 *)packet)[12] = uv2;
                            ((uint16 *)packet)[18] = (uint16)(uv2 >> 16);
                            polygon_store_data(12, packet + 44);
                            polygon_store_data(13, packet + 8);
                            polygon_store_data(14, packet + 32);
                            result = geometry_workspace.split[1].screen;
                            ((uint32 *)packet)[5] = result;
                            polygon_store_data(20, packet + 16);
                            polygon_store_data(21, packet + 40);
                            polygon_store_data(22, packet + 28);
                            break;
                    }
                    polygon_store_data(6, packet + 4);
                    packet += packet_bytes[group];
                }
            }
            record += face_words[group];
        }
        geometry_workspace.draw_cursor = packet;
    }
    return result;
}

static uint32 clipped_facing_overflow(uint32 winding, uint32 *result)
{
    sint32 x = geometry_workspace.eye.v[0], y = geometry_workspace.eye.v[1], z = geometry_workspace.eye.v[2];
    sint32 first, second, third, px, py, pz;
    uint32 a, b, c, restore0, restore2, restore4;
    second = geometry_workspace.clip[1].position.v[1];
    gte_ctc2(geometry_workspace.clip[1].position.v[0] - x, 0);
    third = geometry_workspace.clip[1].position.v[2];
    gte_ctc2(second - y, 2);
    px = geometry_workspace.clip[2].position.v[0];
    gte_ctc2(third - z, 4);
    py = geometry_workspace.clip[2].position.v[1];
    xport_gte_write_data(9, px - x);
    pz = geometry_workspace.clip[2].position.v[2];
    xport_gte_write_data(10, py - y);
    xport_gte_write_data(11, pz - z);
    first = geometry_workspace.clip[0].position.v[0];
    second = geometry_workspace.clip[0].position.v[1];
    xport_gte_execute(0x170000C);
    third = geometry_workspace.clip[0].position.v[2];
    first -= x;
    second -= y;
    third -= z;
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    xport_gte_write_data(9, first);
    xport_gte_write_data(10, second);
    xport_gte_write_data(11, third);
    gte_ctc2(a & 4095 | (b & 4095) << 16, 16);
    a = (sint32)a >> 12;
    b = (sint32)b >> 12;
    gte_ctc2(c & 4095 | (a & 4095) << 16, 17);
    c = (sint32)c >> 12;
    a = (sint32)a >> 12;
    gte_ctc2(b & 4095 | (c & 4095) << 16, 18);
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
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    *result = (sint32)(b + ((sint32)a >> 12)) >> 12;
    return c + *result ^ winding;
}

static uint32 clipped_screen(uint32 count, uint32 *flags, uint32 *result)
{
    uint32 axis, i;
    for (axis = 0; axis < 2; ++axis)
    {
        sint32 minimum = (axis ? geometry_workspace.clip[0].y : geometry_workspace.clip[0].x);
        sint32 maximum = minimum;
        for (i = 1; i < count; ++i)
        {
            sint32 value = (axis ? geometry_workspace.clip[i].y : geometry_workspace.clip[i].x);
            if (value < minimum)
                minimum = value;
            if (value > maximum)
                maximum = value;
        }
        sint32 limit = (axis ? geometry_workspace.view.height : geometry_workspace.view.width);
        *result = minimum;
        if (maximum <= 0)
            return 0;
        *result = (axis ? 511 : 1023) - (uint32)(maximum - minimum);
        if (minimum >= limit)
            return 0;
        *flags |= *result;
    }
    return 1;
}

static uint32 clipped_restore_lights(void)
{
    sint32 first = geometry_workspace.reflection_x, second = geometry_workspace.reflection_y;
    uint32 a, b, result;
    gte_ctc2(first, 13);
    gte_ctc2(second, 14);
    b = geometry_workspace.reflection.word[1];
    gte_ctc2(geometry_workspace.reflection.word[0], 8);
    a = geometry_workspace.reflection.word[2];
    gte_ctc2(b, 9);
    b = geometry_workspace.reflection.word[3];
    gte_ctc2(a, 10);
    result = geometry_workspace.reflection.word[4];
    gte_ctc2(b, 11);
    gte_ctc2(result, 12);
    return result;
}

static void clipped_save_polygon(uint32 count)
{
    if (count == 3)
    {
        clip_position_save(2, 0);
        clip_position_save(1, 2);
    }
    else
    {
        clip_position_save(3, 0);
        clip_position_save(2, 2);
    }
    clip_position_save(0, 4);
}

uint32 clipped_model_triangles(const CAR_MESH *model, uint32 result, uint32 material)
{
    uint32 gouraud = material == 1 || material == 3, textured = material == 2;
    uint32 textured_gouraud = material == 3;
    uint32 remaining = model->count[2 * material];
    uint8 *packet;
    const uint32 *source = model->records[2 * material];
    if (!remaining)
        return result;
    packet = geometry_workspace.draw_cursor;
    do
    {
        const MODEL_VECTOR *va = &model->vertices[source[0] & 511];
        const MODEL_VECTOR *vb = &model->vertices[source[0] >> 9 & 511];
        const MODEL_VECTOR *vc = &model->vertices[source[0] >> 18 & 511];
        uint8 *ordering;
        uint32 first = source[0];
        uint32 auxiliary;
        uint32 flags;
        sint32 near_depth;
        sint32 d0;
        sint32 d1;
        sint32 d2;
        uint32 area;
        sint32 facing;
        uint32 depth;
        uint32 reflection;
        uint32 shift;
        uint32 uv0 = 0, uv1 = 0, uv2 = 0;
        sint32 minimum, maximum, winding;
        model_vector_load(0, vc);
        model_vector_load(2, vb);
        model_vector_load(4, va);
        xport_gte_execute(0x280030);
        auxiliary = source[1];
        ordering = geometry_workspace.draw_ordering;
        shift = geometry_workspace.depth_shift;
        flags = xport_gte_read_control(31);
        d0 = xport_gte_read_data(17);
        d1 = xport_gte_read_data(18);
        d2 = xport_gte_read_data(19);
        near_depth = geometry_workspace.view.near_z;
        winding = geometry_workspace.winding;
        xport_gte_execute(0x1400006);
        minimum = maximum = d0;
        if (d1 < minimum)
            minimum = d1;
        if (maximum < d1)
            maximum = d1;
        if (d2 < minimum)
            minimum = d2;
        if (maximum < d2)
            maximum = d2;
        --remaining;
        area = xport_gte_read_data(24);
        if (winding)
            area = 0 - area;
        result = minimum;
        if (maximum < near_depth)
            goto flat_next;
        depth = (uint32)(auxiliary >> 31 ? maximum : minimum) << (shift & 31);
        facing = area & first;
        if ((sint32)flags < 0)
        {
            facing = 0;
            if ((sint32)first < 0)
            {
                clipped_save_polygon(3);
                facing = clipped_facing_overflow(winding, &result);
            }
        }
        depth = (sint32)depth >> 13;
        if (facing < 0)
            goto flat_next;
        reflection = geometry_workspace.reflection_mask & first;
        if (textured && (sint32)area < 0)
            area = 0 - area;
        if ((sint32)depth >= 4096)
            depth = 4095;
        result = depth << 2;
        ordering += (sint32)result;
        geometry_workspace.clip[2].screen = xport_gte_read_data(12);
        geometry_workspace.clip[1].screen = xport_gte_read_data(13);
        geometry_workspace.clip[0].screen = xport_gte_read_data(14);
        if (!clipped_screen(3, &flags, &result))
            goto flat_next;
        if (reflection)
        {
            uint32 third_index, first_u, first_v, second_u, second_v;
            uint32 third_u, third_v, color, texture, clip_result;
            const MODEL_VECTOR *normal0, *normal1, *normal2;
            clip_position_save(2, 0);
            clip_position_save(1, 2);
            if ((sint32)flags < 0)
            {
                clip_position_save(0, 4);
                geometry_workspace.saved_clip[2].xy = xport_gte_read_data(0);
                geometry_workspace.saved_clip[2].z = xport_gte_read_data(1);
                geometry_workspace.saved_clip[1].xy = xport_gte_read_data(2);
                geometry_workspace.saved_clip[1].z = xport_gte_read_data(3);
                geometry_workspace.saved_clip[0].xy = xport_gte_read_data(4);
                geometry_workspace.saved_clip[0].z = xport_gte_read_data(5);
            }
            const MODEL_VECTOR *normals = model->normals;
            third_index = source[2];
            normal0 = normals + (auxiliary >> 9 & 1023);
            normal1 = normals + (auxiliary >> 19 & 1023);
            model_vector_load(0, normal0);
            xport_gte_execute(0x4A2012);
            color = geometry_workspace.reflection_color[0];
            model_vector_load(2, normal1);
            first_u = xport_gte_read_data(9);
            first_v = xport_gte_read_data(10);
            packet[12] = (uint8)first_u;
            packet[13] = (uint8)first_v;
            xport_gte_execute(0x4AA012);
            normal2 = normals + (third_index & 1023);
            model_vector_load(0, normal2);
            second_u = xport_gte_read_data(9);
            second_v = xport_gte_read_data(10);
            packet[20] = (uint8)second_u;
            packet[21] = (uint8)second_v;
            xport_gte_execute(0x4A2012);
            texture = geometry_workspace.reflection_texture;
            if ((sint32)flags >= 0)
            {
                ((uint32 *)packet)[0] = 0x07000000;
                ((uint32 *)packet)[1] = color;
                ((uint16 *)packet)[7] = (uint16)texture;
                ((uint16 *)packet)[11] = (uint16)(texture >> 16);
            }
            else
            {
                geometry_workspace.chain.clip_count = (sint16)3;
                geometry_workspace.clip[0].u = (uint16)(first_u << 7 | 64);
                geometry_workspace.clip[0].v = (uint16)(first_v << 7 | 64);
                geometry_workspace.clip[1].u = (uint16)(second_u << 7 | 64);
                geometry_workspace.chain.ordering = ordering;
                geometry_workspace.chain.first = packet;
                geometry_workspace.chain.color = color;
                geometry_workspace.chain.clut = (uint16)texture;
                geometry_workspace.chain.page = (uint16)(texture >> 16);
                geometry_workspace.clip[1].v = (uint16)(second_v << 7 | 64);
            }
            third_u = xport_gte_read_data(9);
            third_v = xport_gte_read_data(10);
            packet[28] = (uint8)third_u;
            packet[29] = (uint8)third_v;
            if ((sint32)flags >= 0)
            {
                ((uint32 *)packet)[6] = xport_gte_read_data(12);
                ((uint32 *)packet)[4] = xport_gte_read_data(13);
                ((uint32 *)packet)[2] = xport_gte_read_data(14);
                result = gpu_packet_link((uintptr)packet) << 8;
                AddPrim(ordering, packet);
                packet += 32;
                if (textured)
                {
                    model_vector_load(0, &geometry_workspace.clip[2].position);
                    model_vector_load(2, &geometry_workspace.clip[1].position);
                }
            }
            else
            {
                geometry_workspace.clip[2].u = (uint16)(third_u << 7 | 64);
                geometry_workspace.clip[2].v = (uint16)(third_v << 7 | 64);
                clip_result = polygon_clip_draw();
                packet = geometry_workspace.chain.cursor;
                flags = 0xFFFFFFFF;
                if (!clip_result)
                    goto flat_restore;
                model_vector_load(0, &geometry_workspace.saved_clip[2]);
                model_vector_load(2, &geometry_workspace.saved_clip[1]);
                model_vector_load(4, &geometry_workspace.saved_clip[0]);
                if (textured)
                    area = 800;
            }
        }
        xport_gte_write_data(6, source[3]);
        if (gouraud)
        {
            xport_gte_write_data(20, source[textured_gouraud ? 7 : 4]);
            xport_gte_write_data(21, source[textured_gouraud ? 8 : 5]);
        }
        if (textured || textured_gouraud)
        {
            uv0 = source[4];
            uv1 = source[5];
            uv2 = source[6];
            uv0 += geometry_workspace.palette_bias;
            if (textured && (sint32)area >= 800)
                flags = 0xFFFFFFFF;
        }
        if ((sint32)flags < 0)
        {
            geometry_workspace.chain.ordering = ordering;
            geometry_workspace.chain.first = packet;
            if (textured)
            {
                polygon_positions_save(0);
                polygon_split_setup(ordering, packet, 0, uv0, uv1, uv2, xport_gte_read_data(6));
                polygon_split_clipped(0, 1);
            }
            else
            {
                geometry_workspace.chain.clip_count = (sint16)3;
                clipped_save_polygon(3);
                if (textured_gouraud)
                {
                    geometry_workspace.chain.texture = uv1;
                    geometry_workspace.chain.clut = (uint16)(uv0 >> 16);
                    geometry_workspace.clip[0].u = (uint16)(uv0 << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[0].v = (uint16)(uv0 >> 1 & 0x7F80 | 64);
                    geometry_workspace.clip[1].u = (uint16)(uv1 << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[1].v = (uint16)(uv1 >> 1 & 0x7F80 | 64);
                    geometry_workspace.clip[2].u = (uint16)(uv2 << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[2].v = (uint16)(uv2 >> 1 & 0x7F80 | 64);
                }
                geometry_workspace.chain.color = xport_gte_read_data(6);
                if (gouraud)
                {
                    geometry_workspace.clip[0].color = xport_gte_read_data(6);
                    geometry_workspace.clip[1].color = xport_gte_read_data(20);
                    geometry_workspace.clip[2].color = xport_gte_read_data(21);
                    if (textured_gouraud)
                        polygon_clip_textured_gouraud();
                    else
                        polygon_clip_gouraud();
                }
                else
                    polygon_clip_flat();
            }
            packet = geometry_workspace.chain.cursor;
        flat_restore:
            result = clipped_restore_lights();
        }
        else
        {
            ((uint32 *)packet)[0] = textured_gouraud ? 0x09000000 : textured ? 0x07000000 : gouraud ? 0x06000000 : 0x04000000;
            if (textured || textured_gouraud)
            {
                ((uint32 *)packet)[3] = uv0;
                ((uint32 *)packet)[textured_gouraud ? 6 : 5] = uv1;
                ((uint32 *)packet)[textured_gouraud ? 9 : 7] = uv2;
            }
            ((uint32 *)packet)[2] = xport_gte_read_data(14);
            ((uint32 *)packet)[textured_gouraud ? 5 : material ? 4 : 3] = xport_gte_read_data(13);
            ((uint32 *)packet)[textured_gouraud ? 8 : material ? 6 : 4] = xport_gte_read_data(12);
            ((uint32 *)packet)[1] = xport_gte_read_data(6);
            if (gouraud)
            {
                ((uint32 *)packet)[textured_gouraud ? 4 : 3] = xport_gte_read_data(20);
                ((uint32 *)packet)[textured_gouraud ? 7 : 5] = xport_gte_read_data(21);
            }
            result = gpu_packet_link((uintptr)packet) << 8;
            AddPrim(ordering, packet);
            packet += textured_gouraud ? 40 : textured ? 32 : gouraud ? 28 : 20;
        }
    flat_next:
        source += face_words[2 * material];
    } while (remaining);
    geometry_workspace.draw_cursor = packet;
    return result;
}

uint32 clipped_model_quads(const CAR_MESH *model, uint32 result, uint32 material)
{
    uint32 gouraud = material == 1 || material == 3, textured = material == 2;
    uint32 textured_gouraud = material == 3;
    uint32 remaining = model->count[2 * material + 1];
    uint8 *packet;
    const uint32 *source = model->records[2 * material + 1];
    if (!remaining)
        return result;
    packet = geometry_workspace.draw_cursor;
    do
    {
        const MODEL_VECTOR *va = &model->vertices[source[0] & 511];
        const MODEL_VECTOR *vb = &model->vertices[source[0] >> 9 & 511];
        const MODEL_VECTOR *vc = &model->vertices[source[0] >> 18 & 511];
        uint8 *ordering;
        uint32 first = source[0], auxiliary, xy, z, flags, area0, area1;
        sint32 d0;
        sint32 d1;
        sint32 d2;
        sint32 d3;
        sint32 near_depth;
        uint32 shift;
        uint32 depth;
        sint32 facing;
        uint32 reflection;
        sint32 area = 0;
        uint32 uv0 = 0, uv1 = 0, uv2 = 0, bias;
        sint32 winding, minimum, maximum;
        model_vector_load(0, vb);
        model_vector_load(2, vc);
        clip_position_save(1, 0);
        model_vector_load(4, va);
        xport_gte_execute(0x280030);
        auxiliary = source[1];
        xy = model->vertices[auxiliary & 511].xy;
        z = model->vertices[auxiliary & 511].z;
        geometry_workspace.quad_screen = xport_gte_read_data(12);
        geometry_workspace.clip[1].screen = xport_gte_read_data(12);
        flags = xport_gte_read_control(31);
        winding = geometry_workspace.winding;
        ordering = geometry_workspace.draw_ordering;
        xport_gte_execute(0x1400006);
        xport_gte_write_data(0, xy);
        xport_gte_write_data(1, z);
        area0 = xport_gte_read_data(24);
        d0 = xport_gte_read_data(17);
        d1 = xport_gte_read_data(18);
        d2 = xport_gte_read_data(19);
        near_depth = geometry_workspace.view.near_z;
        shift = geometry_workspace.depth_shift;
        xport_gte_execute(0x180001);
        if (!winding)
            area0 = 0 - area0;
        minimum = maximum = d0;
        if (d1 < minimum)
            minimum = d1;
        if (maximum < d1)
            maximum = d1;
        if (d2 < minimum)
            minimum = d2;
        if (maximum < d2)
            maximum = d2;
        --remaining;
        flags |= xport_gte_read_control(31);
        d3 = xport_gte_read_data(19);
        xport_gte_execute(0x1400006);
        if (maximum < d3)
            maximum = d3;
        if (d3 < minimum)
            minimum = d3;
        result = maximum < near_depth;
        if (result)
            goto quad_next;
        depth = (uint32)(auxiliary >> 31 ? maximum : minimum) << (shift & 31);
        area1 = xport_gte_read_data(24);
        if (winding)
            area1 = 0 - area1;
        facing = first & area0 & area1;
        if ((sint32)flags < 0)
        {
            facing = 0;
            if ((sint32)first < 0)
            {
                clip_position_save(2, 2);
                clip_position_save(0, 4);
                facing = clipped_facing_overflow(winding, &result);
            }
        }
        depth = (sint32)depth >> 13;
        if (facing < 0)
            goto quad_next;
        reflection = geometry_workspace.reflection_mask & first;
        if ((sint32)depth >= 4096)
            depth = 4095;
        result = depth << 2;
        ordering += (sint32)result;
        geometry_workspace.clip[2].screen = xport_gte_read_data(12);
        geometry_workspace.clip[0].screen = xport_gte_read_data(13);
        geometry_workspace.clip[3].screen = xport_gte_read_data(14);
        if (textured)
        {
            if ((sint32)area0 < 0)
                area0 = 0 - area0;
            if ((sint32)area1 < 0)
                area1 = 0 - area1;
            area = area0 + area1;
        }
        if (!clipped_screen(4, &flags, &result))
            goto quad_next;
        if (reflection)
        {
            uint32 indices, u0, v0, u1, v1, u2, v2, u3, v3;
            uint32 a, b, texture, color, clip_result;
            clip_position_save(3, 0);
            clip_position_save(2, 2);
            if ((sint32)flags < 0)
            {
                clip_position_save(0, 4);
                geometry_workspace.saved_clip[3].xy = xport_gte_read_data(0);
                geometry_workspace.saved_clip[3].z = xport_gte_read_data(1);
                geometry_workspace.saved_clip[2].xy = xport_gte_read_data(2);
                geometry_workspace.saved_clip[2].z = xport_gte_read_data(3);
                geometry_workspace.saved_clip[0].xy = xport_gte_read_data(4);
                geometry_workspace.saved_clip[0].z = xport_gte_read_data(5);
                a = geometry_workspace.clip[1].position.xy;
                b = geometry_workspace.clip[1].position.z;
                geometry_workspace.saved_clip[1].xy = a;
                geometry_workspace.saved_clip[1].z = b;
            }
            const MODEL_VECTOR *normals = model->normals;
            indices = source[2];
            model_vector_load(0, normals + (auxiliary >> 9 & 1023));
            xport_gte_execute(0x4A2012);
            model_vector_load(2, normals + (auxiliary >> 19 & 1023));
            u0 = xport_gte_read_data(9);
            v0 = xport_gte_read_data(10);
            packet[12] = (uint8)u0;
            packet[13] = (uint8)v0;
            xport_gte_execute(0x4AA012);
            model_vector_load(0, normals + (indices & 1023));
            u1 = xport_gte_read_data(9);
            v1 = xport_gte_read_data(10);
            packet[20] = (uint8)u1;
            packet[21] = (uint8)v1;
            xport_gte_execute(0x4A2012);
            model_vector_load(2, normals + (indices >> 10 & 1023));
            u2 = xport_gte_read_data(9);
            v2 = xport_gte_read_data(10);
            packet[36] = (uint8)u2;
            packet[37] = (uint8)v2;
            xport_gte_execute(0x4AA012);
            texture = geometry_workspace.reflection_texture;
            color = geometry_workspace.reflection_color[1];
            if ((sint32)flags < 0)
            {
                geometry_workspace.clip[0].u = (uint16)(u0 << 7 | 64);
                geometry_workspace.clip[0].v = (uint16)(v0 << 7 | 64);
                geometry_workspace.clip[1].u = (uint16)(u1 << 7 | 64);
                geometry_workspace.clip[1].v = (uint16)(v1 << 7 | 64);
                geometry_workspace.clip[2].u = (uint16)(u2 << 7 | 64);
                geometry_workspace.clip[2].v = (uint16)(v2 << 7 | 64);
                geometry_workspace.chain.ordering = ordering;
                geometry_workspace.chain.first = packet;
                geometry_workspace.chain.clip_count = (sint16)4;
                geometry_workspace.chain.color = color;
                geometry_workspace.chain.clut = (uint16)texture;
                geometry_workspace.chain.page = (uint16)(texture >> 16);
            }
            else
            {
                ((uint32 *)packet)[1] = color;
                ((uint32 *)packet)[0] = 0x09000000;
                ((uint16 *)packet)[11] = (uint16)(texture >> 16);
                ((uint16 *)packet)[7] = (uint16)texture;
            }
            u3 = xport_gte_read_data(9);
            v3 = xport_gte_read_data(10);
            packet[28] = (uint8)u3;
            packet[29] = (uint8)v3;
            if ((sint32)flags >= 0)
            {
                a = geometry_workspace.quad_screen;
                ((uint32 *)packet)[8] = xport_gte_read_data(12);
                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                ((uint32 *)packet)[6] = xport_gte_read_data(14);
                ((uint32 *)packet)[4] = a;
                result = gpu_packet_link((uintptr)packet) << 8;
                AddPrim(ordering, packet);
                packet += 40;
                if (textured)
                {
                    model_vector_load(0, &geometry_workspace.clip[3].position);
                    model_vector_load(2, &geometry_workspace.clip[2].position);
                }
            }
            else
            {
                geometry_workspace.clip[3].u = (uint16)(u3 << 7 | 64);
                geometry_workspace.clip[3].v = (uint16)(v3 << 7 | 64);
                clip_result = polygon_clip_draw();
                packet = geometry_workspace.chain.cursor;
                flags = 0xFFFFFFFF;
                if (!clip_result)
                    goto quad_restore;
                model_vector_load(0, &geometry_workspace.saved_clip[3]);
                model_vector_load(2, &geometry_workspace.saved_clip[2]);
                model_vector_load(4, &geometry_workspace.saved_clip[0]);
                a = geometry_workspace.saved_clip[1].xy;
                b = geometry_workspace.saved_clip[1].z;
                if (textured)
                    area = 1568;
                geometry_workspace.clip[1].position.xy = a;
                geometry_workspace.clip[1].position.z = b;
            }
        }
        xport_gte_write_data(6, source[3]);
        if (gouraud)
        {
            xport_gte_write_data(20, source[textured_gouraud ? 7 : 4]);
            xport_gte_write_data(21, source[textured_gouraud ? 8 : 5]);
            xport_gte_write_data(22, source[textured_gouraud ? 9 : 6]);
        }
        if (textured || textured_gouraud)
        {
            uv0 = source[4];
            bias = geometry_workspace.palette_bias;
            if (textured_gouraud)
            {
                uv2 = source[6];
                uv1 = source[5];
            }
            else
            {
                uv1 = source[5];
                uv2 = source[6];
            }
            uv0 += bias;
            if (textured && area >= 1568)
                flags = 0xFFFFFFFF;
        }
        if ((sint32)flags < 0)
        {
            geometry_workspace.chain.ordering = ordering;
            geometry_workspace.chain.first = packet;
            if (textured)
            {
                geometry_workspace.split[1].position = geometry_workspace.clip[1].position;
                polygon_positions_save(1);
                polygon_split_setup(ordering, packet, 1, uv0, uv1, uv2, xport_gte_read_data(6));
                polygon_split_clipped(1, 1);
            }
            else
            {
                geometry_workspace.chain.clip_count = (sint16)4;
                if (textured_gouraud)
                {
                    geometry_workspace.chain.texture = uv1;
                    geometry_workspace.chain.clut = (uint16)(uv0 >> 16);
                    geometry_workspace.clip[0].u = (uint16)(uv0 << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[0].v = (uint16)(uv0 >> 1 & 0x7F80 | 64);
                    geometry_workspace.clip[1].u = (uint16)(uv1 << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[1].v = (uint16)(uv1 >> 1 & 0x7F80 | 64);
                    geometry_workspace.clip[3].u = (uint16)((uv2 >> 16) << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[2].u = (uint16)(uv2 << 7 & 0x7F80 | 64);
                    geometry_workspace.clip[2].v = (uint16)(uv2 >> 1 & 0x7F80 | 64);
                    geometry_workspace.clip[3].v = (uint16)(uv2 >> 17 & 0x7F80 | 64);
                }
                clip_position_save(3, 0);
                clip_position_save(2, 2);
                clip_position_save(0, 4);
                geometry_workspace.chain.color = xport_gte_read_data(6);
                if (gouraud)
                {
                    geometry_workspace.clip[0].color = xport_gte_read_data(6);
                    geometry_workspace.clip[1].color = xport_gte_read_data(20);
                    geometry_workspace.clip[2].color = xport_gte_read_data(21);
                    geometry_workspace.clip[3].color = xport_gte_read_data(22);
                    if (textured_gouraud)
                        polygon_clip_textured_gouraud();
                    else
                        polygon_clip_gouraud();
                }
                else
                    polygon_clip_flat();
            }
            packet = geometry_workspace.chain.cursor;
        quad_restore:
            result = clipped_restore_lights();
        }
        else
        {
            uint32 saved_screen;
            ((uint32 *)packet)[0] = textured_gouraud ? 0x0C000000 : textured ? 0x09000000 : gouraud ? 0x08000000 : 0x05000000;
            if (textured || textured_gouraud)
            {
                ((uint32 *)packet)[3] = uv0;
                ((uint32 *)packet)[textured_gouraud ? 6 : 5] = uv1;
                ((uint32 *)packet)[textured_gouraud ? 12 : 9] = uv2;
                ((uint16 *)packet)[textured_gouraud ? 18 : 14] = (uint16)(uv2 >> 16);
            }
            saved_screen = geometry_workspace.quad_screen;
            ((uint32 *)packet)[textured_gouraud ? 11 : material ? 8 : 5] = xport_gte_read_data(12);
            ((uint32 *)packet)[2] = xport_gte_read_data(13);
            ((uint32 *)packet)[textured_gouraud ? 8 : material ? 6 : 4] = xport_gte_read_data(14);
            ((uint32 *)packet)[textured_gouraud ? 5 : material ? 4 : 3] = saved_screen;
            ((uint32 *)packet)[1] = xport_gte_read_data(6);
            if (gouraud)
            {
                ((uint32 *)packet)[textured_gouraud ? 4 : 3] = xport_gte_read_data(20);
                ((uint32 *)packet)[textured_gouraud ? 10 : 7] = xport_gte_read_data(21);
                ((uint32 *)packet)[textured_gouraud ? 7 : 5] = xport_gte_read_data(22);
            }
            result = gpu_packet_link((uintptr)packet) << 8;
            AddPrim(ordering, packet);
            packet += textured_gouraud ? 52 : textured ? 40 : gouraud ? 36 : 24;
        }
    quad_next:
        source += face_words[2 * material + 1];
    } while (remaining);
    geometry_workspace.draw_cursor = packet;
    return result;
}

/* original GTOS polygon streams and inline subdivision, audited from full MIPS */
uint32 arcade_mesh_clipped_draw(const CAR_MESH *model)
{
    uint32 result = 0;
    FUNCTION_MARKER(0x80033DDC, "GTOS.EXE");
    result = clipped_model_triangles(model, result, 0);
    result = clipped_model_quads(model, result, 0);
    result = clipped_model_triangles(model, result, 1);
    result = clipped_model_quads(model, result, 1);
    result = clipped_model_triangles(model, result, 2);
    result = clipped_model_quads(model, result, 2);
    result = clipped_model_triangles(model, result, 3);
    return clipped_model_quads(model, result, 3);
}
