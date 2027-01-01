#include "game_state.h"
#include "psx_gte.h"
#include "game_services.h"

static uint32 colored_clip(uint32 gouraud)
{
    CLIP_VERTEX *points[15];
    uint32 count = polygon_clip_vertices(points, 0, gouraud);
    if (!count)
        return 0;
    uint8 *packet;
    uint32 result;
    CLIP_VERTEX **left = points, **right = points + count - 1, *first, *last;
    {
        uint32 color;
        uint8 *last_packet = NULL;
        if (gouraud)
        {
            color = geometry_workspace.chain.color >> 24;
            packet = geometry_workspace.chain.first;
            color |= 8;
        }
        else
        {
            color = geometry_workspace.chain.color;
            packet = geometry_workspace.chain.first;
            color |= 0x08000000;
        }
        first = *left;
        ++left;
        last = *right;
        --right;
        while (left < right)
        {
            uint8 *next = packet + (gouraud ? 36 : 24);
            uint32 a, b;
            ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + (uint32)(next - packet);
            packet[3] = (uint8)(gouraud ? 8 : 5);
            if (gouraud)
            {
                a = first->color;
                b = first->screen;
                ((uint32 *)packet)[1] = a;
                ((uint32 *)packet)[2] = b;
                a = last->color;
                b = last->screen;
                ((uint32 *)packet)[5] = a;
                ((uint32 *)packet)[6] = b;
                first = *left;
                ++left;
                last = *right;
                --right;
                a = first->color;
                b = first->screen;
                ((uint32 *)packet)[3] = a;
                ((uint32 *)packet)[4] = b;
                a = last->color;
                b = last->screen;
                last_packet = packet;
                ((uint32 *)packet)[7] = a;
                packet[7] = (uint8)color;
                ((uint32 *)packet)[8] = b;
            }
            else
            {
                a = first->screen;
                b = last->screen;
                ((uint32 *)packet)[2] = a;
                ((uint32 *)packet)[4] = b;
                first = *left;
                ++left;
                last = *right;
                --right;
                a = first->screen;
                b = last->screen;
                last_packet = packet;
                ((uint32 *)packet)[3] = a;
                ((uint32 *)packet)[1] = color;
                ((uint32 *)packet)[5] = b;
            }
            packet = next;
        }
        geometry_workspace.chain.cursor = packet;
        if (left == right)
        {
            CLIP_VERTEX *middle;
            uint32 a, b;
            if (gouraud)
            {
                color &= 0xFFF7;
                a = first->color;
                b = first->screen;
                ((uint32 *)packet)[1] = a;
                ((uint32 *)packet)[2] = b;
                a = last->color;
                b = last->screen;
                ((uint32 *)packet)[5] = a;
                ((uint32 *)packet)[6] = b;
                middle = *left;
                ((uint32 *)packet)[0] = 0x06000000;
                packet[7] = (uint8)color;
                a = middle->color;
                b = middle->screen;
                last_packet = packet;
                ((uint32 *)packet)[3] = a;
                ((uint32 *)packet)[4] = b;
                geometry_workspace.chain.cursor = packet + 28;
            }
            else
            {
                color &= 0xF7FFFFFF;
                a = first->screen;
                b = last->screen;
                ((uint32 *)packet)[2] = a;
                ((uint32 *)packet)[4] = b;
                middle = *left;
                ((uint32 *)packet)[0] = 0x04000000;
                ((uint32 *)packet)[1] = color;
                a = middle->screen;
                last_packet = packet;
                ((uint32 *)packet)[3] = a;
                geometry_workspace.chain.cursor = packet + 20;
            }
        }
        AddPrims(geometry_workspace.chain.ordering, geometry_workspace.chain.first, last_packet);
        result = 1;
    }

    polygon_clip_restore();
    return result;
}

/* GTMAIN.EXE 80068CB0 */
/* GTMENU.EXE 8003E074 */
/* GTOS.EXE 80038680 */
sint32 polygon_clip_flat(void)
{
    return colored_clip(0);
}

/* GTMAIN.EXE 80069254 */
/* GTMENU.EXE 8003F720 */
/* GTOS.EXE 80039738 */
sint32 polygon_clip_gouraud(void)
{
    return colored_clip(1);
}

static void textured_vertex_packet(uint8 *packet, const CLIP_VERTEX *vertex, uint32 offset)
{
    uint32 color = vertex->color, screen = vertex->screen, uv;
    *(uint32 *)(packet + offset) = color;
    uv = vertex->uv;
    *(uint32 *)(packet + offset + 4) = screen;
    uv >>= 7;
    packet[offset + 8] = (uint8)uv;
    packet[offset + 9] = (uint8)(uv >> 16);
}

static uint32 textured_clip(void)

{
    const uint32 gouraud = 1;
    CLIP_VERTEX *points[15];
    uint32 count = polygon_clip_vertices(points, 1, gouraud);
    if (!count)
        return 0;
    uint8 *packet;
    uint32 result;
    CLIP_VERTEX **left = points, **right = points + count - 1, *first, *last;
    {
        uint32 color = geometry_workspace.chain.color >> 24, clut, page;
        uint8 *last_packet = NULL;
        packet = geometry_workspace.chain.first;
        clut = geometry_workspace.chain.clut;
        page = geometry_workspace.chain.page;
        color |= 8;
        first = *left;
        ++left;
        last = *right;
        --right;
        while (left < right)
        {
            uint8 *next = packet + 52;
            ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + (uint32)(next - packet);
            packet[3] = (uint8)12;
            textured_vertex_packet(packet, first, 4);
            textured_vertex_packet(packet, last, 28);
            first = *left;
            ++left;
            last = *right;
            --right;
            textured_vertex_packet(packet, first, 16);
            textured_vertex_packet(packet, last, 40);
            last_packet = packet;
            packet[7] = (uint8)color;
            ((uint16 *)packet)[7] = (uint16)clut;
            ((uint16 *)packet)[13] = (uint16)page;
            packet = next;
        }
        geometry_workspace.chain.cursor = packet;
        if (left == right)
        {
            CLIP_VERTEX *middle;
            color &= 0xFFF7;
            textured_vertex_packet(packet, first, 4);
            textured_vertex_packet(packet, last, 28);
            middle = *left;
            ((uint32 *)packet)[0] = 0x09000000;
            packet[7] = (uint8)color;
            ((uint16 *)packet)[7] = (uint16)clut;
            ((uint16 *)packet)[13] = (uint16)page;
            textured_vertex_packet(packet, middle, 16);
            last_packet = packet;
            geometry_workspace.chain.cursor = packet + 40;
        }
        AddPrims(geometry_workspace.chain.ordering, geometry_workspace.chain.first, last_packet);
        result = 1;
    }

    polygon_clip_restore();
    return result;
}

/* GTMAIN.EXE 80069864 */
/* GTMENU.EXE 8003FD30 */
/* GTOS.EXE 80039D48 */
sint32 polygon_clip_textured_gouraud(void)
{
    return textured_clip();
}

static sint32 rectangle_divide(uint32 numerator, sint32 denominator, uint32 address)
{
    if (!denominator)
        game_failure("Original rectangle BREAK 7", address);
    if (numerator == 0x80000000 && denominator == -1)
        game_failure("Original rectangle BREAK 6", address);
    return (sint32)numerator / denominator;
}

/* GTMAIN.EXE 8007208C */
/* GTMENU.EXE 80036FB0 */
/* GTOS.EXE 8003160C */
uint32 view_rectangle_prepare(SCENE_VIEW *view)
{
    uint32 a, b, values[9], result;
    sint32 left, right, top, bottom;

    left = rectangle_divide((view->left - ((uint32)view->center_x)) << 12, view->distance, 0x800720A4);

    right = rectangle_divide((view->right - ((uint32)view->center_x)) << 12, view->distance, 0x800720E8);

    top = rectangle_divide((view->center_y - ((uint32)view->top)) << 12, view->distance, 0x8007212C);

    bottom = rectangle_divide((view->center_y - ((uint32)view->bottom)) << 12, view->distance, 0x80072170);
    values[0] = (uint16)view->top;
    values[1] = (uint16)view->right;
    values[2] = (uint16)view->top;
    values[3] = (uint16)view->left;
    values[4] = (uint16)view->bottom;
    values[5] = (uint16)view->right;
    values[6] = (uint16)view->bottom;
    values[7] = (uint16)view->left;
    values[8] = (uint16)view->left;
    view->corners[0].y = values[0];
    view->corners[1].x = values[1];
    view->corners[1].y = values[2];
    view->corners[2].x = values[3];
    view->corners[2].y = values[4];
    view->corners[3].x = values[5];
    view->corners[3].y = values[6];
    view->corners[0].x = values[8];
    view->slope[0] = left;
    view->slope[2] = right;
    view->slope[1] = top;
    view->slope[3] = bottom;
    view->corners[4].x = values[7];
    result = (uint16)view->top;
    a = (uint16)view->right;
    b = (uint16)view->bottom;
    view->corners[5].y = result;
    view->corners[6].x = a;
    view->corners[7].y = b;
    return result;
}

/* GTMAIN.EXE 80072418 */
sint32 font_string_draw(uint8 *ordering_link, sint32 x, sint32 y, const char *text)
{
    uint8 *link = primitive_texture_page(ordering_link);
    return font_render(&race_text, &race_frame.cursor, link, x, y, text, 0, 1);
}

/* Native string storage with the original proportional glyph and kerning algorithm */
uint32 font_render(const FONT_STATE *state, uint8 **cursor, uint8 *link, uint32 x, uint32 y, const char *text, uint32 spacing, uint32 extra)
{
    uint8 *packet = *cursor;
    uint32 result = gpu_packet_link((uintptr)link), xpos = x;
    uint8 current = (uint8)*text;
    while (current)
    {
        const FONT_GLYPH *glyph = &state->glyphs[current];
        packet = font_emit_glyph(state, link, packet, glyph, xpos, y);
        ++text;
        current = (uint8)*text;
        result = font_glyph_width_measure(glyph, current) + spacing;
        xpos += extra + result;
    }
    *cursor = packet;
    return result;
}
