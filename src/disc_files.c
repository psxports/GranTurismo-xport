#include <stdlib.h>
#include <string.h>

#include "disc_files.h"
#include "psx.h"
#include "psx_spu.h"
#include "cd.h"
#include "archive.h"
#include "game_state.h"
#include "game_services.h"

uint32 race_file_error, arcade_file_error, ending_file_error, menu_file_error;

/* immutable USA v1.0 directory metadata; data comes from extracted files */
static const DISC_FILE disc_files[] = {
    {"DATA/ARCADE.DAT",   21331,  241272,    {0x41, 0x52, 0x43, 0x41, 0x44, 0x45, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x0B}, 13},
    {"DATA/ARCADE2.DAT",  21449,  197658,    {0x41, 0x52, 0x43, 0x41, 0x44, 0x45, 0x32, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x0B}, 16},
    {"DATA/BG.DAT",       21072,  204800,    {0x42, 0x47, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x03, 0xE8, 0x09, 0x11, 0x58}, 9 },
    {"DATA/CAR.DAT",      854,    16379904,  {0x43, 0x41, 0x52, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x0B, 0xD1, 0x09, 0x11, 0x58}, 16},
    {"DATA/CARCADE.DAT",  8852,   919552,    {0x43, 0x41, 0x52, 0x43, 0x41, 0x44, 0x45, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x0B}, 16},
    {"DATA/CARINF.DAT",   9301,   135319,    {0x43, 0x41, 0x52, 0x49, 0x4E, 0x46, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x0B}, 13},
    {"DATA/COURSE.DAT",   9368,   23969792,  {0x43, 0x4F, 0x55, 0x52, 0x53, 0x45, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x03}, 13},
    {"DATA/GAMEFONT.DAT", 616,    23077,     {0x47, 0x41, 0x4D, 0x45, 0x46, 0x4F, 0x4E, 0x54, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F}, 15},
    {"DATA/GAMEMENU.DAT", 21172,  281247,    {0x47, 0x41, 0x4D, 0x45, 0x4D, 0x45, 0x4E, 0x55, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F}, 15},
    {"DATA/MEASURE.QA",   281277, 27648000,  {0x4D, 0x45, 0x41, 0x53, 0x55, 0x52, 0x45, 0x2E, 0x51, 0x41, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x0B}, 13},
    {"DATA/MENU_IMG.ARC", 21546,  121237504, {0x4D, 0x45, 0x4E, 0x55, 0x5F, 0x49, 0x4D, 0x47, 0x2E, 0x41, 0x52, 0x43, 0x3B, 0x31, 0x00, 0x0F}, 15},
    {"DATA/MENU_RAW.ARC", 80744,  294076,    {0x4D, 0x45, 0x4E, 0x55, 0x5F, 0x52, 0x41, 0x57, 0x2E, 0x41, 0x52, 0x43, 0x3B, 0x31, 0x00, 0x0F}, 15},
    {"DATA/MESSAGES.DAT", 628,    135168,    {0x4D, 0x45, 0x53, 0x53, 0x41, 0x47, 0x45, 0x53, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F}, 15},
    {"DATA/MUSIC.DAT",    87444,  160251904, {0x4D, 0x55, 0x53, 0x49, 0x43, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x0B, 0xD1, 0x39}, 16},
    {"DATA/PITMENU.DAT",  21310,  42165,     {0x50, 0x49, 0x54, 0x4D, 0x45, 0x4E, 0x55, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x03}, 16},
    {"DATA/REPLAY.DAT",   548,    122880,    {0x52, 0x45, 0x50, 0x4C, 0x41, 0x59, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x0B}, 13},
    {"DATA/SOUND.DAT",    80888,  13426688,  {0x53, 0x4F, 0x55, 0x4E, 0x44, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x0B, 0xD1, 0x08}, 16},
    {"DATA/STREAM.DAT",   165692, 236718080, {0x53, 0x54, 0x52, 0x45, 0x41, 0x4D, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x03}, 13},
    {"DATA/SYSTEM.CNF",   23,     68,        {0x53, 0x59, 0x53, 0x54, 0x45, 0x4D, 0x2E, 0x43, 0x4E, 0x46, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x0B}, 13},
    {"DATA/SYSTEM.DAT",   608,    14768,     {0x53, 0x59, 0x53, 0x54, 0x45, 0x4D, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x00, 0x0F, 0xA0, 0x0B}, 13},
    {"DATA/TITLE.DAT",    694,    326984,    {0x54, 0x49, 0x54, 0x4C, 0x45, 0x2E, 0x44, 0x41, 0x54, 0x3B, 0x31, 0x0F, 0xA0, 0x0B, 0xD1, 0x08}, 16},
};

/* one extracted-file source for the shared CD owner */
static struct
{
    const DISC_FILE *file;
    FILE *stream;
    uint32 raw;
} disc_source;

static void disc_close(void *context)
{
    if (disc_source.stream)
    {
        fclose(disc_source.stream);
    }
    memset(&disc_source, 0, sizeof(disc_source));
}

static sint32 disc_sector_read(void *context, uint32 sector, uint8 buffer[2352], uint32 *sector_bytes)
{
    const DISC_FILE *file = disc_find_sector(sector);
    uint32 offset, bytes;
    size_t size;
    if (!file)
    {
        return 0;
    }
    if (disc_source.file != file)
    {
        disc_close(context);
        if (!xport_file_size(file->path, &size) || size != file->bytes && size != 44 + (size_t)((file->bytes + 2047) / 2048) * 2352)
            return 0;
        disc_source.stream = xport_fopen(file->path, "rb");
        if (!disc_source.stream)
        {
            return 0;
        }
        disc_source.file = file;
        disc_source.raw = size != file->bytes;
        if (disc_source.raw)
        {
            uint8 header[12];
            if (xport_fread(header, 1, sizeof(header), disc_source.stream) != sizeof(header) || memcmp(header, "RIFF", 4) || memcmp(header + 8, "CDXA", 4))
            {
                disc_close(context);
                return 0;
            }
        }
    }
    offset = sector - file->sector;
    if (disc_source.raw)
    {
        if (fseek(disc_source.stream, 44 + offset * 2352, SEEK_SET))
        {
            return 0;
        }
        *sector_bytes = 2352;
        return xport_fread(buffer, 1, 2352, disc_source.stream) == 2352;
    }
    offset *= 2048;
    bytes = file->bytes - offset;
    if (bytes > 2048)
    {
        bytes = 2048;
    }
    memset(buffer, 0, 2352);
    if (fseek(disc_source.stream, offset, SEEK_SET))
    {
        return 0;
    }
    *sector_bytes = 2048;
    return xport_fread(buffer + 24, 1, bytes, disc_source.stream) == bytes;
}

static CdlFILE *disc_search(void *context, CdlFILE *result, const char *path)
{
    const DISC_FILE *file = disc_find_path(path);
    if (!file || !result)
    {
        return NULL;
    }
    memset(result, 0, sizeof(*result));
    CdIntToPos(file->sector, &result->pos);
    result->size = file->bytes;
    memcpy(result->name, file->descriptor_name, sizeof(result->name));
    return result;
}

void disc_mount(void)
{
    XPORT_CD_SOURCE source = {0};
    source.sectors = 294927;
    source.read_sector = disc_sector_read;
    source.search_file = disc_search;
    source.close = disc_close;
    if (!xport_cd_mount_source(&source))
    {
        game_failure("extracted DATA CD source", 0x800830F8);
    }
    disc_toc_bind();
}

const DISC_FILE *disc_find_path(const char *path)
{
    uint32 index;
    if (!path)
    {
        return NULL;
    }
    while (*path == '/' || *path == '\\')
    {
        ++path;
    }
    for (index = 0; index < sizeof(disc_files) / sizeof(disc_files[0]); ++index)
    {
        const char *original = disc_files[index].path + 5;
        uint32 character = 0;
        for (;;)
        {
            uint8 value = path[character];
            if (value >= 'a' && value <= 'z')
            {
                value -= 'a' - 'A';
            }
            if (!original[character])
            {
                if (!value || value == ';')
                {
                    return disc_files + index;
                }
                break;
            }
            if (value != (uint8)original[character])
            {
                break;
            }
            ++character;
        }
    }
    return NULL;
}

const DISC_FILE *disc_find_sector(uint32 sector)
{
    uint32 index;
    for (index = 0; index < sizeof(disc_files) / sizeof(disc_files[0]); ++index)
    {
        const DISC_FILE *file = disc_files + index;
        if (sector >= file->sector && sector - file->sector < (file->bytes + 2047) / 2048)
        {
            return file;
        }
    }
    return NULL;
}

FILE *disc_open(const DISC_FILE *file, uint32 offset, uint32 *error)
{
    size_t bytes;
    FILE *stream;
    if (!xport_file_size(file->path, &bytes))
    {
        *error = 2;
        return NULL;
    }
    /* reject raw-sector assets at this cooked-archive boundary */
    if (bytes != file->bytes || offset > file->bytes || offset > 0x7FFFFFFF)
    {
        *error = 5;
        return NULL;
    }
    stream = xport_fopen(file->path, "rb");
    if (!stream)
    {
        *error = 5;
        return NULL;
    }
    if (fseek(stream, (long)offset, SEEK_SET))
    {
        fclose(stream);
        *error = 5;
        return NULL;
    }
    return stream;
}

uint8 *disc_read_packed(FILE *stream, uint32 packed_bytes, uint32 decoded_bytes, uint32 *input_capacity, uint32 *error)
{
    uint8 *input;
    if (packed_bytes > 0xFFFFFFF7 || !packed_bytes && decoded_bytes)
    {
        *error = 5;
        return NULL;
    }
    *input_capacity = packed_bytes + 7 & ~3;
    input = malloc(*input_capacity);
    if (!input)
    {
        *error = 12;
        return NULL;
    }
    /* alignment lookahead is separate from the exact file read */
    memset(input, 0, *input_capacity);
    if (xport_fread(input, 1, packed_bytes, stream) != packed_bytes)
    {
        free(input);
        *error = 5;
        return NULL;
    }
    return input;
}

static uint32 cd_path_resolve(uint8 output[128], const char *source, uint32 *error)
{
    uint32 length = 1, seen = 0;
    sint32 character;
    if (!source)
        return 0;
    output[0] = '/';
    *error = 0;
    character = (sint8)*source;
    while (character)
    {
        if (race_path_separator((sint8)character))
        {
            if (!seen)
            {
                output[0] = 47;
                length = 1;
            }
            ++source;
        }
        else if (character == 46)
        {
            sint32 next = (sint8)source[1];
            if (!next)
                ++source;
            else if (race_path_separator((sint8)next))
                source += 2;
            else if (next == 46)
            {
                if (!race_path_separator((sint8)source[2]))
                    break;
                while ((sint32)length >= 2)
                {
                    --length;
                    if (race_path_separator(output[length - 1]))
                        break;
                }
                source += 3;
            }
            else
                goto CopyPart;
        }
        else
        {
        CopyPart:
            for (;;)
            {
                character = (sint8)*source;
                if (!character)
                    break;
                if ((sint32)length >= 124)
                {
                    *error = 78;
                    return 0;
                }
                ++source;
                if (character == 92)
                    character = 47;
                output[length++] = (uint8)character;
                if (character == 47)
                    break;
            }
        }
        character = (sint8)*source;
        seen = 1;
    }
    output[length] = 0;
    *error = 0;
    return 1;
}

static const DISC_FILE *file_lookup(const char *filename, uint32 *error)
{
    const DISC_FILE *file;
    uint8 path[128];
    size_t actual_size;
    *error = 5;
    if (!cd_path_resolve(path, filename, error))
    {
        if (*error == 34)
        {
            *error = 5;
        }
        return NULL;
    }
    file = disc_find_path((const char *)path);
    if (!file || !xport_file_size(file->path, &actual_size))
    {
        *error = 2;
        return NULL;
    }
    return file;
}

static sint32 disc_file_query(const char *filename, uint8 descriptor[24], uint32 *error)
{
    const DISC_FILE *file = file_lookup(filename, error);
    if (!file)
        return -1;
    CdlLOC location;
    CdIntToPos(file->sector, &location);
    descriptor[0] = location.minute;
    descriptor[1] = location.second;
    descriptor[2] = location.sector;
    /* preserve byte 3 and the unused name tail */
    memcpy(descriptor + 4, &file->bytes, 4);
    memcpy(descriptor + 8, file->descriptor_name, file->descriptor_name_copy);
    *error = 0;
    return 0;
}

sint32 cd_file_query(const char *filename, uint8 descriptor[24])
{
    if (!descriptor)
        game_failure("Native file query descriptor", 0x8007196C);
    return disc_file_query(filename, descriptor, &race_file_error);
}

/* native GTEND file boundary with image-specific working directory and errno */
sint32 ending_file_query(const char *filename, uint8 descriptor[24])
{
    return disc_file_query(filename, descriptor, &ending_file_error);
}

/* native GTOS file boundary with image-specific working directory and errno */
sint32 arcade_file_query(const char *filename, uint8 descriptor[24])
{
    return disc_file_query(filename, descriptor, &arcade_file_error);
}

/* native DATA read boundary; keep the caller's bounded native destination */
static sint32 file_read(uint8 *destination, uint32 capacity, uint32 sector, uint32 bytes, uint32 *error, uint32 fault_address)
{
    const DISC_FILE *file;
    FILE *stream;
    uint32 offset;
    sint32 ok;
    if (bytes > capacity || !destination && bytes)
    {
        game_failure("Native file read destination bound", fault_address);
    }
    *error = 5;
    file = disc_find_sector(sector);
    if (!file)
    {
        return -1;
    }
    offset = (sector - file->sector) * 2048;
    if (offset > file->bytes || bytes > file->bytes - offset)
    {
        return -1;
    }
    stream = disc_open(file, offset, error);
    if (!stream)
    {
        *error = 5;
        return -1;
    }
    ok = !bytes || xport_fread(destination, 1, bytes, stream) == bytes;
    fclose(stream);
    *error = ok ? 0 : 5;
    return ok ? 0 : -1;
}

/* reuse the reviewed LZ algorithm after the exact extracted-file input read */
static sint32 file_decode(uint8 *destination, uint32 capacity, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes, uint32 *error, uint8 *complete, uint32 fault_address)
{
    const DISC_FILE *file;
    FILE *stream = NULL;
    uint8 *input = NULL;
    uint32 offset, input_capacity;
    sint32 result = -1;
    if (output_bytes > capacity || !destination && output_bytes || output_bytes > 0x7FFFFFFF)
    {
        game_failure("Native file decode destination bound", fault_address);
    }
    *error = 5;
    if (!output_bytes)
    {
        result = 0;
        goto finish;
    }
    file = disc_find_sector(byte_offset >> 11);
    if (!file)
    {
        goto finish;
    }
    offset = byte_offset - file->sector * 2048;
    if (offset > file->bytes || compressed_bytes > file->bytes - offset)
    {
        goto finish;
    }
    stream = disc_open(file, offset, error);
    if (!stream)
    {
        *error = 5;
        goto finish;
    }
    input = disc_read_packed(stream, compressed_bytes, output_bytes, &input_capacity, error);
    if (!input)
    {
        goto finish;
    }
    lz_decode(destination, capacity, input, input_capacity, output_bytes);
    result = 0;
finish:
    free(input);
    if (stream)
    {
        fclose(stream);
    }
    if (!result)
    {
        *error = 0;
    }
    *complete = 1;
    return result;
}

/* retain the existing GTMAIN native buffer and capacity ABI */
sint32 cd_file_read(uint8 *destination, uint32 capacity, uint32 sector, uint32 bytes)
{
    return file_read(destination, capacity, sector, bytes, &race_file_error, 0x80071AE0);
}

sint32 cd_file_decode(uint8 *destination, uint32 capacity, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes)
{
    return file_decode(destination, capacity, byte_offset, compressed_bytes, output_bytes, &race_file_error, &race_stream.complete, 0x80071CA4);
}

/* native model cancellation; synchronous DATA reads leave no pending CD transfer */
void arcade_load_cancel(void)
{
    arcade_selection.busy = 0;
}

/* reuse the GTOS path and errno contract for native sector metadata */
sint32 file_location(const char *filename, uint32 *sector)
{
    const DISC_FILE *file;
    if (!sector)
    {
        game_failure("GTOS native file location output", 0x80029D78);
    }
    file = file_lookup(filename, &arcade_file_error);
    if (!file)
    {
        return -1;
    }
    *sector = file->sector;
    arcade_file_error = 0;
    return 0;
}

/* preserve the out-of-memory return and fail on a persistent file error */

/* music location uses mounted DATA metadata instead of drive retries */
uint32 ending_music_location(void)
{
    const DISC_FILE *file;
    const char *path;
    ending_cd_mix_enable(1);
    if (!music_enabled())
    {
        return 0;
    }
    path = music_path_get();
    if (!path)
    {
        ending_file_error = 2;
        game_failure("GTEND configured music path", 0x80011D00);
    }
    file = file_lookup(path, &ending_file_error);
    if (!file)
    {
        game_failure("GTEND required music DATA file", 0x80011D00);
    }
    ending_file_error = 0;
    ending_stream.music_sector = file->sector;
    return file->sector;
}

static const DISC_FILE *arcade_archive_find(const char *name, uint32 sector)
{
    const DISC_FILE *file;
    if (name)
    {
        return file_lookup(name, &arcade_file_error);
    }
    file = disc_find_sector(sector);
    if (!file)
    {
        arcade_file_error = 2;
    }
    return file;
}

static sint32 arcade_archive_decode(FILE *stream, uint8 *output, uint32 packed_bytes, uint32 decoded_bytes)
{
    sint32 result;
    if (!decoded_bytes)
    {
        arcade_stream.complete = (uint8)1;
        return 1;
    }
    result = archive_decode(stream, output, packed_bytes, decoded_bytes, &arcade_file_error, &arcade_stream.complete);
    if (!result && arcade_file_error == 12)
    {
        arcade_stream.complete = (uint8)1;
    }
    return result;
}

static void arcade_archive_retry(uint32 owner)
{
    game_failure("Required GTOS DATA archive", owner);
}

static const ARCHIVE_PROFILE arcade_archive_profile = {&arcade_file_error, arcade_archive_find, arcade_archive_decode, arcade_archive_retry};

ARCHIVE_TABLE arcade_archive_open(const char *name, uint8 *buffer, uint32 capacity)
{
    return archive_table_read(name, buffer, capacity, &arcade_archive_profile, 0x8002B720);
}

void arcade_archive_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity)
{
    archive_section_read(name, table, index, output, capacity, &arcade_archive_profile, 0x8002B85C);
}
