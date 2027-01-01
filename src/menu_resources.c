#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "menu_resources.h"
#include "car_catalog.h"
#include "game_state.h"
#include "menu_catalog.h"
#include "menu_session.h"
#include "menu_sound.h"
#include "save.h"
#include "archive.h"
#include "disc_files.h"

static void glyph_row_expand(uint32 *pixels, uint16 bits, uint32 foreground, uint32 background)
{
    static const uint16 coverage[16] = {0x0000, 0xF000, 0x0F00, 0xFF00, 0x00F0, 0xF0F0, 0x0FF0, 0xFFF0, 0x000F, 0xF00F, 0x0F0F, 0xFF0F, 0x00FF, 0xF0FF, 0x0FFF, 0xFFFF};
    uint32 mask;
    mask = (uint32)coverage[bits & 15] << 16 | coverage[bits >> 4 & 15];
    pixels[0] = mask & foreground | ~mask & background;
    mask = (uint32)coverage[bits >> 8 & 15] << 16 | coverage[bits >> 12];
    pixels[1] = mask & foreground | ~mask & background;
}

void menu_glyph_expand16(uint32 *pixels, const uint8 *bitmap, uint32 colors, sint32 pitch)
{
    uint32 foreground, background, stride, half, negative, bits, pair;
    FUNCTION_MARKER(0x80035594, "GTMENU.EXE");
    foreground = colors & 15;
    foreground |= foreground << 4;
    foreground |= foreground << 8;
    foreground |= foreground << 16;
    background = colors & 0xF0000;
    background |= background << 4;
    background |= background << 8;
    background |= background >> 16;
    half = ((uintptr)bitmap & 2) != 0;
    negative = pitch < 0;
    stride = negative ? 0 - (uint32)pitch : (uint32)pitch;
    if (negative)
    {
        pixels[0] = background;
        pixels[1] = background;
        pixels += stride;
    }
    if (half)
    {
        bits = bitmap[0] | (uint32)bitmap[1] << 8;
        bitmap += 2;
        glyph_row_expand(pixels, bits, foreground, background);
        pixels += stride;
    }
    for (pair = 0; pair < 7; ++pair)
    {
        bits = bitmap[0] | (uint32)bitmap[1] << 8 | (uint32)bitmap[2] << 16 | (uint32)bitmap[3] << 24;
        bitmap += 4;
        glyph_row_expand(pixels, bits, foreground, background);
        pixels += stride;
        glyph_row_expand(pixels, bits >> 16, foreground, background);
        if (!negative || !half || pair < 6)
            pixels += stride;
    }
    if (!half)
    {
        glyph_row_expand(pixels, bitmap[0] | (uint32)bitmap[1] << 8, foreground, background);
        if (!negative)
            pixels += stride;
    }
    if (!negative)
    {
        pixels[0] = background;
        pixels[1] = background;
    }
}

MENU_DATA menu_image_read(const char *name)
{
    FUNCTION_MARKER(0x80017590, "GTMENU.EXE");
    uint32 index = resource_names_find(menu_resources.images, 1043, name);
    ARCHIVE_SECTION section = archive_section(&menu_resources.textures, index);
    if (!section.size || section.size > 382616 || !section.compressed_size)
        game_failure("menu image extent", index);
    uint8 *input = calloc(1, section.compressed_size + 4);
    MENU_DATA image = {calloc(1, section.size + 4), section.size};
    FILE *file = xport_fopen("DATA/MENU_IMG.ARC", "rb");
    if (!input || !image.data || !file || fseek(file, (long)(menu_resources.image_offset + section.offset), SEEK_SET) || xport_fread(input, 1, section.compressed_size, file) != section.compressed_size)
        game_failure("menu image read", index);
    fclose(file);
    lz_decode(image.data, image.size, input, section.compressed_size + 4, image.size);
    free(input);
    return image;
}

MENU_READER menu_sequence_find(const char *name)
{
    FUNCTION_MARKER(0x80017668, "GTMENU.EXE");
    uint32 index = resource_names_find(menu_resources.tracks, 14, name);
    ARCHIVE_SECTION section = archive_section(&menu_resources.sequences, index);
    const uint8 *data = menu_resources.sequences.data - 16 + section.offset;
    return (MENU_READER){data, data + section.size};
}

const MENU_ICON menu_icons[26] = {
    {656, 493, 1012, 256, 48,  32 },
    {656, 494, 1012, 288, 48,  32 },
    {656, 495, 1012, 320, 48,  32 },
    {656, 480, 960,  416, 88,  16 },
    {656, 481, 960,  432, 88,  16 },
    {656, 482, 960,  448, 88,  16 },
    {656, 483, 992,  256, 40,  24 },
    {656, 484, 992,  280, 40,  24 },
    {656, 485, 992,  304, 40,  24 },
    {656, 486, 992,  328, 40,  24 },
    {656, 487, 992,  352, 40,  24 },
    {656, 488, 1002, 256, 40,  24 },
    {656, 489, 1002, 280, 40,  24 },
    {656, 490, 1002, 304, 40,  24 },
    {656, 491, 1002, 328, 40,  24 },
    {656, 492, 1002, 352, 40,  24 },
    {656, 498, 992,  376, 40,  24 },
    {656, 499, 1002, 376, 40,  24 },
    {640, 480, 984,  384, 32,  32 },
    {640, 482, 960,  384, 32,  32 },
    {640, 483, 968,  384, 32,  32 },
    {640, 484, 976,  384, 32,  32 },
    {640, 485, 960,  256, 128, 128},
    {640, 510, 1012, 352, 28,  12 },
    {656, 496, 832,  0,   92,  92 },
    {656, 497, 855,  0,   92,  92 },
};

uint32 debug_message(const char *text)
{
    return printf("%s", text);
}

uint32 debug_integer(const char *format, sint32 value)
{
    return printf(format, value);
}

MENU_HANDLERS menu_handlers;
MENU_CURSOR menu_cursor;

void menu_input_reset(void)
{
    menu_handlers = (MENU_HANDLERS){0};
    menu_cursor = (MENU_CURSOR){.glow_direction = 1, .glow = 127, .highlight_direction = 1, .highlight = 127, .first_port = 0xFFFFFFFF, .second_port = 0xFFFFFFFF, .restore = 1, .delay_frames = 3};
}

void event_callback_invoke(const MENU_EVENT *event)
{
    if (!menu_handlers.active)
        game_failure("missing menu event handler", 0);
    menu_handlers.active(event);
}

typedef DISC_FILE GT_MENU_ARCHIVE_FILE;

static const GT_MENU_ARCHIVE_FILE *menu_archive_find(const char *name, uint32 sector)
{
    const GT_MENU_ARCHIVE_FILE *file;
    if (name)
    {
        char path[128];
        if (!menu_path_resolve(path, name))
            return NULL;
        file = disc_find_path(path);
    }
    else
    {
        file = disc_find_sector(sector);
    }
    if (!file)
    {
        menu_file_error = 2;
    }
    return file;
}

ARCHIVE_TABLE archive_table_read(const char *name, uint8 *buffer, uint32 capacity, const ARCHIVE_PROFILE *profile, uint32 owner)
{
    if (!name || !buffer || capacity < 16)
        game_failure("archive directory storage", owner);
    for (;;)
    {
        *profile->error = 5;
        const DISC_FILE *file = profile->find(name, 0);
        FILE *stream = file ? disc_open(file, 0, profile->error) : NULL;
        if (stream)
        {
            uint32 ok = capacity <= file->bytes && xport_fread(buffer, 1, capacity, stream) == capacity;
            fclose(stream);
            if (ok)
            {
                uint16 count, flags;
                memcpy(&count, buffer + 14, 2);
                memcpy(&flags, buffer + 12, 2);
                if (count > (capacity - 16) / 12 || !(flags & 0x8000))
                    game_failure("compressed archive directory", owner);
                *profile->error = 0;
                return (ARCHIVE_TABLE){buffer + 16, file->sector, file->bytes, count, flags};
            }
            *profile->error = 5;
        }
        profile->retry(owner);
    }
}

sint32 archive_decode(FILE *stream, uint8 *output, uint32 packed_bytes, uint32 decoded_bytes, uint32 *error, uint8 *complete)
{
    uint32 input_capacity;
    uint8 *input = disc_read_packed(stream, packed_bytes, decoded_bytes, &input_capacity, error);
    if (!input)
    {
        if (*error != 12)
        {
            *complete = 1;
        }
        return 0;
    }
    if (decoded_bytes)
    {
        lz_decode(output, decoded_bytes, input, input_capacity, decoded_bytes);
    }
    free(input);
    *complete = 1;
    return 1;
}

void archive_section_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity, const ARCHIVE_PROFILE *profile, uint32 owner)
{
    ARCHIVE_SECTION section = archive_section(table, index);
    if (!output || !section.size || section.size > capacity || !section.compressed_size)
        game_failure("compressed archive section", index);
    for (;;)
    {
        *profile->error = 5;
        const DISC_FILE *file = profile->find(name, table->sector);
        if (file && (file->sector != table->sector || file->bytes != table->file_size))
            game_failure("archive file changed", owner);
        FILE *stream = file ? disc_open(file, section.offset, profile->error) : NULL;
        if (stream)
        {
            sint32 ok = profile->decode(stream, output, section.compressed_size, section.size);
            fclose(stream);
            if (ok)
            {
                *profile->error = 0;
                return;
            }
            if (*profile->error == 12)
                game_failure("archive decode allocation", owner);
        }
        profile->retry(owner);
    }
}

static sint32 menu_archive_decode(FILE *stream, uint8 *output, uint32 packed_bytes, uint32 decoded_bytes)
{
    return archive_decode(stream, output, packed_bytes, decoded_bytes, &menu_file_error, &menu_stream.complete);
}

static void menu_archive_retry(uint32 owner)
{
    runtime_noop();
}

static const ARCHIVE_PROFILE menu_archive_profile = {&menu_file_error, menu_archive_find, menu_archive_decode, menu_archive_retry};

ARCHIVE_TABLE menu_archive_open(const char *name, uint8 *buffer, uint32 capacity)
{
    return archive_table_read(name, buffer, capacity, &menu_archive_profile, 0x80030FF8);
}

void menu_archive_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity)
{
    archive_section_read(name, table, index, output, capacity, &menu_archive_profile, 0x80031134);
}

void menu_database_read(const char *name, uint8 *output, uint32 bytes)
{
    char path[128];
    size_t size;
    menu_file_error = 5;
    if (!menu_path_resolve(path, name))
        game_failure("menu database path", 0);
    const DISC_FILE *asset = disc_find_path(path);
    if (!asset || !xport_file_size(asset->path, &size) || !size || size > bytes)
        game_failure("menu database size", bytes);
    uint32 capacity = (uint32)size + 7u & ~3u;
    uint8 *compressed = calloc(1, capacity);
    if (!compressed)
        game_failure("menu database allocation", capacity);
    FILE *stream = xport_fopen(asset->path, "rb");
    if (!stream || xport_fread(compressed, 1, size, stream) != size || ferror(stream))
        game_failure("menu database read", capacity);
    fclose(stream);
    lz_decode(output, bytes, compressed, capacity, bytes);
    free(compressed);
    menu_stream.complete = 1;
    menu_file_error = 0;
}

TRADE_MENU trade_menu = {
    .pulse = {5, 100, -1}
};

uint32 trade_open(void)
{
    PROFILE_FILE *payload = &trade_menu.profile;
    MENU_EVENT_HANDLER callback;
    uint16 previous_mode;
    sint32 size;
    sint32 count;

    size = save_section_load(SAVE_CAREER, payload, sizeof(*payload));
    count = size == 27560 ? (sint16)payload->career.count : 0;
    if (size != 27560 || !save_payload_valid(payload) || !payload->career.sessions || count <= 0 || count > 100)
    {
        sound_effect(6);
        return 0;
    }
    callback = menu_handlers.active;
    memset(&trade_menu.dialog, 0, sizeof(trade_menu.dialog));
    trade_menu.active = 1;
    trade_menu.selected = NULL;
    menu_handlers.trade = callback;
    previous_mode = menu_page.category;
    menu_page.category = 7;
    menu_page.previous = previous_mode;
    text_surface_reset();
    menu_selection_set_active(1);
    save_record_ids_decode(payload);
    trade_catalog_rebuild();
    menu_trade_page(3);
    menu_handlers.active = menu_catalog_event;
    return 1;
}

uint32 menu_back(void)
{
    uint16 previous_mode;
    MENU_EVENT_HANDLER callback;

    menu_selection_set_active(0);
    trade_menu.active = 0;
    trade_menu.selected = NULL;
    callback = menu_handlers.trade;
    previous_mode = menu_page.category;
    menu_page.category = 2;
    menu_handlers.active = callback;
    menu_page.previous = previous_mode;
    return menu_page_open("HOME.HTM");
}

sint32 ascii_lower(sint32 character)
{
    return tolower((uint8)character);
}

void simulation_run(void)
{
    disc_mount();
    /* reuse the shared GPU/DMA register service for the menu queue */
    psx_native_bus_bind();
    /* resume host callbacks stopped by the outgoing overlay */
    ResetCallbackPSX();
    runtime_environment_reset();
    menu_program_run();
}
