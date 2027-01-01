#include <string.h>
#include <stdlib.h>

#include "game_state.h"
#include "menu_resources.h"
#include "game_runtime.h"
#include "game_services.h"
#include "psx_gte.h"
#include "xport_trace.h"
#include "psx_spu.h"

uint32 menu_draw_area_set(uint8 *ordering, uint32 offset, uint32 first, uint32 last)
{
    uint8 *packet;
    FUNCTION_MARKER(0x80031F64, "GTMENU.EXE");
    packet = menu_frame.cursor;
    ((uint32 *)packet)[0] = 0x03000000;
    ((uint32 *)packet)[1] = first | 0xE3000000;
    ((uint32 *)packet)[2] = last | 0xE4000000;
    ((uint32 *)packet)[3] = offset | 0xE5000000;
    AddPrim(ordering, packet);
    menu_frame.cursor = packet + 16;
    return gpu_packet_link((uintptr)packet);
}

const char *model_color_name_get(uint32 id, sint8 code)
{
    FUNCTION_MARKER(0x80032180, "GTMENU.EXE");
    const PART_SECTION *section = resource_group(38);
    if (section->stride != 84)
        game_failure("color names stride", section->stride);
    for (uint32 i = 0; i < section->count; ++i)
    {
        const uint8 *record = part_record(section, i + 1);
        uint16 model;
        memcpy(&model, record, 2);
        if (model != id)
            continue;
        for (uint32 slot = 0; slot < 16; ++slot)
        {
            if ((sint8)record[2 + slot] != (sint8)(code | 0x20))
                continue;
            uint32 key;
            memcpy(&key, record + 20 + 4 * slot, 4);
            return menu_label(section, key);
        }
        break;
    }
    return "";
}

uint32 line_packet(uint8 *ordering, const uint32 vertices[2], uint32 color)
{
    uint8 *packet;
    uint32 first, second;
    FUNCTION_MARKER(0x800325B4, "GTMENU.EXE");
    first = vertices[0];
    second = vertices[1];
    packet = menu_frame.cursor;
    ((uint32 *)packet)[0] = 0x03000000;
    ((uint32 *)packet)[1] = color ^ 0x41000000;
    ((uint32 *)packet)[2] = first;
    ((uint32 *)packet)[3] = second;
    AddPrim(ordering, packet);
    menu_frame.cursor = packet + 16;
    return gpu_packet_link((uintptr)packet);
}

/* GTMAIN.EXE 8006F798 */
/* GTOS.EXE 8002BD18 */
/* GTMENU.EXE 8003230C */
void text_surface_upload(TEXT_SURFACE *state)
{
    DrawSync(0);
    LoadImagePSX(&state->area, state->pixels);
    state->root = NULL;
    state->x = state->y = 0;
    state->count = 0;
}

/* original compressed GTMENU font pages with aligned decoder lookahead */
static const union
{
    uint32 alignment;
    uint8 bytes[18192];
} menu_font_pixels = {

#include "menu_font_pixels.inc"
};

static const union
{
    uint32 alignment;
    uint8 bytes[16400];
} menu_symbol_pixels = {

#include "menu_symbol_pixels.inc"
};

uint32 font_texture_initialize(FONT_STATE *state, uint32 texture_page)
{
    FUNCTION_MARKER(0x80032678, "GTMENU.EXE");
    uint32 x = (texture_page & 15) << 6, y = (texture_page >> 4) << 8;
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 64, 256};
    uint32 *pixels = temp_acquire(32768);
    DrawSync(0);
    if (state == &menu_text.primary)
        lz_decode((uint8 *)pixels, 32768, menu_font_pixels.bytes, sizeof(menu_font_pixels.bytes), 32768);
    else
        lz_decode((uint8 *)pixels, 32768, menu_symbol_pixels.bytes, sizeof(menu_symbol_pixels.bytes), 32768);
    LoadImagePSX(&rectangle, pixels);
    font_texture_reset(state, texture_page);
    uint32 result = DrawSync(0);
    temp_release(pixels);
    return result;
}

uint32 polygon_draw(uint8 *ordering, const uint32 *vertices, sint32 count, uint32 color)
{
    uint32 left = 0, right = (uint32)count - 1;
    uint8 *cursor, *first, *last_packet, *packet;
    uint32 a, b;
    FUNCTION_MARKER(0x80035328, "GTMENU.EXE");
    color ^= 0x29000000;
    cursor = menu_frame.cursor;
    a = vertices[0];
    b = vertices[right];
    first = cursor;
    last_packet = cursor;
    if (count >= 4 && (sint32)left < (sint32)right)
    {
        do
        {
            packet = cursor;
            cursor += 24;
            ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + 24;
            ++left;
            --right;
            packet[3] = (uint8)5;
            ((uint32 *)packet)[1] = color;
            ((uint32 *)packet)[2] = a;
            ((uint32 *)packet)[3] = b;
            a = vertices[left];
            last_packet = packet;
            b = vertices[right];
            ((uint32 *)packet)[4] = a;
            ((uint32 *)packet)[5] = b;
        } while ((sint32)left < (sint32)right);
    }
    if (left == right)
    {
        packet = cursor;
        color &= 0xF7FFFFFF;
        cursor += 20;
        ((P_TAG *)packet)->addr = gpu_packet_link((uintptr)packet) + 20;
        ++left;
        packet[3] = (uint8)4;
        ((uint32 *)packet)[1] = color;
        ((uint32 *)packet)[2] = a;
        ((uint32 *)packet)[3] = b;
        a = vertices[left];
        last_packet = packet;
        ((uint32 *)packet)[4] = a;
    }
    AddPrims(ordering, first, last_packet);
    menu_frame.cursor = cursor;
    return gpu_packet_link((uintptr)last_packet);
}

/* GTMENU.EXE 80035430 */
/* GTMAIN.EXE 800792E8 */
/* GTOS.EXE 80030478 */
uint32 *text_surface_acquire(TEXT_SURFACE *context, uint16 code, uint32 *x_out, uint32 *y_out)
{
    GLYPH_NODE **link = &context->root;
    uint32 mask = 1;
    while (*link)
    {
        GLYPH_NODE *node = *link;
        if (node->code == code)
        {
            *x_out = node->x;
            *y_out = node->y;
            return NULL;
        }
        link = &node->branch[(code & mask & 0xFFFF) != 0];
        mask <<= 1;
    }
    uint32 x_offset = (context->area.x & 63) * 4;
    uint32 y_offset = (uint8)context->area.y;
    sint32 x = context->x, y = context->y;
    if (context->right < x + 16 || context->bottom < y + 16)
    {
        *x_out = x_offset;
        *y_out = y_offset;
        return NULL;
    }
    if (context->count >= 256)
        game_failure("menu glyph slot", context->count);
    context->x = (sint16)(x + 16);
    if (context->x >= context->right)
    {
        context->x = 0;
        context->y = (sint16)(y + 16);
    }
    *x_out = x + x_offset;
    *y_out = y + y_offset;
    GLYPH_NODE *slot = &context->nodes[context->count++];
    *slot = (GLYPH_NODE){.code = code, .x = (uint16)*x_out, .y = (uint16)*y_out};
    *link = slot;
    return context->pixels + y * context->pitch + (x >> 3);
}

uint32 layout_glyph_draw(uint16 code, uint8 *ordering, uint32 position, uint32 size, uint32 shade)
{
    uint32 *pixels;
    const uint8 *bitmap;
    TEXT_SURFACE *context;
    uint32 offset = 0, page, command, uv, tex_x, tex_y;
    uint8 *packet;
    uint32 x, width, y, height, right, bottom;
    FUNCTION_MARKER(0x8002C96C, "GTMENU.EXE");
    context = text_surface_address_get();
    pixels = text_surface_acquire(context, code, &tex_x, &tex_y);
    if (pixels)
    {
        bitmap = Krom2RawAdd2(code);
        menu_glyph_expand16(pixels, bitmap, context->colors, context->pitch);
    }
    if (menu_layout.flags & 0x20000)
        offset = menu_layout.glyph_offset;
    page = context->page;
    command = 0x2C000000;
    if (shade == 1)
    {
        command = 0x2E000000;
        page &= 0xFF9FFFFF;
    }
    x = (sint16)position;
    width = (sint16)size;
    height = (size >> 16) - 1;
    y = position >> 16;
    width -= 1;
    command = (command | context->color) & 0xFF000000;
    command |= menu_layout.color;
    uv = (tex_y & 0xFF) << 8 | tex_x & 0xFF;
    page += (tex_x & 0x1F00) << 8;
    packet = menu_frame.cursor;
    page += (tex_y & 0x100) << 12;
    menu_frame.cursor = packet + 40;
    AddPrim(ordering, packet);
    packet[3] = (uint8)9;
    ((uint16 *)packet)[11] = (uint16)(page >> 16);
    right = x + width;
    ((uint16 *)packet)[4] = (uint16)(x + offset);
    ((uint16 *)packet)[5] = (uint16)y;
    ((uint16 *)packet)[9] = (uint16)y;
    bottom = y + height;
    ((uint16 *)packet)[8] = (uint16)(right + offset);
    ((uint16 *)packet)[10] = (uint16)(uv + 15);
    ((uint16 *)packet)[6] = (uint16)uv;
    ((uint32 *)packet)[1] = command;
    ((uint16 *)packet)[7] = (uint16)page;
    ((uint16 *)packet)[12] = (uint16)x;
    ((uint16 *)packet)[13] = (uint16)bottom;
    ((uint16 *)packet)[16] = (uint16)right;
    ((uint16 *)packet)[17] = (uint16)bottom;
    ((uint16 *)packet)[14] = (uint16)(uv + 0xF00);
    ((uint16 *)packet)[18] = (uint16)(uv + 0xF0F);
    return gpu_packet_link((uintptr)packet);
}
