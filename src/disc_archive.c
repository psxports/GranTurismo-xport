#include <string.h>
#include <stdlib.h>

#include "game_state.h"
#include "game_services.h"
#include "game_runtime.h"
#include "archive.h"
#include "stream.h"
#include "cd.h"
#include "psx_spu.h"

/* GTMAIN.EXE 8006AD20 */
ARCHIVE_TABLE archive_open(const char *path, uint8 *buffer, uint32 capacity)
{
    uint8 descriptor[24];
    ARCHIVE_TABLE table;
    uint16 count;
    if (!path || !buffer || capacity < 16)
        game_failure("archive directory", capacity);
    for (;;)
    {
        if (cd_file_query(path, descriptor) == -1)
            continue;
        CdlLOC location = {descriptor[0], descriptor[1], descriptor[2], 0};
        table.sector = CdPosToInt(&location);
        if (cd_file_read(buffer, capacity, table.sector, capacity) != -1)
            break;
    }
    memcpy(&table.file_size, descriptor + 4, sizeof(table.file_size));
    memcpy(&table.flags, buffer + 12, sizeof(table.flags));
    memcpy(&count, buffer + 14, sizeof(count));
    table.data = buffer + 16;
    table.entries = (capacity - 16) / 12;
    if (count < table.entries)
        table.entries = count;
    return table;
}

ARCHIVE_SECTION archive_section(const ARCHIVE_TABLE *table, uint32 index)
{
    ARCHIVE_SECTION section;
    if (index >= table->entries)
        game_failure("archive section index", index);
    const uint8 *record = table->data + index * 12;
    memcpy(&section.offset, record, 4);
    memcpy(&section.compressed_size, record + 4, 4);
    memcpy(&section.size, record + 8, 4);
    if (section.offset > table->file_size || ((table->flags & 0x8000) ? section.compressed_size : section.size) > table->file_size - section.offset)
        game_failure("archive section extent", index);
    return section;
}

static sint32 archive_transfer(const ARCHIVE_TABLE *table, ARCHIVE_SECTION section, uint8 *output, uint32 bytes)
{
    if (table->flags & 0x8000)
    {
        uint64 offset = ((uint64)table->sector << 11) + section.offset;
        if (offset > 0xFFFFFFFF)
            game_failure("archive file offset", section.offset);
        return cd_file_decode(output, bytes, (uint32)offset, section.compressed_size, bytes);
    }
    return cd_file_read(output, bytes + 3 & ~3, table->sector + (section.offset >> 11), bytes);
}

uint8 *archive_read_section(const char *path, const ARCHIVE_TABLE *table, uint32 index)
{
    ARCHIVE_SECTION section = archive_section(table, index);
    if (!section.size || section.size > 0xFFFFFFC0)
        game_failure("archive section size", section.size);
    /* reserve padding for the last SPU transfer block */
    uint8 *output = calloc(1, section.size + 63);
    if (!output)
        game_failure("archive section allocation", section.size);
    return archive_load(path, table, index, output, section.size + 63);
}

/* GTMAIN.EXE 8006AE5C */
uint8 *archive_load(const char *path, const ARCHIVE_TABLE *table, uint32 index, uint8 *destination, uint32 capacity)
{
    uint8 descriptor[24];
    for (;;)
    {
        if (cd_file_query(path, descriptor) == -1)
            continue;
        ARCHIVE_SECTION section = archive_section(table, index);
        uint32 bytes = section.size;
        if (bytes > 0xFFFFFFFC)
            game_failure("archive section size", bytes);
        if (!destination)
            game_failure("archive destination", index);
        if (((table->flags & 0x8000) ? bytes : bytes + 3 & ~3u) > capacity)
            game_failure("archive destination size", bytes);
        if (archive_transfer(table, section, destination, bytes) == -1)
            continue;
        return destination;
    }
}

SOUND_BANK race_effects;
uint32 race_effect_volume = 0x4000;

const SOUND_SAMPLE *race_sample(uint32 index)
{
    if (index >= race_effects.sample_count)
        game_failure("race sample", index);
    return &race_effects.samples[index];
}

/* GTMAIN.EXE 80070DD8 */
void race_instrument_load(SOUND_BANK *bank, uint32 spu_base, uint32 mode)
{
    uint8 directory[2048];
    const char *path = race_sound_path_get();
    ARCHIVE_TABLE table = archive_open(path, directory, sizeof(directory));
    ARCHIVE_SECTION entry = archive_section(&table, mode);
    if (mode > 2 || !entry.size || entry.size > 179740)
        game_failure("race bank", mode);
    MENU_DATA image = {archive_read_section(path, &table, mode), entry.size};
    MENU_DATA samples = instrument_bank_decode(bank, &image, spu_base);
    race_sound_sample_upload(spu_base, samples.data, samples.size);
    free(image.data);
}

/* GTMAIN.EXE 80071698 */
/* GTEND.EXE 80015550 */
/* GTMENU.EXE 80035064 */
/* GTOS.EXE 8002BFE8 */
/* SCUS_941.94 80011A5C */
uint8 *lz_decode(uint8 *destination, uint32 destination_capacity, const uint8 *source, uint32 source_capacity, sint32 output_bytes)
{
    uint32 produced = 0, cursor = 0, flags = 0, bit = 0;
    sint32 remaining = output_bytes;
    if (remaining <= 0)
        return destination;
    if (!destination || (uint32)remaining > destination_capacity)
        game_failure("Native LZ output extent", 0x80071698);
    if (!source)
        game_failure("LZ input", source_capacity);
    while (remaining > 0)
    {
        uint32 word, amount, distance, i;
        flags >>= 1;
        if (!bit)
        {
            if (cursor >= source_capacity)
                game_failure("LZ flags", cursor);
            flags = source[cursor++];
        }
        if (cursor >= source_capacity)
            game_failure("LZ token", cursor);
        word = source[cursor++];
        if (!(flags & 1))
        {
            destination[produced++] = (uint8)word;
            --remaining;
        }
        else
        {
            if (cursor >= source_capacity)
                game_failure("LZ distance", cursor);
            uint8 high = source[cursor++];
            distance = high & 127;
            if (high & 128)
            {
                if (cursor >= source_capacity)
                    game_failure("LZ long distance", cursor);
                distance = distance << 8 | source[cursor++];
            }
            amount = (word & 255) + 3;
            remaining -= (sint32)amount;
            if (remaining < 0)
                amount = (sint32)amount + remaining;
            ++distance;
            if (distance > produced)
                game_failure("LZ history", distance);
            for (i = 0; i < amount; ++i)
            {
                destination[produced] = destination[produced - distance];
                ++produced;
            }
        }
        bit = bit + 1 & 7;
    }
    return destination;
}

/* GTMAIN.EXE 80071844 */
uint8 *cd_file_load(const char *filename, uint8 *destination, uint32 capacity, uint32 requested_bytes, uint32 decoded_bytes)
{
    uint8 descriptor[24];
    uint32 file_size, sector;
    if (!destination)
        game_failure("file buffer", capacity);
    if (cd_file_query(filename, descriptor) == -1)
        return NULL;
    memcpy(&file_size, descriptor + 4, sizeof(file_size));
    if (!requested_bytes)
        requested_bytes = decoded_bytes ? decoded_bytes : file_size;
    if (file_size < requested_bytes)
        requested_bytes = file_size;
    sector = CdPosToInt((CdlLOC *)descriptor);
    if (decoded_bytes)
        cd_file_decode(destination, capacity, sector << 11, requested_bytes, decoded_bytes);
    else
        cd_file_read(destination, capacity, sector, requested_bytes);
    return race_file_error ? NULL : destination;
}

/* GTMAIN.EXE 80030DFC */
uint16 texture_clut(const TEXTURE_ENTRY *entry)
{
    return entry->clut;
}

/* GTMAIN.EXE 80030E1C */
uint16 race_texture_page(const TEXTURE_ENTRY *entry)
{
    return entry->page;
}

/* GTMAIN.EXE 80030E3C */
sint32 race_texture_x(const TEXTURE_ENTRY *entry)
{
    return entry->x;
}

/* GTMAIN.EXE 80030E60 */
sint32 race_texture_y(const TEXTURE_ENTRY *entry)
{
    return entry->y;
}

/* GTMAIN.EXE 80030DCC */
TEXTURE_SET texture_workspace_publish(uint32 count)
{
    uint32 bytes = texture_workspace_size(count);
    TEXTURE_SET textures = {bytes ? temp_acquire(bytes) : NULL, count};
    return textures;
}

/* GTMAIN.EXE 80030E84 */
const TEXTURE_ENTRY *texture_name_find(const TEXTURE_SET *textures, const char *name)
{
    for (uint32 i = 0; i < textures->count; ++i)
    {
        if (!strcmp(textures->entries[i].name, name))
            return &textures->entries[i];
    }
    return NULL;
}

static uint32 texture_block(TEXTURE_IMAGE image, uint32 offset, PSX_RECT *rectangle, uint32 upload)
{
    uint32 size;
    if (offset & 3 || offset > image.size || image.size - offset < 12)
        game_failure("texture block header", offset);
    uint8 *block = image.data + offset;
    memcpy(&size, block, 4);
    memcpy(rectangle, block + 4, 8);
    if (size < 12 || size > image.size - offset || rectangle->w <= 0 || rectangle->h <= 0 || rectangle->w * (uint32)rectangle->h * 2 > size - 12)
        game_failure("texture block extent", offset);
    if (upload)
    {
        LoadImagePSX(rectangle, (uint32 *)(block + 12));
        DrawSync(0);
    }
    return offset + size;
}

/* GTMAIN.EXE 80030F00 */
uint32 texture_palette_load(TEXTURE_ENTRY *entry, TEXTURE_IMAGE image, uint32 offset, uint32 flags)
{
    PSX_RECT rectangle;
    if (!(flags & 8))
    {
        entry->clut = 0;
        return offset;
    }
    uint32 next = texture_block(image, offset, &rectangle, (flags & 7) <= 1);
    entry->clut = (uint16)((uint16)rectangle.x >> 4 & 63 | (rectangle.y & 511u) << 6);
    return next;
}

/* GTMAIN.EXE 80030FFC */
void texture_pixels_load(TEXTURE_ENTRY *entry, TEXTURE_IMAGE image, uint32 offset, uint32 flags)
{
    PSX_RECT rectangle;
    uint32 mode = flags & 7;
    uint32 depth = mode == 1 ? 1 : mode == 2 ? 2 : 0;
    texture_block(image, offset, &rectangle, 1);
    uint32 x = (uint16)rectangle.x, y = (uint16)rectangle.y;
    entry->page = (uint16)(x >> 6 & 15 | y >> 4 & 16 | depth << 7);
    entry->x = (sint16)((x & 63) << (2 - depth));
    entry->y = rectangle.y;
}

/* GTMAIN.EXE 80031120 */
TEXTURE_SET texture_records_load(const char *path, const ARCHIVE_TABLE *table, uint32 index)
{
    uint32 count;
    TEXTURE_IMAGE image;
    image.size = archive_section(table, index).size;
    if (image.size < 4)
        game_failure("texture directory header", image.size);
    image.data = archive_read_section(path, table, index);
    memcpy(&count, image.data, 4);
    if (count > (image.size - 4) / 20)
        game_failure("texture directory extent", count);
    TEXTURE_SET textures = texture_workspace_publish(count);
    for (uint32 i = 0; i < count; ++i)
    {
        TEXTURE_ENTRY *entry = &textures.entries[i];
        const uint8 *record = image.data + 4 + 20 * i;
        uint32 offset, flags;
        memcpy(entry->name, record, 16);
        entry->name[16] = 0;
        memcpy(&offset, record + 16, 4);
        if (offset > image.size || image.size - offset < 8)
            game_failure("texture header", offset);
        memcpy(&flags, image.data + offset + 4, 4);
        uint32 pixels = texture_palette_load(entry, image, offset + 8, flags);
        texture_pixels_load(entry, image, pixels, flags);
    }
    free(image.data);
    return textures;
}

/* GTMAIN.EXE 80031E5C */
static uint32 race_sound_bank_load(ENGINE_BANK *bank, uint32 spu_base, const ARCHIVE_TABLE *table, uint32 section_index)
{
    const char *path = race_sound_path_get();
    ARCHIVE_SECTION section = archive_section(table, section_index);
    uint8 *image = archive_read_section(path, table, section_index);
    uint32 size = sound_engine_relocate(bank, image, section.size, spu_base);
    race_sound_sample_upload(spu_base, image + section.size - size, size);
    free(image);
    return size;
}

/* GTMAIN.EXE 80031F18 */
void race_sound_banks_update(void)
{
    uint32 selectors[4];
    uint32 count = 3, changed = 0, index;
    selectors[1] = race_roster.specs[0].exhaust_sound;
    selectors[0] = race_roster.specs[0].engine_sound;
    if (race_status.launch.run_mode == 2)
    {
        count = 4;
        selectors[2] = race_roster.specs[1].engine_sound;
        selectors[3] = race_roster.specs[1].exhaust_sound;
    }
    else
    {
        selectors[2] = 54;
        selectors[3] = 0xFFFFFFFF;
    }
    for (index = 0; index < 4; ++index)
    {
        if (index < count && race_resources.engine_selectors[index] != (sint32)selectors[index])
            changed = 1;
        race_resources.engine_selectors[index] = (sint16)selectors[index];
    }
    if (changed)
    {
        uint8 directory[4096];
        const char *path = race_sound_path_get();
        uint32 spu_base = 0x2C800;
        ARCHIVE_TABLE table = archive_open(path, directory, sizeof(directory));
        for (index = 0; index < count; ++index)
        {
            uint32 sample_size = race_sound_bank_load(&race_resources.engine_banks[index], spu_base, &table, selectors[index] + 3);
            spu_base += sample_size + 15 & ~15;
        }
    }
}

/* whole-file variant without a decoded size */
uint8 *sections_read_retry(const char *path, uint8 *destination, uint32 capacity)
{
    for (;;)
    {
        uint8 *result = cd_file_load(path, destination, capacity, 0, 0);
        if (result || race_file_error == 12)
            return result;
        cd_file_retry_hook();
    }
}

SYSTEM_CATALOG system_catalog;

const MODEL_INFO *catalog_model(uint32 index)
{
    if (index >= system_catalog.model_count)
        game_failure("model index", index);
    return &system_catalog.models[index];
}

const COURSE_INFO *catalog_course(uint32 index)
{
    if (index >= system_catalog.course_count)
        game_failure("course index", index);
    return &system_catalog.courses[index];
}

const MUSIC_INFO *catalog_music(uint32 index)
{
    if (index >= system_catalog.music_count)
        game_failure("music index", index);
    return &system_catalog.music[index];
}

const char *catalog_field(const char *source, sint32 index, char *destination, uint32 capacity)
{
    if (!source)
        return NULL;
    for (sint32 field = 0; field < index; ++field)
    {
        source = strchr(source, ',');
        if (!source)
            return NULL;
        ++source;
    }
    if (!*source)
        return NULL;
    size_t length = strcspn(source, ",");
    if (length >= capacity)
        game_failure("catalog field capacity", capacity);
    memcpy(destination, source, length);
    destination[length] = 0;
    return destination;
}

const char *catalog_setting(const char *name, uint32 length)
{
    const char *entry = system_catalog.settings;
    while (*entry)
    {
        size_t bytes = strlen(entry);
        if (bytes > length && entry[length] == '=' && !memcmp(entry, name, length))
            return entry;
        entry += bytes + 1;
    }
    return NULL;
}

typedef struct
{
    const uint8 *bytes;
    uint32 offset, size;
} CATALOG_READER;

static const uint8 *catalog_take(CATALOG_READER *reader, uint32 bytes)
{
    if (reader->offset > reader->size || bytes > reader->size - reader->offset)
        game_failure("SYSTEM.DAT section", reader->offset);
    const uint8 *start = reader->bytes + reader->offset;
    reader->offset += bytes;
    return start;
}

static void catalog_string(CATALOG_READER *reader, char *text, uint32 capacity)
{
    uint32 size = *catalog_take(reader, 1);
    const uint8 *data = catalog_take(reader, size);
    if (!size || size > capacity || data[size - 1])
        game_failure("SYSTEM.DAT text", reader->offset);
    memcpy(text, data, size);
}

static void catalog_align(CATALOG_READER *reader)
{
    reader->offset = reader->offset + 3 & ~3;
}

static void catalog_extent(CATALOG_READER *reader, STREAM_EXTENT *extent)
{
    memcpy(&extent->sector, catalog_take(reader, 4), 4);
    memcpy(&extent->sectors, catalog_take(reader, 4), 4);
}

static void catalog_parse(const uint8 *data, uint32 size)
{
    CATALOG_READER reader = {data, 72, size};
    SYSTEM_CATALOG *catalog = &system_catalog;
    uint16 counts[5];
    uint32 i;
    if (size < 72 || memcmp(data, "@(#)GTENV", 9))
        game_failure("SYSTEM.DAT header", size);
    memcpy(counts, data + 12, sizeof(counts));
    if (counts[0] != 63 || counts[1] != 344 || counts[2] != 40 || counts[3] != 26 || counts[4] != 11)
        game_failure("SYSTEM.DAT inventory", size);
    catalog->course_count = counts[0];
    catalog->model_count = counts[1];
    catalog->music_count = counts[3];
    catalog->video_count = counts[4];
    for (i = 0; i < catalog->course_count; ++i)
    {
        COURSE_INFO *course = &catalog->courses[i];
        catalog_string(&reader, course->code, sizeof(course->code));
    }
    catalog_align(&reader);
    for (i = 0; i < catalog->course_count; ++i)
    {
        COURSE_LIGHTING *lighting = &catalog->courses[i].lighting;
        const uint8 *record = catalog_take(&reader, 16);
        lighting->camera_flags = record[0];
        lighting->depth_start = record[1];
        lighting->depth_end = record[2];
        lighting->depth_strength = record[3];
        for (uint32 j = 0; j < 3; ++j)
        {
            const uint8 *rgb = record + 4 + j * 4;
            lighting->tints[j] = (COURSE_TINT){rgb[0], rgb[1], rgb[2], rgb[3]};
        }
    }
    for (i = 0; i < catalog->course_count; ++i)
    {
        COURSE_INFO *course = &catalog->courses[i];
        catalog_string(&reader, course->title, sizeof(course->title));
    }
    catalog_align(&reader);
    catalog_take(&reader, 32);
    for (i = 0; i < catalog->model_count; ++i)
    {
        char *code = catalog->models[i].code;
        memcpy(code, catalog_take(&reader, 6), 6);
        if (code[5])
            game_failure("model code", i);
    }
    catalog_align(&reader);
    for (i = 0; i < catalog->model_count; ++i)
    {
        MODEL_COLORS *colors = &catalog->models[i].colors;
        colors->count = *catalog_take(&reader, 1);
        if (colors->count > 16)
            game_failure("model colors", i);
        for (uint32 j = 0; j < colors->count; ++j)
        {
            const uint8 *pair = catalog_take(&reader, 2);
            colors->entries[j] = (MODEL_COLOR){pair[0], (sint8)pair[1]};
        }
    }
    catalog_align(&reader);
    for (i = 0; i < catalog->model_count; ++i)
    {
        MODEL_INFO *model = &catalog->models[i];
        catalog_string(&reader, model->title, sizeof(model->title));
    }
    catalog_align(&reader);
    catalog_take(&reader, counts[2] * 2);
    catalog_align(&reader);
    for (i = 0; i < catalog->music_count; ++i)
    {
        MUSIC_INFO *music = &catalog->music[i];
        catalog_string(&reader, music->code, sizeof(music->code));
    }
    catalog_align(&reader);
    for (i = 0; i < catalog->music_count; ++i)
    {
        catalog_extent(&reader, &catalog->music[i].extent);
    }
    for (i = 0; i < catalog->music_count; ++i)
    {
        MUSIC_INFO *music = &catalog->music[i];
        catalog_string(&reader, music->title, sizeof(music->title));
    }
    catalog_align(&reader);
    for (i = 0; i < catalog->video_count; ++i)
    {
        catalog_extent(&reader, &catalog->videos[i]);
    }
    uint32 remaining = size - reader.offset;
    if (remaining < 2 || remaining > sizeof(catalog->settings) || data[size - 1] || data[size - 2])
        game_failure("SYSTEM.DAT settings", remaining);
    memcpy(catalog->settings, catalog_take(&reader, remaining), remaining);
}

uint32 system_catalog_load(void)
{
    uint8 *input = temp_acquire(16384);
    size_t size = 0;
    if (!xport_file_read("DATA/SYSTEM.DAT", input, 16384, &size))
        game_failure("SYSTEM.DAT load", 0);
    catalog_parse(input, (uint32)size);
    temp_release(input);
    return 1;
}

/* GTMAIN.EXE 80069FF0 */
uint32 resource_sections_load(void)
{
    FUNCTION_MARKER(0x80069FF0, "GTMAIN.EXE");
    system_catalog_load();
    race_file_error = 0;
    return 1;
}

/* GTMAIN.EXE 8006C1CC */
const char *resource_name_get(uint32 index)
{
    return catalog_model(index)->title;
}

/* GTMAIN.EXE 8006C338 */
const MODEL_COLORS *resource_pairs(uint32 index)
{
    return &catalog_model(index)->colors;
}

/* GTMAIN.EXE 8006C2EC */
uint32 resource_pairs_count_get(uint32 index)
{
    return resource_pairs(index)->count;
}

/* GTMAIN.EXE 8006C1F8 */
const uint8 *resource_records_end(const uint8 *base, uint32 count, const uint8 *end)
{
    if (base > end || end - base < 2)
        game_failure("part label header", count);
    uint16 available;
    memcpy(&available, base, 2);
    if (count > available)
        game_failure("part label count", count);
    base += 2;
    for (uint32 i = 0; i < count; ++i)
    {
        if (base == end || end - base < base[0] + 2 || base[base[0] + 1])
            game_failure("part label span", i);
        base += base[0] + 2;
    }
    return base;
}

/* GTMAIN.EXE 8006C230 */
void resource_records_relocate(PART_SECTION *section)
{
    const uint8 *base = section->records + section->stride * section->count;
    const uint8 *end = section->end;
    if (end - base < 4)
        game_failure("part labels", section->count);
    memcpy(&section->label_count, base, 4);
    uint32 count = section->label_count;
    if (count > 16 || (size_t)(end - base) < 4 + 4 * count)
        game_failure("part label groups", count);
    const uint8 *cursor = base + 4 + 4 * count;
    for (uint32 i = 0; i < count; ++i)
    {
        uint16 entries;
        if (end - cursor < 2)
            game_failure("part label group", i);
        section->labels[i] = cursor;
        memcpy(&entries, cursor, 2);
        cursor = resource_records_end(cursor, entries, end);
        if ((cursor - base) & 1)
        {
            if (cursor == end)
                game_failure("part label padding", i);
            ++cursor;
        }
    }
}

/* GTMAIN.EXE 80072284 */
void resource_section_relocate(PART_SECTION *section, const uint8 *data, uint32 bytes)
{
    if (bytes < 24)
        game_failure("part section size", bytes);
    memcpy(&section->count, data + 14, 2);
    memcpy(&section->stride, data + 20, 4);
    if (!section->stride || section->count > (bytes - 24) / section->stride)
        game_failure("part section bounds", bytes);
    section->records = data + 24;
    section->end = data + bytes;
    resource_records_relocate(section);
}

/* GTMAIN.EXE 80070598 */
/* SCUS_941.94 80010F6C */
uint8 *texture_decode(uint8 *destination, uint32 capacity, const PACKED_TEXTURE *texture)
{
    return lz_decode(destination, capacity, (const uint8 *)texture->data, texture->packed, texture->decoded);
}

/* GTOS.EXE 80030374 */
/* GTMAIN.EXE 80070500 */
/* SCUS_941.94 80011B50 */
uint32 tim_block_upload(const uint8 *block, uint32 capacity, sint32 xy, sint32 wh)
{
    uint32 packed_xy = xy, packed_wh = wh, high, low;
    PSX_RECT rectangle;
    if (!block || capacity < 12)
        game_failure("Native TIM block header extent", 0x80070500);
    if (xy == -1)
    {
        high = (*(uint16 *)memcpy(&(uint16){0}, (block + 6), sizeof(uint16)));
        low = (*(uint16 *)memcpy(&(uint16){0}, (block + 4), sizeof(uint16)));
        packed_xy = low | high << 16;
    }
    if (wh == -1)
    {
        high = (*(uint16 *)memcpy(&(uint16){0}, (block + 10), sizeof(uint16)));
        low = (*(uint16 *)memcpy(&(uint16){0}, (block + 8), sizeof(uint16)));
        packed_wh = low | high << 16;
    }
    rectangle.x = (sint16)packed_xy;
    rectangle.y = (sint16)(packed_xy >> 16);
    rectangle.w = (sint16)packed_wh;
    rectangle.h = (sint16)(packed_wh >> 16);
    if (rectangle.w < 0 || rectangle.h < 0)
        game_failure("Native TIM negative transfer extent", 0x80070500);
    if (rectangle.w * (uint32)rectangle.h * 2 > capacity - 12)
        game_failure("Native TIM pixel extent", 0x80070500);
    DrawSync(0);
    LoadImagePSX(&rectangle, (uint32 *)(block + 12));
    DrawSync(0);
    return packed_xy;
}

/* GTOS.EXE 8002B9BC */
/* GTMAIN.EXE 800705F4 */
/* SCUS_941.94 80010FC8 */
uint32 tim_upload(const uint8 *image, uint32 capacity, sint32 first_xy, sint32 first_wh, sint32 second_xy, sint32 second_wh, uint32 reverse_order)
{
    uint32 offset;
    const uint8 *block;
    if (!image || capacity < 12)
        game_failure("Native TIM image header extent", 0x800705F4);
    block = image + 8;
    if (!((*(uint32 *)memcpy(&(uint32){0}, (image + 4), sizeof(uint32))) & 8))
        return tim_block_upload(block, capacity - 8, second_xy, -1);
    offset = 8 + (*(uint32 *)memcpy(&(uint32){0}, block, sizeof(uint32)));
    if (offset < 8 || offset > capacity)
        game_failure("Native TIM second block extent", 0x800705F4);
    if (reverse_order)
    {
        tim_block_upload(image + offset, capacity - offset, second_xy, second_wh);
        return tim_block_upload(block, capacity - 8, first_xy, first_wh);
    }
    tim_block_upload(block, capacity - 8, first_xy, first_wh);
    return tim_block_upload(image + offset, capacity - offset, second_xy, second_wh);
}

/* GTMAIN.EXE 80070024 */
sint32 stream_entry_find(uint32 index)
{
    return stream_name_find(catalog_music(index)->code);
}

/* GTMAIN.EXE 80070190 */
sint32 stream_mode_set(uint8 mode)
{
    uint32 changed = (race_stream.cache ^ mode) & 128;
    race_stream.cache = mode;
    if (changed)
    {
        CdControl(14, &race_stream.cache, NULL);
        VSync(0);
        return VSync(3);
    }
    return 0;
}

/* GTMAIN.EXE 80070054 */
sint32 stream_entry_prepare(uint32 entry, uint32 parameter)
{
    uint32 first, bytes, end;
    stream_mode_set(0);
    const STREAM_EXTENT *record = &catalog_music(entry)->extent;
    first = record->sector;
    bytes = record->sectors << 11;
    first += race_stream.music_sector;
    race_stream.track_sector = first;
    end = cd_sector_end(first, bytes);
    cd_mode(0);
    cd_filter(1, (uint8)(entry & 3));
    cd_parameter((uint16)parameter);
    cd_buffers(first, end, 3);
    race_stream.current = first;
    return 1;
}

/* GTMAIN.EXE 80070118 */
sint32 stream_begin_if_loaded(void)
{
    return race_stream.track_sector ? stream_begin() : 0;
}

/* GTMAIN.EXE 80070144 */
uint32 stream_playlist_next(PLAYLIST *playlist)
{
    uint32 index = playlist->index + 1;
    if (playlist->count > sizeof(playlist->tracks))
        game_failure("playlist count", playlist->count);
    if (index == playlist->count)
    {
        race_playlist_shuffle(playlist->tracks, index);
        index = 0;
    }
    if (index >= sizeof(playlist->tracks))
        game_failure("playlist index", index);
    playlist->index = (uint8)index;
    return playlist->tracks[index];
}

/* GTMAIN.EXE 800701E4 */
sint32 cd_stop_wait(uint32 wait, sint32 (*request)(void), sint32 (*query)(uint32 stop))
{
    sint32 result = request();
    if (wait)
    {
        do
        {
            /* service callbacks while the translated caller waits */
            psx_native_poll_events();
            result = query(0u);
        } while (result);
    }
    return result;
}

/* GTMAIN.EXE 800701E4 */
sint32 stream_stop_wait(uint32 wait)
{
    FUNCTION_MARKER(0x800701E4, "GTMAIN.EXE");
    return cd_stop_wait(wait, cd_stop, cd_stop_update);
}

/* GTMAIN.EXE 80070220 */
sint32 stream_stop_async(void)
{
    return cd_stop_update(1);
}

/* GTMAIN.EXE 8006FF54 */
sint32 race_stream_pause_state(void)
{
    FUNCTION_MARKER(0x8006FF54, "GTMAIN.EXE");
    return stream_request_pause(&race_stream_request_profile);
}

/* GTMAIN.EXE 8006FFF8 */
sint32 stream_pause_if_loaded(void)
{
    return race_stream.track_sector ? race_stream_pause_state() : 0;
}

uint32 stream_request_pause(const GT_STREAM_REQUEST_PROFILE *profile)
{
    uint32 state, request;
    uint32 pending = profile->pending();
    if (pending)
        return pending;
    EnterCriticalSectionPSX();
    state = profile->stream->state;
    if (stream_state_active(state))
    {
        if (!state)
        {
            profile->install();
            profile->filter();
            request = 0;
        }
        else if (state >= 15 && state < 17)
            request = 0;
        else
        {
            profile->stop(1);
            request = 1;
        }
        profile->stream->request = (uint8)request;
    }
    ExitCriticalSection();
    return 0;
}
