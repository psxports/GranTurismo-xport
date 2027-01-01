#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"
#include "render.h"
#include "game_state.h"
#include "xport_trace.h"
#include "game_services.h"
#include "psx_gte.h"

/* GTMAIN.EXE 8006F3AC */
sint32 frame_defaults(RACE_CONTROLS *controls)
{
    static const RACE_CONTROLS defaults = {
        1, {10, 11, 7, 14, 15, 12, 9, 8, 13},
         {10, 11, 16, 17, 18, 12, 4, 6, 13},
         {128, 8, 64},
         {16, 192},
         {16, 192},
         {10, 11, 18, 14, 15, 12, 9, 8, 13},
         {0, 255},
         {0, 255},
         14, 15
    };
    if (controls->initialized)
        return 1;
    *controls = defaults;
    return (sint8)controls->analog_brake[1];
}

/* GTMAIN.EXE 8006F498 */
uint32 packet_draw_area_set(uint8 *ordering_link, uint32 offset, uint32 top_left, uint32 bottom_right)
{
    uint8 *packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x03000000;
    ((uint32 *)packet)[1] = top_left | 0xE3000000;
    ((uint32 *)packet)[2] = bottom_right | 0xE4000000;
    ((uint32 *)packet)[3] = offset | 0xE5000000;
    AddPrim(ordering_link, packet);
    race_frame.cursor = packet + 16;
    return gpu_packet_link((uintptr)packet);
}

static uint8 *packet_rectangle_words(uint8 *ordering_link, uint32 first, uint32 second, uint32 color)
{
    uint8 *packet;
    sint32 x0 = (sint16)first, y0 = (sint16)(first >> 16);
    sint32 x1 = (sint16)second, y1 = (sint16)(second >> 16);
    sint32 comparison = y1 < y0;
    y0 += comparison;
    y1 += comparison ^ 1;
    packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x05000000;
    comparison = x1 < x0;
    x0 += comparison;
    x1 += comparison ^ 1;
    ((uint32 *)packet)[1] = color ^ 0x29000000;
    ((uint16 *)packet)[4] = (uint16)x0;
    ((uint16 *)packet)[5] = (uint16)y0;
    ((uint16 *)packet)[6] = (uint16)x1;
    ((uint16 *)packet)[7] = (uint16)y0;
    ((uint16 *)packet)[8] = (uint16)x0;
    ((uint16 *)packet)[9] = (uint16)y1;
    ((uint16 *)packet)[10] = (uint16)x1;
    ((uint16 *)packet)[11] = (uint16)y1;
    AddPrim(ordering_link, packet);
    race_frame.cursor = packet + 24;
    return packet;
}

/* GTMAIN.EXE 8006F4F0 */
uint8 *packet_rectangle_draw(uint8 *ordering_link, const sint16 *corners4, uint32 color)
{
    return packet_rectangle_words(ordering_link, (uint16)corners4[0] | (uint32)(uint16)corners4[1] << 16, (uint16)corners4[2] | (uint32)(uint16)corners4[3] << 16, color);
}

/* GTMAIN.EXE 8006F590 */
uint8 *packet_page_set(uint8 *ordering_link, uint16 page)
{
    uint8 *packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x01000000;
    ((uint32 *)packet)[1] = page | 0xE1000000;
    AddPrim(ordering_link, packet);
    race_frame.cursor = packet + 8;
    return packet;
}

static void packet_line_draw(uint8 *packet, uint32 color, sint32 x0, sint32 y0, sint32 x1, sint32 y1)
{
    ((uint32 *)packet)[1] = color;
    ((uint16 *)packet)[4] = (uint16)x0;
    ((uint16 *)packet)[5] = (uint16)y0;
    ((uint16 *)packet)[6] = (uint16)x1;
    ((uint16 *)packet)[7] = (uint16)y1;
}

static uint32 packet_outline_words(uint8 *ordering_link, uint32 first, uint32 second, uint32 color)
{
    sint32 x0 = (sint16)first, y0 = (sint16)(first >> 16);
    sint32 x1 = (sint16)second, y1 = (sint16)(second >> 16), swap;
    uint8 *packet, *cursor, *last;
    if (x1 < x0)
    {
        swap = x0;
        x0 = x1;
        x1 = swap;
    }
    if (y1 < y0)
    {
        swap = y0;
        y0 = y1;
        y1 = swap;
    }
    packet = race_frame.cursor;
    cursor = packet;
    last = packet;
    color ^= 0x41000000;
    if (x0 == x1 || y0 == y1)
    {
        ((uint32 *)cursor)[0] = 0x03000000;
        packet_line_draw(cursor, color, x0, y0, x1, y1);
        cursor += 16u;
    }
    else
    {
        ((P_TAG *)cursor)->addr = gpu_packet_link((uintptr)cursor) + 16;
        cursor[3] = (uint8)3;
        packet_line_draw(cursor, color, x0, y0, x1, y0);
        cursor += 16u;
        ((P_TAG *)cursor)->addr = gpu_packet_link((uintptr)cursor) + 16;
        last = cursor;
        cursor[3] = (uint8)3;
        packet_line_draw(cursor, color, x0, y1, x1, y1);
        cursor += 16u;
        if (y1 - y0 >= 2)
        {
            ((P_TAG *)cursor)->addr = gpu_packet_link((uintptr)cursor) + 16;
            ++y0;
            --y1;
            cursor[3] = (uint8)3;
            packet_line_draw(cursor, color, x0, y0, x0, y1);
            cursor += 16u;
            ((P_TAG *)cursor)->addr = gpu_packet_link((uintptr)cursor) + 16;
            last = cursor;
            cursor[3] = (uint8)3;
            packet_line_draw(cursor, color, x1, y0, x1, y1);
            cursor += 16u;
        }
    }
    AddPrims(ordering_link, packet, last);
    race_frame.cursor = cursor;
    return gpu_packet_link((uintptr)last);
}

/* GTMAIN.EXE 8006F624 */
uint32 packet_outline_draw(uint8 *ordering_link, const sint16 *corners4, uint32 color)
{
    return packet_outline_words(ordering_link, (uint16)corners4[0] | (uint32)(uint16)corners4[1] << 16, (uint16)corners4[2] | (uint32)(uint16)corners4[3] << 16, color);
}

uint32 packet_sprite_draw(uint8 *ordering_link, uint32 xy, uint32 uv_clut, uint32 wh, uint32 color)
{
    uint8 *packet;
    FUNCTION_MARKER(0x800706BC, "GTMAIN.EXE");
    packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x04000000;
    ((uint32 *)packet)[2] = xy;
    ((uint32 *)packet)[3] = uv_clut;
    ((uint32 *)packet)[4] = wh;
    ((uint32 *)packet)[1] = color ^ 0x65000000;
    AddPrim(ordering_link, packet);
    race_frame.cursor = packet + 20;
    return gpu_packet_link((uintptr)packet);
}

/* GTMAIN.EXE 800702BC */
uint32 race_packet_buffer_select(uint32 index)
{
    return packet_buffer_select(&race_frame, index);
}

FRAME_BUFFERS boot_frame, race_frame, menu_frame, arcade_frame, ending_frame;

void packet_buffers_publish(FRAME_BUFFERS *frame, uint32 *storage, uint32 bytes)
{
    if (!bytes || bytes > 0x20000 || bytes & 3 || !gpu_register_packet_range(storage, bytes * 2))
        game_failure("packet storage", bytes);
    frame->base[0] = (uint8 *)storage;
    frame->base[1] = frame->base[0] + bytes;
    frame->capacity = bytes;
}

uint32 packet_buffer_select(FRAME_BUFFERS *frame, uint32 index)
{
    if (index >= 2)
        game_failure("frame buffer index", index);
    frame->active = index;
    frame->cursor = frame->base[index];
    frame->end = frame->cursor + frame->capacity;
    return gpu_packet_link((uintptr)frame->cursor) + frame->capacity;
}

/* GTMAIN.EXE 8006F0A0 */
void packet_buffers(uint32 *storage, uint32 bytes)
{
    FUNCTION_MARKER(0x8006F0A0, "GTMAIN.EXE");
    packet_buffers_publish(&race_frame, storage, bytes);
}

/* GTMAIN.EXE 8006F0D0 */
sint32 race_background_draw(uint8 enabled, uint8 red, uint8 green, uint8 blue)
{
    FUNCTION_MARKER(0x8006F0D0, "GTMAIN.EXE");
    return frame_background_draw(&race_frame, enabled, red, green, blue);
}

/* GTMAIN.EXE 80030AE4 */
uint32 race_screen_rectangle_draw(uint8 *ordering_link)
{
    static const sint16 footer_strip[4] = {0, 216, 320, 240};
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering_link, footer_strip, 0));
}

uint32 frame_background_draw(FRAME_BUFFERS *frame, uint8 enabled, uint8 red, uint8 green, uint8 blue)
{
    uint32 index;
    for (index = 0; index < 2; ++index)
    {
        DRAWENV *draw = &frame->canvases[index];
        draw->isbg = enabled;
        draw->r0 = red;
        draw->g0 = green;
        draw->b0 = blue;
    }
    return 0;
}

static sint32 resource_render_divide(uint32 numerator, sint32 denominator)
{
    sint32 value = numerator;
    if (!denominator)
        game_failure("Original wheel BREAK 7", 0x800714F8);
    if (value == -2147483647 - 1 && denominator == -1)
        game_failure("Original wheel BREAK 6", 0x80071510);
    return value / denominator;
}

/* GTMAIN.EXE 8007146C */
uint32 car_wheels_draw(const CAR_GEOMETRY *model, sint32 roll, sint16 steering, sint16 pitch)
{
    uint32 index;
    for (index = 0; index != 4; ++index)
    {
        uint32 width = model->axle[index >> 1].width;
        sint32 radius = model->axle[index >> 1].radius;
        sint32 scale = resource_render_divide(width << 12, radius);
        uint32 yaw = (index & 2) ? 0 : (uint32)steering;
        uint32 z = roll, half;
        if (index & 1)
        {
            yaw -= 1024;
            z = 0 - z;
        }
        else
            yaw += 1024;
        model_rotation(&geometry_workspace.wheel_rotation, (sint16)yaw, pitch, (sint16)z);
        model_wheel_matrix(scale);
        half = (index & 1) ? 0 - width : width;
        half = (sint32)half >> 1;
        model_position(model->wheel[index][0] + half, model->wheel[index][1], model->wheel[index][2]);
        model_wheel_draw((uint32)radius << 4, 0);
    }
    return 0;
}

/* GTMAIN.EXE 800787BC */
static sint32 roster_index_models(sint32 count, uint32 *ids, uint32 *id_count)
{
    uint32 unique = 0, item = 0, key = 0;
    while ((sint32)item < count)
    {
        RACE_CAR_ENTRY *car = &race_roster.cars[item];
        uint32 id = car->id, found = 0;
        while (found < unique)
        {
            if (ids[found] == id)
                break;
            ++found;
        }
        if (found == unique)
            ids[unique++] = id;
        car->tpage = (uint16)found;
        car->clut = (uint16)key;
        ++item;
        ++key;
    }
    *id_count = unique;
    if (race_resources.page_count < unique)
        return 1;
    return 2 * (race_resources.palette_count < key);
}

/* GTMAIN.EXE 800788C0 */
uint32 car_section_load(const char *path, const ARCHIVE_TABLE *table, uint32 section, CAR_GEOMETRY *destination)
{
    uint32 size = archive_section(table, section).size;
    if (size > sizeof(destination->file))
        game_failure("model size", size);
    uint8 *data = archive_read_section(path, table, section);
    memcpy(destination->file, data, size);
    free(data);
    return size;
}

/* GTMAIN.EXE 8006E420 */
sint32 roster_decode_models(const ARCHIVE_TABLE *table, sint32 count, CAR_GEOMETRY *destinations, uint32 destinations_count)
{
    uint32 ids[ROSTER_CAPACITY], sorted[ROSTER_CAPACITY], unique, group;
    if (count > ROSTER_CAPACITY)
        game_failure("model count", (uint32)count);
    sint32 result = roster_index_models(count, ids, &unique);
    if (result)
        return result;
    for (group = 0; group < unique; ++group)
    {
        uint32 value = ids[group], index;
        for (index = 0; index < group; ++index)
        {
            uint32 previous = sorted[index];
            if ((sint32)value < (sint32)previous)
            {
                sorted[index] = value;
                value = previous;
            }
        }
        sorted[group] = value;
    }
    for (group = 0; group < unique; ++group)
    {
        uint32 id = sorted[group], archive_index = id + race_resources.car_offset;
        uint32 section = archive_index << 1, item = 0;
        uint8 *data = archive_read_section(race_resources.car_path, table, section);
        CAR_TEXTURE image = car_texture_view(data, archive_section(table, section).size);
        sint32 page = -1;
        while ((sint32)item < count)
        {
            RACE_CAR_ENTRY *car = &race_roster.cars[item];
            if (car->id == id)
            {
                uint32 palette;
                if (page < 0)
                {
                    page = race_resources.pages[car->tpage];
                    texture_page_upload(&image, page);
                }
                car->tpage = (uint16)page;
                memcpy(car->tint_masks, image.tint_masks, sizeof(image.tint_masks));
                palette = race_resources.palettes[car->clut];
                texture_palette_upload(&image, palette, car->variant);
                car->clut = (uint16)palette;
            }
            ++item;
        }
        free(data);
        {
            if (group >= destinations_count)
                game_failure("car model destination", group);
            CAR_GEOMETRY *bundle = &destinations[group];
            uint32 size = car_section_load(race_resources.car_path, table, section + 1, bundle);
            item = 0;
            while ((sint32)item < count)
            {
                RACE_CAR_ENTRY *car = &race_roster.cars[item];
                if (car->id == id)
                    car->geometry = bundle;
                ++item;
            }
            model_bundle_relocate(bundle, size, page);
        }
    }
    return result;
}

/* GTMAIN.EXE 8006E890 */
uint16 color555_blend(uint16 first, uint16 second, sint16 weight)
{
    uint32 a, b, transparency = first >> 15;
    xport_gte_write_data(8, 4096 - weight);
    xport_gte_write_data(9, first & 31);
    xport_gte_write_data(10, first >> 5 & 31);
    xport_gte_write_data(11, first >> 10 & 31);
    xport_gte_execute(0x190003D);
    xport_gte_write_data(8, weight);
    xport_gte_write_data(9, second & 31);
    xport_gte_write_data(10, second >> 5 & 31);
    xport_gte_write_data(11, second >> 10 & 31);
    xport_gte_execute(0x1A0003E);
    if (weight >= 2048)
        transparency = second >> 15;
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    return (uint16)(a >> 12 | (b >> 12) << 5 | (xport_gte_read_data(27) >> 12) << 10 | transparency << 15);
}

static uint32 resource_render_timer_read(void)
{
    return GetRCnt(1) & 65535;
}

/* GTMAIN.EXE 8006C2B4 */
/* SCUS_941.94 80011E10 */
uint32 timer_random_next(void)
{
    uint32 a = resource_render_timer_read(), b = resource_render_timer_read(), c = resource_render_timer_read();
    uint32 result = a & 65535 ^ b << 6, d = resource_render_timer_read();
    return result ^ c << 12 ^ d << 18;
}

static sint32 resource_render_text_emit(sint8 character)
{
    return text_glyph(character);
}

/* GTMAIN.EXE 8006C6C8 */
sint32 text_format(uint8 *ordering, sint16 x, sint16 y, const char *format, FORMAT_ARGUMENTS *arguments)
{
    text_bind(ordering);
    race_text_position_set(x, y);
    return race_format_engine(resource_render_text_emit, format, arguments);
}

/* GTMAIN.EXE 8006C3B8 */
const char *car_file_environment(void)
{
    return environment_value_get("car.file");
}

uint32 gpu_display_status_get(void)
{
    const uint32 address = 0x1F801814;
    uint32 value;

    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE)
    {
        game_failure("GPU queue prior memory error", address);
    }
    GpuRasterState raster;
    if (gpu_port_read(4, &value) != 1)
        game_failure("GPU status port service", address);
    gpu_export_raster(&raster);
    value = value & ~0x600 | raster.draw_flags & 0x600;
    if (xport_memory_error() != XPORT_MEMORY_ERROR_NONE)
    {
        game_failure("GPU queue register route", address);
    }
    return value;
}

void ending_idle(void)
{
    VSync(-1);
    if (psx_vblank_failed() || xport_memory_error() != XPORT_MEMORY_ERROR_NONE)
    {
        game_failure("GTEND cooperative scene clock", 0x80010D0C);
    }
}
