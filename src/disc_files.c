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

/* expected sizes of extracted USA v1.0 resources */
static const DISC_FILE disc_files[] = {
    {"DATA/ARCADE.DAT",   241272   },
    {"DATA/ARCADE2.DAT",  197658   },
    {"DATA/BG.DAT",       204800   },
    {"DATA/CAR.DAT",      16379904 },
    {"DATA/CARCADE.DAT",  919552   },
    {"DATA/CARINF.DAT",   135319   },
    {"DATA/COURSE.DAT",   23969792 },
    {"DATA/GAMEFONT.DAT", 23077    },
    {"DATA/GAMEMENU.DAT", 281247   },
    {"DATA/MEASURE.QA",   27648000 },
    {"DATA/MENU_IMG.ARC", 121237504},
    {"DATA/MENU_RAW.ARC", 294076   },
    {"DATA/MESSAGES.DAT", 135168   },
    {"DATA/MUSIC.DAT",    160251904},
    {"DATA/PITMENU.DAT",  42165    },
    {"DATA/REPLAY.DAT",   122880   },
    {"DATA/SOUND.DAT",    13426688 },
    {"DATA/STREAM.DAT",   236718080},
    {"DATA/SYSTEM.CNF",   68       },
    {"DATA/SYSTEM.DAT",   14768    },
    {"DATA/TITLE.DAT",    326984   },
};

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

static uint32 data_path_resolve(uint8 output[128], const char *source, uint32 *error)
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

const DISC_FILE *data_lookup(const char *filename, uint32 *error)
{
    const DISC_FILE *file;
    uint8 path[128];
    size_t actual_size;
    *error = 5;
    if (!data_path_resolve(path, filename, error))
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

/* native model cancellation; synchronous DATA reads leave no pending CD transfer */
void arcade_load_cancel(void)
{
    arcade_selection.busy = 0;
}

ARCHIVE_TABLE arcade_archive_open(const char *name, uint8 *buffer, uint32 capacity)
{
    return archive_table_read(data_lookup(name, &arcade_file_error), buffer, capacity, &arcade_file_error, 1);
}

void arcade_archive_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity)
{
    archive_section_read(name ? data_lookup(name, &arcade_file_error) : table->file, table, index, output, capacity, &arcade_file_error);
}
