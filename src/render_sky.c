#include "game_state.h"
#include "game_services.h"
#include "frame.h"
#include "hd.h"

/* Unverified draft adapted from existing phase polygon translation */
/* GTMAIN.EXE 8001A0E0 */
void background_plane_draw(void)
{
    uint32 positions[3][4], lengths[3], colors[3];
    SCENE_VIEW *view = &geometry_workspace.view;
    uint32 material_first = sky_mesh.materials[0], material_second = sky_mesh.materials[1];
    const sint16 plane[3] = {view->inverse.v[1], view->inverse.v[4], view->inverse.v[7]};
    uint8 *head = geometry_workspace.background_ordering + 4;
    uint32 phase = view_plane_intersections(view, plane);
    uint32 opaque_first = (phase < 8 ? material_first : material_second) & 0xF7FFFFFF;
    uint32 translucent_first = (phase < 8 ? material_first : material_second) | 0x08000000;
    uint32 opaque_second = (phase < 8 ? material_second : material_first) & 0xF7FFFFFF;
    uint32 translucent_second = (phase < 8 ? material_second : material_first) | 0x08000000;
    uint32 result;
    uint32 packets = 0;
    if (phase < 16)
    {
        uint32 variant = phase < 8 ? phase : 15 - phase;
        switch (variant)
        {
            case 0u:
                packets = 1;
                lengths[0] = 4;
                colors[0] = translucent_second;
                positions[0][0] = 8;
                positions[0][1] = 12;
                positions[0][2] = 16;
                positions[0][3] = 20;
                break;
            case 1u:
                packets = 3;
                lengths[0] = 3;
                lengths[1] = 3;
                lengths[2] = 4;
                colors[0] = opaque_first;
                colors[1] = opaque_second;
                colors[2] = translucent_second;
                positions[0][0] = 8;
                positions[0][1] = 24;
                positions[0][2] = 28;
                positions[1][0] = 28;
                positions[1][1] = 12;
                positions[1][2] = 20;
                positions[2][0] = 28;
                positions[2][1] = 24;
                positions[2][2] = 20;
                positions[2][3] = 16;
                break;
            case 2u:
                packets = 3;
                lengths[0] = 3;
                lengths[1] = 3;
                lengths[2] = 4;
                colors[0] = opaque_first;
                colors[1] = opaque_second;
                colors[2] = translucent_second;
                positions[0][0] = 28;
                positions[0][1] = 12;
                positions[0][2] = 32;
                positions[1][0] = 28;
                positions[1][1] = 8;
                positions[1][2] = 16;
                positions[2][0] = 28;
                positions[2][1] = 32;
                positions[2][2] = 16;
                positions[2][3] = 20;
                break;
            case 3u:
                packets = 2;
                lengths[0] = 4;
                lengths[1] = 4;
                colors[0] = translucent_first;
                colors[1] = translucent_second;
                positions[0][0] = 24;
                positions[0][1] = 8;
                positions[0][2] = 32;
                positions[0][3] = 12;
                positions[1][0] = 24;
                positions[1][1] = 16;
                positions[1][2] = 32;
                positions[1][3] = 20;
                break;
            case 4u:
                packets = 3;
                lengths[0] = 3;
                lengths[1] = 3;
                lengths[2] = 4;
                colors[0] = opaque_first;
                colors[1] = opaque_second;
                colors[2] = translucent_second;
                positions[0][0] = 36;
                positions[0][1] = 16;
                positions[0][2] = 24;
                positions[1][0] = 36;
                positions[1][1] = 8;
                positions[1][2] = 24;
                positions[2][0] = 36;
                positions[2][1] = 8;
                positions[2][2] = 20;
                positions[2][3] = 12;
                break;
            case 5u:
                packets = 2;
                lengths[0] = 4;
                lengths[1] = 4;
                colors[0] = translucent_first;
                colors[1] = translucent_second;
                positions[0][0] = 28;
                positions[0][1] = 8;
                positions[0][2] = 36;
                positions[0][3] = 16;
                positions[1][0] = 28;
                positions[1][1] = 12;
                positions[1][2] = 36;
                positions[1][3] = 20;
                break;
            case 7u:
                packets = 3;
                lengths[0] = 3;
                lengths[1] = 3;
                lengths[2] = 4;
                colors[0] = opaque_second;
                colors[1] = opaque_first;
                colors[2] = translucent_first;
                positions[0][0] = 36;
                positions[0][1] = 32;
                positions[0][2] = 20;
                positions[1][0] = 36;
                positions[1][1] = 32;
                positions[1][2] = 12;
                positions[2][0] = 36;
                positions[2][1] = 12;
                positions[2][2] = 16;
                positions[2][3] = 8;
                break;
            default:
                break;
        }

        if (packets)
        {
            uint8 *current = race_frame.cursor, *next = NULL;
            race_frame.cursor = current + 8 + 4 * lengths[0];
            for (uint32 packet = 0; packet < packets; ++packet)
            {
                setlen(current, lengths[packet] + 1);
                AddPrim(head, current);
                result = view->corners[(positions[packet][0] - 8) / 4].packed;
                if (packet + 1 < packets)
                    next = race_frame.cursor;
                ((uint32 *)current)[2] = result;
                for (uint32 vertex = 1; vertex + 1 < lengths[packet]; ++vertex)
                {
                    result = view->corners[(positions[packet][vertex] - 8) / 4].packed;
                    ((uint32 *)current)[2 + vertex] = result;
                }
                uint32 final_vertex = view->corners[(positions[packet][lengths[packet] - 1] - 8) / 4].packed;
                if (packet + 1 < packets)
                {
                    race_frame.cursor = next + 8 + 4 * lengths[packet + 1];
                }
                ((uint32 *)current)[1] = colors[packet];
                ((uint32 *)current)[1 + lengths[packet]] = final_vertex;
                current = next;
            }
        }
    }
}

static sint32 polygon_gte_flags_get(void)
{
    PsxGteSnapshot state;
    psx_gte_snapshot(&state);
    return state.flag;
}

static void sky_polygon_draw(uint32 *record, uint32 group)
{
    uint32 quad = group & 1, gouraud = group >> 1 & 1, textured = group >> 2;
    uint32 count = 3 + quad, step = 1 + gouraud + textured;
    uint32 screen[4], common = 0x80008000;
    uint32 indices[4] = {record[0] & 4095, record[0] >> 12 & 4095, record[1] & 4095, record[1] >> 12 & 4095};
    uint8 *ordering = geometry_workspace.background_ordering + ((record[0] & 0x1000000) ? 0 : 4);
    CLIP_VERTEX *clip = geometry_workspace.clip;
    for (uint32 i = 0; i < 3; ++i)
    {
        model_vector_load(i * 2, &sky_mesh.vertices[indices[i]]);
    }
    xport_gte_execute(0x280030);
    sint32 flags = polygon_gte_flags_get();
    if (quad)
    {
        screen[0] = xport_gte_read_data(12);
        model_vector_load(0, &sky_mesh.vertices[indices[3]]);
        xport_gte_execute(0x180001);
        flags |= polygon_gte_flags_get();
    }
    uint32 distance = gte_read_h();
    if (flags < 0)
    {
        if (distance < 1024)
            return;
        if (!quad && (xport_gte_read_data(17) | xport_gte_read_data(18) | xport_gte_read_data(19)) < distance >> 1)
            return;
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        screen[i + quad] = xport_gte_read_data(12 + i);
    }
    if (distance >= 1024)
    {
        sint32 left = 32767, top = 32767, right = -32768, bottom = -32768;
        for (uint32 i = 0; i < count; ++i)
        {
            clip[i].screen = screen[i];
            sint32 x = clip[i].x, y = clip[i].y;
            if (x < left)
                left = x;
            if (x > right)
                right = x;
            if (y < top)
                top = y;
            if (y > bottom)
                bottom = y;
        }
        sint32 width = geometry_workspace.view.width, height = geometry_workspace.view.height;
        if (right <= 0 || left >= width || bottom <= 0 || top >= height)
            return;
        if (quad)
            flags |= left | top | width - right | height - bottom;
        else
            flags |= 1023 - (right - left) | 511 - (bottom - top);
    }
    if (flags >= 0)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            common &= screen[i];
        }
        if (!common)
        {
            for (uint32 i = 0; i < count; ++i)
            {
                record[4 + i * step] = screen[i];
            }
            AddPrim(ordering, record + 2);
        }
        return;
    }

    POLYGON_CHAIN *chain = &geometry_workspace.chain;
    chain->ordering = ordering;
    chain->first = race_frame.cursor;
    chain->clip_count = (sint16)count;
    chain->color = record[3];
    if (textured)
    {
        chain->texture = record[5 + step];
        chain->clut = (uint16)(record[5] >> 16);
    }
    for (uint32 i = 0; i < count; ++i)
    {
        CLIP_VERTEX *vertex = &clip[quad && i >= 2 ? 5 - i : i];
        vertex->position = sky_mesh.vertices[indices[i]];
        if (gouraud)
            vertex->color = record[3 + i * step];
        if (textured)
        {
            uint32 uv = record[5 + i * step];
            vertex->u = (uint16)(uv << 7 & 0x7F80 | 0x40);
            vertex->v = (uint16)(uv >> 1 & 0x7F80 | 0x40);
        }
    }
    if (textured && gouraud)
        polygon_clip_textured_gouraud();
    else if (textured)
        polygon_clip_draw();
    else if (gouraud)
        polygon_clip_gouraud();
    else
        polygon_clip_flat();
    race_frame.cursor = chain->cursor;
}

/* GTMAIN.EXE 8001A758 */
void background_mesh_draw(uint32 side)
{
    if (side >= 2)
        game_failure("sky packet side", side);
    model_translation(0);
    geometry_workspace.transform = geometry_workspace.view.inverse;
    model_matrix_bind(&geometry_workspace.transform);
    if (hd_course_active())
        return;
    uint32 *record = sky_mesh.packets[side];
    for (uint32 group = 0; group < 8; ++group)
    {
        for (uint32 i = 0; i < sky_mesh.counts[group]; ++i)
        {
            sky_polygon_draw(record, group);
            record += sky_record_words[group];
        }
    }
}

/* GTMAIN.EXE 8001C108 */
void background_draw(uint8 *ordering, sint32 view_index)
{
    uint32 group;
    geometry_workspace.background_ordering = ordering;
    group = view_index - 1u;
    if (!view_index)
        group = race_frame.draw;
    background_mesh_draw(group);
    background_plane_draw();
}
