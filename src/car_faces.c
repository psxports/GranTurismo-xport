#include "game_state.h"
#include "psx_gte.h"
#include "game_services.h"

static void primitive_screen(uint8 *packet, uint32 offset, uint32 reg)
{
    *(uint32 *)(packet + offset) = xport_gte_read_data(reg);
}

static uint32 primitive_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint8 *primitive_overlay(const MODEL_VECTOR *table, uint8 *packet, uint8 *ordering, uint32 second, uint32 third, uint32 quad)
{
    uint32 a, b, command, clut;
    if (quad)
    {
        a = geometry_workspace.split[1].screen;
        primitive_screen(packet, 32, 12);
        primitive_screen(packet, 8, 13);
        primitive_screen(packet, 24, 14);
        ((uint32 *)packet)[4] = a;
    }
    else
    {
        primitive_screen(packet, 24, 12);
        primitive_screen(packet, 16, 13);
        primitive_screen(packet, 8, 14);
    }
    model_vector_load(0, table + (second >> 9 & 1023));
    xport_gte_execute(0x4A2012);
    command = geometry_workspace.reflection_color[quad != 0];
    model_vector_load(2, table + (second >> 19 & 1023));
    a = xport_gte_read_data(9);
    b = xport_gte_read_data(10);
    packet[12] = (uint8)a;
    packet[13] = (uint8)b;
    xport_gte_execute(0x4AA012);
    model_vector_load(4, table + (third & 1023));
    a = xport_gte_read_data(9);
    b = xport_gte_read_data(10);
    packet[20] = (uint8)a;
    packet[21] = (uint8)b;
    xport_gte_execute(0x4B2012);
    if (quad)
    {
        model_vector_load(0, table + (third >> 10 & 1023));
        a = xport_gte_read_data(9);
        b = xport_gte_read_data(10);
        packet[36] = (uint8)a;
        packet[37] = (uint8)b;
        xport_gte_execute(0x4A2012);
    }
    clut = geometry_workspace.reflection_texture;
    ((uint32 *)packet)[0] = quad ? 0x09000000 : 0x07000000;
    ((uint16 *)packet)[7] = (uint16)clut;
    ((uint32 *)packet)[1] = command;
    ((uint16 *)packet)[11] = (uint16)(clut >> 16);
    a = xport_gte_read_data(9);
    b = xport_gte_read_data(10);
    packet[28] = (uint8)a;
    packet[29] = (uint8)b;
    AddPrim(ordering, packet);
    return packet + (quad ? 40 : 32);
}

/* GTMAIN.EXE 80072548 */
/* GTMENU.EXE 80037958 */
uint32 model_primitives_draw(const CAR_MESH *model)
{
    uint32 group, result = 0;
    for (group = 0; group < 8; ++group)
    {
        uint32 remaining = model->count[group];
        const uint32 *records = model->records[group];
        uint8 *packet, *ordering_base;
        uint32 shift, winding, overlay_mask;
        uint32 quad = group & 1;
        if (!remaining)
            continue;
        packet = geometry_workspace.draw_cursor;

        if (!quad)
        {
            ordering_base = geometry_workspace.draw_ordering;
            shift = geometry_workspace.depth_shift;
            winding = geometry_workspace.winding;
            overlay_mask = geometry_workspace.reflection_mask;
        }
        else
        {
            ordering_base = NULL;
            shift = 0;
            winding = geometry_workspace.winding;
            overlay_mask = 0;
        }

        do
        {
            const MODEL_VECTOR *va = &model->vertices[records[0] & 511];
            const MODEL_VECTOR *vb = &model->vertices[records[0] >> 9 & 511];
            const MODEL_VECTOR *vc = &model->vertices[records[0] >> 18 & 511];
            uint32 flags = records[0], second, third, depth, depth1, depth2, depth3 = 0;
            uint8 *ordering;
            uint32 area;
            uint32 area2;
            uint32 overlay;
            sint32 magnitude;
            uint32 uv0;
            uint32 uv1;
            uint32 uv2;
            if (quad)
            {
                model_vector_load(0, vb);
                model_vector_load(2, vc);
                if (group == 5)
                {
                    geometry_workspace.split[1].position.xy = xport_gte_read_data(0);
                    geometry_workspace.split[1].position.z = xport_gte_read_data(1);
                }
                model_vector_load(4, va);
                xport_gte_execute(0x280030);
                second = records[1];

                uv1 = model->vertices[second & 511].xy;
                uv2 = model->vertices[second & 511].z;
                xport_gte_execute(0x1400006);

                xport_gte_write_data(0, uv1);
                xport_gte_write_data(1, uv2);
                area = xport_gte_read_data(24);
                geometry_workspace.split[1].screen = xport_gte_read_data(12);
                depth = xport_gte_read_data(17);
                depth1 = xport_gte_read_data(18);
                depth2 = xport_gte_read_data(19);
                ordering_base = geometry_workspace.draw_ordering;
                shift = geometry_workspace.depth_shift;
                xport_gte_execute(0x180001);
                third = records[2];

                xport_gte_write_data(6, records[3]);
                depth3 = xport_gte_read_data(19);
                overlay_mask = geometry_workspace.reflection_mask;
                xport_gte_execute(0x1400006);
                --remaining;
                if ((sint32)depth < (sint32)depth1 == second >> 31)
                    depth = depth1;
                if ((sint32)depth < (sint32)depth2 == second >> 31)
                    depth = depth2;
                if ((sint32)depth < (sint32)depth3 == second >> 31)
                    depth = depth3;
                area = 0 - area;
                area2 = xport_gte_read_data(24);
                if (winding)
                {
                    area = 0 - area;
                    area2 = 0 - area2;
                }
                result = group == 5 ? area2 : area & area2 & flags;
                if ((sint32)(area & area2 & flags) < 0)
                    goto primitive_next;
                depth = (sint32)(depth << (shift & 31)) >> 13;
                if ((sint32)depth >= 4096)
                    depth = 4095;
                result = depth * 4;
                ordering = ordering_base + (sint32)result;
                overlay = flags & overlay_mask;
                magnitude = primitive_abs(area) + primitive_abs(area2);
            }
            else
            {
                model_vector_load(0, vc);
                model_vector_load(2, vb);
                model_vector_load(4, va);
                --remaining;
                xport_gte_execute(0x280030);
                second = records[1];
                third = records[2];

                xport_gte_execute(0x1400006);
                xport_gte_write_data(6, records[3]);
                area = xport_gte_read_data(24);
                depth = xport_gte_read_data(17);
                depth1 = xport_gte_read_data(18);
                depth2 = xport_gte_read_data(19);
                if (winding)
                    area = 0 - area;
                if ((sint32)depth < (sint32)depth1 == second >> 31)
                    depth = depth1;
                result = depth;
                if ((sint32)(area & flags) < 0)
                    goto primitive_next;
                if ((sint32)depth < (sint32)depth2 == second >> 31)
                    depth = depth2;
                depth = (sint32)(depth << (shift & 31)) >> 13;
                if ((sint32)depth >= 4096)
                    depth = 4095;
                result = depth * 4;
                ordering = ordering_base + (sint32)result;
                overlay = flags & overlay_mask;
                magnitude = primitive_abs(area);
            }
            if (overlay)
            {
                if (group == 4 || group == 5)
                    polygon_positions_save(quad);
                packet = primitive_overlay(model->normals, packet, ordering, second, third, quad);
            }
            switch (group)
            {
                case 0u:
                    ((uint32 *)packet)[0] = 0x04000000;
                    result = gpu_packet_link((uintptr)packet) << 8;
                    AddPrim(ordering, packet);
                    primitive_screen(packet, 16, 12);
                    primitive_screen(packet, 12, 13);
                    primitive_screen(packet, 8, 14);
                    primitive_screen(packet, 4, 6);
                    packet += 20u;
                    break;
                case 1u:
                    ((uint32 *)packet)[0] = 0x05000000;
                    AddPrim(ordering, packet);
                    result = geometry_workspace.split[1].screen;
                    primitive_screen(packet, 20, 12);
                    primitive_screen(packet, 8, 13);
                    primitive_screen(packet, 16, 14);
                    ((uint32 *)packet)[3] = result;
                    primitive_screen(packet, 4, 6);
                    packet += 24u;
                    break;
                case 2u:
                    xport_gte_write_data(20, records[4]);
                    xport_gte_write_data(21, records[5]);
                    ((uint32 *)packet)[0] = 0x06000000;
                    result = gpu_packet_link((uintptr)packet) << 8;
                    AddPrim(ordering, packet);
                    primitive_screen(packet, 24, 12);
                    primitive_screen(packet, 16, 13);
                    primitive_screen(packet, 8, 14);
                    primitive_screen(packet, 4, 6);
                    primitive_screen(packet, 12, 20);
                    primitive_screen(packet, 20, 21);
                    packet += 28u;
                    break;
                case 3u:
                    xport_gte_write_data(20, records[4]);
                    xport_gte_write_data(21, records[5]);
                    xport_gte_write_data(22, records[6]);
                    ((uint32 *)packet)[0] = 0x08000000;
                    AddPrim(ordering, packet);
                    result = geometry_workspace.split[1].screen;
                    primitive_screen(packet, 32, 12);
                    primitive_screen(packet, 8, 13);
                    primitive_screen(packet, 24, 14);
                    ((uint32 *)packet)[4] = result;
                    primitive_screen(packet, 4, 6);
                    primitive_screen(packet, 12, 20);
                    primitive_screen(packet, 28, 21);
                    primitive_screen(packet, 20, 22);
                    packet += 36u;
                    break;
                case 4u:
                    uv0 = records[4];
                    result = geometry_workspace.palette_bias;
                    uv1 = records[5];
                    uv2 = records[6];
                    uv0 += result;
                    result = gpu_packet_link((uintptr)packet) << 8;
                    if (magnitude < 800)
                    {
                        ((uint32 *)packet)[0] = 0x07000000;
                        AddPrim(ordering, packet);
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[5] = uv1;
                        ((uint32 *)packet)[7] = uv2;
                        primitive_screen(packet, 24, 12);
                        primitive_screen(packet, 16, 13);
                        primitive_screen(packet, 8, 14);
                        primitive_screen(packet, 4, 6);
                        packet += 32u;
                    }
                    else
                    {
                        if (!overlay)
                            polygon_positions_save(0);
                        polygon_split_setup(ordering, packet, 0, uv0, uv1, uv2, xport_gte_read_data(6));
                        polygon_subdivide(0);
                        result = gpu_packet_link((uintptr)packet) << 8;
                        packet = geometry_workspace.chain.cursor;
                        ordering_base = geometry_workspace.draw_ordering;
                        shift = geometry_workspace.depth_shift;
                        winding = geometry_workspace.winding;
                        overlay_mask = geometry_workspace.reflection_mask;
                    }
                    break;
                case 5u:
                    uv0 = records[4];
                    result = geometry_workspace.palette_bias;
                    uv2 = records[6];
                    uv0 += result;
                    uv1 = records[5];
                    if (magnitude < 1568)
                    {
                        ((uint32 *)packet)[0] = 0x09000000;
                        AddPrim(ordering, packet);
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[5] = uv1;
                        ((uint32 *)packet)[9] = uv2;
                        ((uint16 *)packet)[14] = (uint16)(uv2 >> 16);
                        result = geometry_workspace.split[1].screen;
                        primitive_screen(packet, 32, 12);
                        primitive_screen(packet, 8, 13);
                        primitive_screen(packet, 24, 14);
                        ((uint32 *)packet)[4] = result;
                        primitive_screen(packet, 4, 6);
                        packet += 40u;
                    }
                    else
                    {
                        if (!overlay)
                            polygon_positions_save(1);
                        polygon_split_setup(ordering, packet, 1, uv0, uv1, uv2, xport_gte_read_data(6));
                        polygon_subdivide(1);
                        result = gpu_packet_link((uintptr)packet) << 8;
                        packet = geometry_workspace.chain.cursor;
                    }
                    break;
                case 6u:
                    xport_gte_write_data(20, records[7]);
                    xport_gte_write_data(21, records[8]);
                    uv0 = records[4];
                    result = geometry_workspace.palette_bias;
                    uv1 = records[5];
                    uv2 = records[6];
                    ((uint32 *)packet)[0] = 0x09000000;
                    uv0 += result;
                    result = gpu_packet_link((uintptr)packet) << 8;
                    AddPrim(ordering, packet);
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[6] = uv1;
                    ((uint32 *)packet)[9] = uv2;
                    primitive_screen(packet, 32, 12);
                    primitive_screen(packet, 20, 13);
                    primitive_screen(packet, 8, 14);
                    primitive_screen(packet, 4, 6);
                    primitive_screen(packet, 16, 20);
                    primitive_screen(packet, 28, 21);
                    packet += 40u;
                    break;
                case 7u:
                    xport_gte_write_data(20, records[7]);
                    xport_gte_write_data(21, records[8]);
                    xport_gte_write_data(22, records[9]);
                    uv0 = records[4];
                    result = geometry_workspace.palette_bias;
                    uv1 = records[5];
                    uv2 = records[6];
                    ((uint32 *)packet)[0] = 0x0C000000;
                    uv0 += result;
                    AddPrim(ordering, packet);
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[6] = uv1;
                    ((uint32 *)packet)[12] = uv2;
                    ((uint16 *)packet)[18] = (uint16)(uv2 >> 16);
                    result = geometry_workspace.split[1].screen;
                    primitive_screen(packet, 44, 12);
                    primitive_screen(packet, 8, 13);
                    primitive_screen(packet, 32, 14);
                    ((uint32 *)packet)[5] = result;
                    primitive_screen(packet, 4, 6);
                    primitive_screen(packet, 16, 20);
                    primitive_screen(packet, 40, 21);
                    primitive_screen(packet, 28, 22);
                    packet += 52u;
                    break;
            }
        primitive_next:
            records += face_words[group];
        } while (remaining);
        geometry_workspace.draw_cursor = packet;
    }
    return result;
}

static uint32 clipped_flag(void)
{
    PsxGteSnapshot state;
    psx_gte_snapshot(&state);
    return state.flag;
}

static void clipped_screen(uint8 *address, uint32 reg)
{
    ((uint32 *)address)[0] = xport_gte_read_data(reg);
}

static uint32 clipped_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 clipped_restore(void)
{
    uint32 a;
    uint32 b = geometry_workspace.reflection_y, result;
    gte_ctc2(geometry_workspace.reflection_x, 13);
    gte_ctc2(b, 14);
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

static void clipped_save_vectors(uint32 quad)
{
    clip_position_save(quad ? 3 : 2, 0);
    clip_position_save(quad ? 2 : 1, 2);
    clip_position_save(0, 4);
}

static uint32 clipped_fallback_cull(uint32 quad, uint32 winding, uint32 *return_value)
{
    sint32 x = geometry_workspace.eye.v[0], y = geometry_workspace.eye.v[1];
    sint32 z = geometry_workspace.eye.v[2];
    uint32 a, b, c, r0, r2, result;
    if (!quad)
    {
        geometry_workspace.clip[2].position.xy = xport_gte_read_data(0);
        geometry_workspace.clip[2].position.z = xport_gte_read_data(1);
        geometry_workspace.clip[1].position.xy = xport_gte_read_data(2);
        geometry_workspace.clip[1].position.z = xport_gte_read_data(3);
    }
    else
    {
        geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
        geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
    }
    geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
    geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
    gte_ctc2(geometry_workspace.clip[1].position.v[0] - x, 0);
    gte_ctc2(geometry_workspace.clip[1].position.v[1] - y, 2);
    gte_ctc2(geometry_workspace.clip[1].position.v[2] - z, 4);
    xport_gte_write_data(9, geometry_workspace.clip[2].position.v[0] - x);
    xport_gte_write_data(10, geometry_workspace.clip[2].position.v[1] - y);
    xport_gte_write_data(11, geometry_workspace.clip[2].position.v[2] - z);
    xport_gte_execute(0x170000C);
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    xport_gte_write_data(9, geometry_workspace.clip[0].position.v[0] - x);
    xport_gte_write_data(10, geometry_workspace.clip[0].position.v[1] - y);
    xport_gte_write_data(11, geometry_workspace.clip[0].position.v[2] - z);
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
    r0 = geometry_workspace.transform.word[0];
    r2 = geometry_workspace.transform.word[2];
    xport_gte_execute(0x45E012);
    result = geometry_workspace.transform.word[4];
    gte_ctc2(r0, 0);
    gte_ctc2(r2, 2);
    gte_ctc2(result, 4);
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    result = (sint32)(b + ((sint32)a >> 12)) >> 12;
    *return_value = result;
    return c + result ^ winding;
}

static uint32 clipped_bounds(uint32 quad, uint32 *flags, uint32 *result)
{
    uint32 axis, vertex;
    for (axis = 0; axis != 4; axis += 2)
    {
        sint32 minimum = (axis ? geometry_workspace.clip[0].y : geometry_workspace.clip[0].x), maximum = minimum;
        for (vertex = 1; vertex < (quad ? 4 : 3u); ++vertex)
        {
            sint32 value = (axis ? geometry_workspace.clip[vertex].y : geometry_workspace.clip[vertex].x);
            if (value < minimum)
                minimum = value;
            if (value > maximum)
                maximum = value;
        }
        {
            sint32 limit = (axis ? geometry_workspace.view.height : geometry_workspace.view.width);
            if (maximum <= 0)
            {
                *result = minimum;
                return 0;
            }
            *result = (axis ? 511 : 1023) - (maximum - minimum);
            if (minimum >= limit)
                return 0;
            *flags |= *result;
        }
    }
    return 1;
}

static void clipped_backup(uint32 quad)
{
    geometry_workspace.saved_clip[quad ? 3 : 2].xy = xport_gte_read_data(0);
    geometry_workspace.saved_clip[quad ? 3 : 2].z = xport_gte_read_data(1);
    geometry_workspace.saved_clip[quad ? 2 : 1].xy = xport_gte_read_data(2);
    geometry_workspace.saved_clip[quad ? 2 : 1].z = xport_gte_read_data(3);
    geometry_workspace.saved_clip[0].xy = xport_gte_read_data(4);
    geometry_workspace.saved_clip[0].z = xport_gte_read_data(5);
    if (quad)
    {
        uint32 a = geometry_workspace.clip[1].position.xy, b = geometry_workspace.clip[1].position.z;
        geometry_workspace.saved_clip[1].xy = a;
        geometry_workspace.saved_clip[1].z = b;
    }
}

static uint32 clipped_overlay(const MODEL_VECTOR *table, uint8 **packet, uint8 *ordering, uint32 second, uint32 third, uint32 quad, uint32 *flags, uint32 *result)
{
    uint32 a, b, color, clut, i;
    uint32 uv[8];
    geometry_workspace.clip[quad ? 3 : 2].position.xy = xport_gte_read_data(0);
    geometry_workspace.clip[quad ? 3 : 2].position.z = xport_gte_read_data(1);
    geometry_workspace.clip[quad ? 2 : 1].position.xy = xport_gte_read_data(2);
    geometry_workspace.clip[quad ? 2 : 1].position.z = xport_gte_read_data(3);
    if ((sint32)*flags < 0)
    {
        geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
        geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
        clipped_backup(quad);
    }
    model_vector_load(0, table + (second >> 9 & 1023));
    xport_gte_execute(0x4A2012);
    model_vector_load(2, table + (second >> 19 & 1023));
    uv[0] = xport_gte_read_data(9);
    uv[1] = xport_gte_read_data(10);
    (*packet)[12] = (uint8)uv[0];
    (*packet)[13] = (uint8)uv[1];
    xport_gte_execute(0x4AA012);
    model_vector_load(0, table + (third & 1023));
    uv[2] = xport_gte_read_data(9);
    uv[3] = xport_gte_read_data(10);
    (*packet)[20] = (uint8)uv[2];
    (*packet)[21] = (uint8)uv[3];
    xport_gte_execute(0x4A2012);
    if (quad)
    {
        model_vector_load(2, table + (third >> 10 & 1023));
        uv[6] = xport_gte_read_data(9);
        uv[7] = xport_gte_read_data(10);
        (*packet)[36] = (uint8)uv[6];
        (*packet)[37] = (uint8)uv[7];
        xport_gte_execute(0x4AA012);
    }
    clut = geometry_workspace.reflection_texture;
    color = geometry_workspace.reflection_color[quad != 0];
    if ((sint32)*flags >= 0)
    {
        ((uint32 *)*packet)[0] = quad ? 0x09000000 : 0x07000000;
        ((uint32 *)*packet)[1] = color;
        ((uint16 *)*packet)[11] = (uint16)(clut >> 16);
        ((uint16 *)*packet)[7] = (uint16)clut;
    }
    else
    {
        for (i = 0; i < 3; ++i)
        {
            if (i == 2 && !quad)
                continue;
            geometry_workspace.clip[i].u = (uint16)(uv[(i == 2 ? 6 : i * 2)] << 7 | 64);
            geometry_workspace.clip[i].v = (uint16)(uv[(i == 2 ? 7 : i * 2 + 1)] << 7 | 64);
        }
        geometry_workspace.chain.ordering = ordering;
        geometry_workspace.chain.first = *packet;
        geometry_workspace.chain.clip_count = (sint16)(quad ? 4 : 3);
        geometry_workspace.chain.color = color;
        geometry_workspace.chain.clut = (uint16)clut;
        geometry_workspace.chain.page = (uint16)(clut >> 16);
    }
    uv[4] = xport_gte_read_data(9);
    uv[5] = xport_gte_read_data(10);
    (*packet)[28] = (uint8)uv[4];
    (*packet)[29] = (uint8)uv[5];
    if ((sint32)*flags >= 0)
    {
        if (quad)
        {
            a = geometry_workspace.quad_screen;
            clipped_screen(*packet + 32, 12);
            clipped_screen(*packet + 8, 13);
            clipped_screen(*packet + 24, 14);
            ((uint32 *)*packet)[4] = a;
        }
        else
        {
            clipped_screen(*packet + 24, 12);
            clipped_screen(*packet + 16, 13);
            clipped_screen(*packet + 8, 14);
        }
        *result = gpu_packet_link((uintptr)*packet) << 8;
        AddPrim(ordering, *packet);
        *packet += quad ? 40 : 32u;
        return 1;
    }
    geometry_workspace.clip[quad ? 3 : 2].u = (uint16)(uv[4] << 7 | 64);
    geometry_workspace.clip[quad ? 3 : 2].v = (uint16)(uv[5] << 7 | 64);
    a = polygon_clip_draw();
    *packet = geometry_workspace.chain.cursor;
    *flags = 0xFFFFFFFF;
    if (!a)
    {
        *result = clipped_restore();
        return 0;
    }
    model_vector_load(0, &geometry_workspace.saved_clip[quad ? 3 : 2]);
    model_vector_load(2, &geometry_workspace.saved_clip[quad ? 2 : 1]);
    model_vector_load(4, &geometry_workspace.saved_clip[0]);
    if (quad)
    {
        a = geometry_workspace.saved_clip[1].xy;
        b = geometry_workspace.saved_clip[1].z;
        geometry_workspace.clip[1].position.xy = a;
        geometry_workspace.clip[1].position.z = b;
    }
    return 1;
}

static uint32 split_project(SPLIT_VERTEX *points, uint32 count, uint32 depth_register, sint32 *minimum, sint32 *maximum)
{
    uint32 every = 0xFFFF;
    *minimum = *maximum = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        SPLIT_VERTEX *point = &points[i];
        model_vector_load(0, &point->position);
        xport_gte_execute(0x180001);
        sint32 flag = clipped_flag();
        point->screen = xport_gte_read_data(14);
        sint32 depth = xport_gte_read_data(depth_register);
        uint32 mask = depth < geometry_workspace.view.near_z;
        if (point->x < 0)
            mask |= 2;
        if (geometry_workspace.view.width < point->x)
            mask |= 4;
        if (point->y < 0)
            mask |= 8;
        if (geometry_workspace.view.height < point->y)
            mask |= 16;
        if (flag < 0)
            mask |= 32;
        point->flags = (uint16)mask;
        if (depth < *minimum)
            *minimum = depth;
        if (depth > *maximum)
            *maximum = depth;
        every &= mask;
    }
    return every;
}

static uint32 clipped_uv(const SPLIT_VERTEX *vertex, uint32 carrier)
{
    return carrier & 0xFFFF0000 | vertex->uv;
}

static void split_level(SPLIT_VERTEX *const list[4], uint32 quad, sint32 depth, uint32 early_tag)
{
    SPLIT_VERTEX pool[5] = {0};
    SPLIT_VERTEX *first, *second, *third, *fourth = NULL;
    sint32 minimum, maximum, child;
    uint32 count = quad ? 4 : 3;
    polygon_midpoints(list, pool, quad, 1);
    split_project(pool, quad ? 5 : 3, quad ? 11 : 19, &minimum, &maximum);
    uint8 *current = geometry_workspace.chain.cursor;
    {
        uint32 side_uv0 = geometry_workspace.chain.texture << 16, side_uv1 = geometry_workspace.chain.texture;
        uint32 side_color = (quad ? geometry_workspace.chain.alternate_color : geometry_workspace.chain.color);
        for (child = count - 1; child >= 0; --child)
        {
            uint32 area, third_uv, mask;
            if (quad)
            {
                uint32 slot = count - 1 - child;
                first = list[slot];
                second = list[slot + 1 & 3];
                third = pool + 1 + slot;
            }
            else
            {
                sint32 previous = child - 1;
                if (previous < 0)
                    previous = 2;
                first = list[child];
                second = pool + previous;
                third = list[previous];
            }
            mask = (first->flags | second->flags | third->flags) & 32;
            if (mask)
                continue;
            xport_gte_write_data(12, first->screen);
            xport_gte_write_data(13, second->screen);
            xport_gte_write_data(14, third->screen);
            if (!quad && early_tag)
                current[3] = (uint8)7;
            xport_gte_execute(0x1400006);
            third_uv = clipped_uv(third, quad ? side_color : mask);
            side_uv0 = clipped_uv(first, side_uv0);
            side_uv1 = clipped_uv(second, side_uv1);
            if (quad || !early_tag)
                ((uint32 *)current)[1] = side_color;
            else
                ((uint32 *)current)[7] = third_uv;
            ((uint32 *)current)[3] = side_uv0;
            ((uint32 *)current)[5] = side_uv1;
            if (quad || !early_tag)
                ((uint32 *)current)[7] = third_uv;
            else
                ((P_TAG *)current)->addr = gpu_packet_link((uintptr)current) + 32;
            area = xport_gte_read_data(24);
            clipped_screen(current + 8, 12);
            clipped_screen(current + 16, 13);
            if (area)
            {
                clipped_screen(current + 24, 14);
                if (quad || !early_tag)
                {
                    current[3] = (uint8)7;
                    ((P_TAG *)current)->addr = gpu_packet_link((uintptr)current) + 32;
                }
                else
                    ((uint32 *)current)[1] = side_color;
                geometry_workspace.chain.last = current;
                current += 32u;
            }
        }
    }
    geometry_workspace.chain.cursor = current;
    child = 3;
    while (child >= 0)
    {
        uint32 all;
        uint32 any;
        sint32 maximum_depth;
        uint32 area;
        sint32 threshold;
        uint32 uv0;
        uint32 uv1;
        uint32 uv2;
        uint32 uv3;
        uint32 color;
        uint32 descend;
        sint32 previous = child - 1;
        if (previous < 0)
            previous = quad ? 3 : 2;
        if (quad)
        {
            if ((child & 1) == 0)
            {
                first = list[child];
                second = pool + 1 + child;
                third = pool;
                fourth = pool + 1 + previous;
            }
            else
            {
                first = pool + 1 + previous;
                second = list[child];
                third = pool + 1 + child;
                fourth = pool;
            }
        }
        else if (child == 3)
        {
            first = pool;
            second = pool + 1;
            third = pool + 2;
        }
        else
        {
            first = list[child];
            second = pool + child;
            third = pool + previous;
        }
        --child;
        all = first->flags & second->flags & third->flags;
        any = first->flags | second->flags | third->flags;
        if (quad)
        {
            all &= fourth->flags;
            any |= fourth->flags;
        }
        if (all & 31)
            continue;
        maximum_depth = geometry_workspace.chain.split_depth;
        if (any & 32)
        {
            if (depth >= maximum_depth)
                continue;
            descend = 1;
        }
        else
        {
            uint32 area1;
            xport_gte_write_data(12, second->screen);
            xport_gte_write_data(13, first->screen);
            xport_gte_write_data(14, third->screen);
            current = geometry_workspace.chain.cursor;
            uv0 = geometry_workspace.chain.texture << 16;
            xport_gte_execute(0x1400006);
            uv1 = geometry_workspace.chain.texture;
            uv0 = clipped_uv(second, uv0);
            uv1 = clipped_uv(first, uv1);
            ((uint32 *)current)[3] = uv0;
            ((uint32 *)current)[5] = uv1;
            if (quad)
            {
                uv0 = clipped_uv(third, uv0);
                uv1 = clipped_uv(fourth, uv1);
                ((uint32 *)current)[7] = uv0;
                area1 = xport_gte_read_data(24);
                xport_gte_write_data(12, fourth->screen);
                ((uint32 *)current)[9] = uv1;
                color = geometry_workspace.chain.color;
                uv3 = second->screen;
                xport_gte_execute(0x1400006);
                ((uint32 *)current)[2] = uv3;
                ((uint32 *)current)[1] = color;
                current[3] = (uint8)9;
                ((P_TAG *)current)->addr = gpu_packet_link((uintptr)current) + 40;
                threshold = geometry_workspace.chain.split_area;
                area = xport_gte_read_data(24);
                clipped_screen(current + 32, 12);
                area = clipped_abs(area1 - area);
                clipped_screen(current + 16, 13);
                clipped_screen(current + 24, 14);
            }
            else
            {
                color = geometry_workspace.chain.color;
                uv2 = clipped_uv(third, color);
                ((uint32 *)current)[1] = color;
                ((uint32 *)current)[7] = uv2;
                area = clipped_abs(xport_gte_read_data(24));
                clipped_screen(current + 8, 12);
                threshold = geometry_workspace.chain.split_area;
            }
            descend = threshold < (sint32)area && depth < maximum_depth;
            if (!descend)
            {
                if (!quad)
                {
                    clipped_screen(current + 16, 13);
                    clipped_screen(current + 24, 14);
                    current[3] = (uint8)7;
                    ((P_TAG *)current)->addr = gpu_packet_link((uintptr)current) + 32;
                }
                geometry_workspace.chain.last = current;
                geometry_workspace.chain.cursor = current + (quad ? 40 : 32);
            }
        }
        if (descend)
        {
            SPLIT_VERTEX *next[] = {first, second, third, fourth};
            split_level(next, quad, depth + 1, early_tag);
        }
    }
}

void polygon_split_clipped(uint32 quad, uint32 early_tag)
{
    POLYGON_CHAIN *chain = &geometry_workspace.chain;
    SPLIT_VERTEX *p = geometry_workspace.split;
    SPLIT_VERTEX *points[] = {p, p + 1, p + 2, p + 3};
    sint32 minimum, maximum;
    chain->last = chain->cursor = chain->first;
    chain->alternate_color = quad ? chain->color & 0xF7FFFFFF : chain->color | 0x08000000;
    if (split_project(p, quad ? 4 : 3, 11, &minimum, &maximum) & 31)
        return;
    if (maximum - ((maximum - minimum) >> (chain->split_depth + 1u & 31u)) < (uint16)geometry_workspace.view.near_z)
        return;
    split_level(points, quad, 0, early_tag);
    if (chain->first != chain->cursor)
    {
        AddPrims(chain->ordering, chain->first, chain->last);
    }
}

static void clipped_fixed_uv(uint32 uv0, uint32 uv1, uint32 uv2, uint32 quad)
{
    uint32 uv[4], i;
    geometry_workspace.chain.texture = uv1;
    geometry_workspace.chain.clut = (uint16)(uv0 >> 16);
    uv[0] = uv0;
    uv[1] = uv1;
    uv[2] = uv2;
    uv[3] = uv2 >> 16;
    for (i = 0; i != (quad ? 4 : 3u); ++i)
    {
        geometry_workspace.clip[i].u = (uint16)(uv[i] << 7 & 0x7F80 | 64);
        geometry_workspace.clip[i].v = (uint16)(uv[i] >> 1 & 0x7F80 | 64);
    }
}

/* GTMAIN.EXE 800743C0 */
uint32 model_primitives_clipped_draw(const CAR_MESH *model)
{
    uint32 group, result = 0;
    for (group = 0; group != 8; ++group)
    {
        uint32 remaining = model->count[group];
        uint8 *packet;
        const uint32 *records = model->records[group];
        if (!remaining)
            continue;
        packet = geometry_workspace.draw_cursor;

        do
        {
            const MODEL_VECTOR *va = &model->vertices[records[0] & 511];
            const MODEL_VECTOR *vb = &model->vertices[records[0] >> 9 & 511];
            const MODEL_VECTOR *vc = &model->vertices[records[0] >> 18 & 511];
            uint32 quad = group & 1, first = records[0], second, third;
            uint32 flag, minimum, maximum, depth1, depth2, depth3, shift, winding;
            uint8 *ordering;
            uint32 area;
            uint32 area2 = 0;
            sint32 magnitude;
            sint32 cull;
            uint32 bucket;
            uint32 overlay;
            sint32 near_depth;
            uint32 uv0 = 0, uv1 = 0, uv2 = 0;
            if (quad)
            {
                uint32 xy, z;
                model_vector_load(0, vb);
                model_vector_load(2, vc);
                geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                model_vector_load(4, va);
                xport_gte_execute(0x280030);
                second = records[1];
                xy = model->vertices[second & 511].xy;
                z = model->vertices[second & 511].z;
                geometry_workspace.quad_screen = xport_gte_read_data(12);
                geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                flag = clipped_flag();
                winding = geometry_workspace.winding;
                xport_gte_execute(0x1400006);

                xport_gte_write_data(0, xy);
                xport_gte_write_data(1, z);
                area = xport_gte_read_data(24);
                minimum = xport_gte_read_data(17);
                depth1 = xport_gte_read_data(18);
                depth2 = xport_gte_read_data(19);
                near_depth = geometry_workspace.view.near_z;
                shift = geometry_workspace.depth_shift;
                xport_gte_execute(0x180001);

                if (!winding)
                    area = 0 - area;
                maximum = minimum;
                if ((sint32)depth1 < (sint32)minimum)
                    minimum = depth1;
                if ((sint32)maximum < (sint32)depth1)
                    maximum = depth1;
                if ((sint32)depth2 < (sint32)minimum)
                    minimum = depth2;
                if ((sint32)maximum < (sint32)depth2)
                    maximum = depth2;
                --remaining;
                flag |= clipped_flag();
                depth3 = xport_gte_read_data(19);
                xport_gte_execute(0x1400006);
                if ((sint32)maximum < (sint32)depth3)
                    maximum = depth3;
                if ((sint32)depth3 < (sint32)minimum)
                    minimum = depth3;
                result = (sint32)maximum < near_depth;
                if (result)
                    goto clipped_next;
                bucket = ((second >> 31) ? maximum : minimum) << (shift & 31);
                area2 = xport_gte_read_data(24);
                if (winding)
                    area2 = 0 - area2;
                cull = first & area & area2;
            }
            else
            {
                model_vector_load(0, vc);
                model_vector_load(2, vb);
                model_vector_load(4, va);
                xport_gte_execute(0x280030);
                second = records[1];

                shift = geometry_workspace.depth_shift;
                flag = clipped_flag();
                minimum = xport_gte_read_data(17);
                depth1 = xport_gte_read_data(18);
                depth2 = xport_gte_read_data(19);
                near_depth = geometry_workspace.view.near_z;
                winding = geometry_workspace.winding;
                xport_gte_execute(0x1400006);
                maximum = minimum;
                if ((sint32)depth1 < (sint32)minimum)
                    minimum = depth1;
                if ((sint32)maximum < (sint32)depth1)
                    maximum = depth1;
                if ((sint32)depth2 < (sint32)minimum)
                    minimum = depth2;
                if ((sint32)maximum < (sint32)depth2)
                    maximum = depth2;
                --remaining;
                area = xport_gte_read_data(24);
                if (winding)
                    area = 0 - area;
                result = minimum;
                if ((sint32)maximum < near_depth)
                    goto clipped_next;
                bucket = ((second >> 31) ? maximum : minimum) << (shift & 31);
                cull = area & first;
            }
            if ((sint32)flag < 0)
            {
                cull = 0;
                if ((sint32)first < 0)
                    cull = clipped_fallback_cull(quad, winding, &result);
            }
            bucket = (sint32)bucket >> 13;
            if (cull < 0)
                goto clipped_next;
            overlay = geometry_workspace.reflection_mask & first;
            if ((sint32)bucket >= 4096)
                bucket = 4095;
            result = bucket * 4;
            ordering = geometry_workspace.draw_ordering + (sint32)result;
            geometry_workspace.clip[2].screen = xport_gte_read_data(12);
            geometry_workspace.clip[quad ? 0 : 1].screen = xport_gte_read_data(13);
            geometry_workspace.clip[quad ? 3 : 0].screen = xport_gte_read_data(14);
            if (!clipped_bounds(quad, &flag, &result))
                goto clipped_next;
            magnitude = quad ? clipped_abs(area) + clipped_abs(area2) : clipped_abs(area);
            third = records[2];
            if (overlay)
            {
                if (!clipped_overlay(model->normals, &packet, ordering, second, third, quad, &flag, &result))
                {
                    goto clipped_next;
                }
                if ((sint32)flag < 0)
                {
                    if (group == 4 || group == 5)
                        magnitude = quad ? 1568 : 800;
                }
                if ((group == 4 || group == 5) && (sint32)flag >= 0)
                {
                    model_vector_load(0, &geometry_workspace.clip[quad ? 3 : 2].position);
                    model_vector_load(2, &geometry_workspace.clip[quad ? 2 : 1].position);
                }
            }
            xport_gte_write_data(6, records[3]);
            if (group == 2 || group == 3 || group == 6 || group == 7)
            {
                uint32 color_offset = group >= 6 ? 28 : 16;
                xport_gte_write_data(20, records[color_offset / 4]);
                xport_gte_write_data(21, records[color_offset / 4 + 1]);
                if (quad)
                    xport_gte_write_data(22, records[color_offset / 4 + 2]);
            }
            if (group >= 4)
            {
                uv0 = records[4];
                result = geometry_workspace.palette_bias;
                uv1 = records[5];
                uv2 = records[6];
                uv0 += result;
            }
            if ((group == 4 || group == 5) && ((sint32)flag < 0 || magnitude >= (quad ? 1568 : 800)))
            {
                if (quad)
                    geometry_workspace.split[1].position = geometry_workspace.clip[1].position;
                polygon_positions_save(quad);
                polygon_split_setup(ordering, packet, quad, uv0, uv1, uv2, xport_gte_read_data(6));
                polygon_split_clipped(quad, 0);
                packet = geometry_workspace.chain.cursor;
                result = clipped_restore();
                goto clipped_next;
            }
            if ((sint32)flag < 0)
            {
                geometry_workspace.chain.ordering = ordering;
                geometry_workspace.chain.first = packet;
                geometry_workspace.chain.clip_count = (sint16)(quad ? 4 : 3);
                if (group >= 6)
                    clipped_fixed_uv(uv0, uv1, uv2, quad);
                clipped_save_vectors(quad);
                geometry_workspace.chain.color = xport_gte_read_data(6);
                if (group == 2 || group == 3 || group >= 6)
                {
                    geometry_workspace.clip[0].color = xport_gte_read_data(6);
                    geometry_workspace.clip[1].color = xport_gte_read_data(20);
                    geometry_workspace.clip[2].color = xport_gte_read_data(21);
                    if (quad)
                        geometry_workspace.clip[3].color = xport_gte_read_data(22);
                }
                if (group >= 6)
                    polygon_clip_textured_gouraud();
                else if (group >= 2)
                    polygon_clip_gouraud();
                else
                    polygon_clip_flat();
                packet = geometry_workspace.chain.cursor;
                result = clipped_restore();
                goto clipped_next;
            }
            switch (group)
            {
                case 0u:
                    ((uint32 *)packet)[0] = 0x04000000;
                    clipped_screen(packet + 16, 12);
                    clipped_screen(packet + 12, 13);
                    clipped_screen(packet + 8, 14);
                    clipped_screen(packet + 4, 6);
                    break;
                case 1u:
                    ((uint32 *)packet)[0] = 0x05000000;
                    result = geometry_workspace.quad_screen;
                    clipped_screen(packet + 20, 12);
                    clipped_screen(packet + 8, 13);
                    clipped_screen(packet + 16, 14);
                    ((uint32 *)packet)[3] = result;
                    clipped_screen(packet + 4, 6);
                    break;
                case 2u:
                    ((uint32 *)packet)[0] = 0x06000000;
                    clipped_screen(packet + 24, 12);
                    clipped_screen(packet + 16, 13);
                    clipped_screen(packet + 8, 14);
                    clipped_screen(packet + 4, 6);
                    clipped_screen(packet + 12, 20);
                    clipped_screen(packet + 20, 21);
                    break;
                case 3u:
                    ((uint32 *)packet)[0] = 0x08000000;
                    result = geometry_workspace.quad_screen;
                    clipped_screen(packet + 32, 12);
                    clipped_screen(packet + 8, 13);
                    clipped_screen(packet + 24, 14);
                    ((uint32 *)packet)[4] = result;
                    clipped_screen(packet + 4, 6);
                    clipped_screen(packet + 12, 20);
                    clipped_screen(packet + 28, 21);
                    clipped_screen(packet + 20, 22);
                    break;
                case 4u:
                    ((uint32 *)packet)[0] = 0x07000000;
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[5] = uv1;
                    ((uint32 *)packet)[7] = uv2;
                    clipped_screen(packet + 24, 12);
                    clipped_screen(packet + 16, 13);
                    clipped_screen(packet + 8, 14);
                    clipped_screen(packet + 4, 6);
                    break;
                case 5u:
                    ((uint32 *)packet)[0] = 0x09000000;
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[5] = uv1;
                    ((uint32 *)packet)[9] = uv2;
                    ((uint16 *)packet)[14] = (uint16)(uv2 >> 16);
                    result = geometry_workspace.quad_screen;
                    clipped_screen(packet + 32, 12);
                    clipped_screen(packet + 8, 13);
                    clipped_screen(packet + 24, 14);
                    ((uint32 *)packet)[4] = result;
                    clipped_screen(packet + 4, 6);
                    break;
                case 6u:
                    ((uint32 *)packet)[0] = 0x09000000;
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[6] = uv1;
                    ((uint32 *)packet)[9] = uv2;
                    clipped_screen(packet + 32, 12);
                    clipped_screen(packet + 20, 13);
                    clipped_screen(packet + 8, 14);
                    clipped_screen(packet + 4, 6);
                    clipped_screen(packet + 16, 20);
                    clipped_screen(packet + 28, 21);
                    break;
                case 7u:
                    ((uint32 *)packet)[0] = 0x0C000000;
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[6] = uv1;
                    ((uint32 *)packet)[12] = uv2;
                    ((uint16 *)packet)[18] = (uint16)(uv2 >> 16);
                    result = geometry_workspace.quad_screen;
                    clipped_screen(packet + 44, 12);
                    clipped_screen(packet + 8, 13);
                    clipped_screen(packet + 32, 14);
                    ((uint32 *)packet)[5] = result;
                    clipped_screen(packet + 4, 6);
                    clipped_screen(packet + 16, 20);
                    clipped_screen(packet + 40, 21);
                    clipped_screen(packet + 28, 22);
                    break;
            }
            result = gpu_packet_link((uintptr)packet) << 8;
            AddPrim(ordering, packet);
            {
                static const uint32 sizes[8] = {20, 24, 28, 36, 32, 40, 40, 52};
                packet += sizes[group];
            }
        clipped_next:
            records += face_words[group];
        } while (remaining);
        geometry_workspace.draw_cursor = packet;
    }
    return result;
}
