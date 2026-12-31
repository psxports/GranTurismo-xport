#include "game_native_assets.h"
#include "psx.h"
#include "psx_spu.h"
#include "batch.h"
#include <stdlib.h>
#include <string.h>

/* immutable USA v1.0 directory metadata; data comes from extracted files */
static const GT_NATIVE_DISC_FILE gt_native_disc_files[] = {
    {"DATA/ARCADE.DAT",   21331u,  241272u,    {0x41u, 0x52u, 0x43u, 0x41u, 0x44u, 0x45u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/ARCADE2.DAT",  21449u,  197658u,    {0x41u, 0x52u, 0x43u, 0x41u, 0x44u, 0x45u, 0x32u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu}, 16u},
    {"DATA/BG.DAT",       21072u,  204800u,    {0x42u, 0x47u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x03u, 0xE8u, 0x09u, 0x11u, 0x58u}, 9u },
    {"DATA/CAR.DAT",      854u,    16379904u,  {0x43u, 0x41u, 0x52u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu, 0xD1u, 0x09u, 0x11u, 0x58u}, 16u},
    {"DATA/CARCADE.DAT",  8852u,   919552u,    {0x43u, 0x41u, 0x52u, 0x43u, 0x41u, 0x44u, 0x45u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu}, 16u},
    {"DATA/CARINF.DAT",   9301u,   135319u,    {0x43u, 0x41u, 0x52u, 0x49u, 0x4Eu, 0x46u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/COURSE.DAT",   9368u,   23969792u,  {0x43u, 0x4Fu, 0x55u, 0x52u, 0x53u, 0x45u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x03u}, 13u},
    {"DATA/GAMEFONT.DAT", 616u,    23077u,     {0x47u, 0x41u, 0x4Du, 0x45u, 0x46u, 0x4Fu, 0x4Eu, 0x54u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu}, 15u},
    {"DATA/GAMEMENU.DAT", 21172u,  281247u,    {0x47u, 0x41u, 0x4Du, 0x45u, 0x4Du, 0x45u, 0x4Eu, 0x55u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu}, 15u},
    {"DATA/GTEND.EXE",    495u,    108544u,    {0x47u, 0x54u, 0x45u, 0x4Eu, 0x44u, 0x2Eu, 0x45u, 0x58u, 0x45u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu, 0xD1u, 0x09u}, 16u},
    {"DATA/GTMAIN.EXE",   202u,    346112u,    {0x47u, 0x54u, 0x4Du, 0x41u, 0x49u, 0x4Eu, 0x2Eu, 0x45u, 0x58u, 0x45u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/GTMENU.EXE",   371u,    253952u,    {0x47u, 0x54u, 0x4Du, 0x45u, 0x4Eu, 0x55u, 0x2Eu, 0x45u, 0x58u, 0x45u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/GTOS.EXE",     93u,     223232u,    {0x47u, 0x54u, 0x4Fu, 0x53u, 0x2Eu, 0x45u, 0x58u, 0x45u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu, 0xD1u, 0x09u}, 11u},
    {"DATA/MEASURE.QA",   281277u, 27648000u,  {0x4Du, 0x45u, 0x41u, 0x53u, 0x55u, 0x52u, 0x45u, 0x2Eu, 0x51u, 0x41u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/MENU_IMG.ARC", 21546u,  121237504u, {0x4Du, 0x45u, 0x4Eu, 0x55u, 0x5Fu, 0x49u, 0x4Du, 0x47u, 0x2Eu, 0x41u, 0x52u, 0x43u, 0x3Bu, 0x31u, 0x00u, 0x0Fu}, 15u},
    {"DATA/MENU_RAW.ARC", 80744u,  294076u,    {0x4Du, 0x45u, 0x4Eu, 0x55u, 0x5Fu, 0x52u, 0x41u, 0x57u, 0x2Eu, 0x41u, 0x52u, 0x43u, 0x3Bu, 0x31u, 0x00u, 0x0Fu}, 15u},
    {"DATA/MESSAGES.DAT", 628u,    135168u,    {0x4Du, 0x45u, 0x53u, 0x53u, 0x41u, 0x47u, 0x45u, 0x53u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu}, 15u},
    {"DATA/MUSIC.DAT",    87444u,  160251904u, {0x4Du, 0x55u, 0x53u, 0x49u, 0x43u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu, 0xD1u, 0x39u}, 16u},
    {"DATA/PITMENU.DAT",  21310u,  42165u,     {0x50u, 0x49u, 0x54u, 0x4Du, 0x45u, 0x4Eu, 0x55u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x03u}, 16u},
    {"DATA/REPLAY.DAT",   548u,    122880u,    {0x52u, 0x45u, 0x50u, 0x4Cu, 0x41u, 0x59u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/SCUS_941.94",  24u,     141312u,    {0x53u, 0x43u, 0x55u, 0x53u, 0x5Fu, 0x39u, 0x34u, 0x31u, 0x2Eu, 0x39u, 0x34u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu}, 16u},
    {"DATA/SOUND.DAT",    80888u,  13426688u,  {0x53u, 0x4Fu, 0x55u, 0x4Eu, 0x44u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu, 0xD1u, 0x08u}, 16u},
    {"DATA/STREAM.DAT",   165692u, 236718080u, {0x53u, 0x54u, 0x52u, 0x45u, 0x41u, 0x4Du, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x03u}, 13u},
    {"DATA/SYSTEM.CNF",   23u,     68u,        {0x53u, 0x59u, 0x53u, 0x54u, 0x45u, 0x4Du, 0x2Eu, 0x43u, 0x4Eu, 0x46u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/SYSTEM.DAT",   608u,    14768u,     {0x53u, 0x59u, 0x53u, 0x54u, 0x45u, 0x4Du, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x00u, 0x0Fu, 0xA0u, 0x0Bu}, 13u},
    {"DATA/TITLE.DAT",    694u,    326984u,    {0x54u, 0x49u, 0x54u, 0x4Cu, 0x45u, 0x2Eu, 0x44u, 0x41u, 0x54u, 0x3Bu, 0x31u, 0x0Fu, 0xA0u, 0x0Bu, 0xD1u, 0x08u}, 16u},
};

/* one extracted-file source for the shared CD owner */
static struct
{
    const GT_NATIVE_DISC_FILE *file;
    FILE *stream;
    uint32 raw;
} gt_native_disc_source;

static void gt_native_disc_close(void *context)
{
    if (gt_native_disc_source.stream)
    {
        fclose(gt_native_disc_source.stream);
    }
    memset(&gt_native_disc_source, 0, sizeof(gt_native_disc_source));
}

static sint32 gt_native_disc_sector(void *context, uint32 sector, uint8 buffer[2352], uint32 *sector_bytes)
{
    const GT_NATIVE_DISC_FILE *file = gt_native_disc_find_sector(sector);
    uint32 offset, bytes;
    size_t size;
    if (!file)
    {
        return 0;
    }
    if (gt_native_disc_source.file != file)
    {
        gt_native_disc_close(context);
        if (!xport_file_size(file->path, &size))
        {
            return 0;
        }
        if (size != file->bytes && size != 44 + (size_t)((file->bytes + 2047) / 2048) * 2352)
        {
            return 0;
        }
        gt_native_disc_source.stream = xport_fopen(file->path, "rb");
        if (!gt_native_disc_source.stream)
        {
            return 0;
        }
        gt_native_disc_source.file = file;
        gt_native_disc_source.raw = size != file->bytes;
        if (gt_native_disc_source.raw)
        {
            uint8 header[12];
            if (xport_fread(header, 1, sizeof(header), gt_native_disc_source.stream) != sizeof(header) || memcmp(header, "RIFF", 4) || memcmp(header + 8, "CDXA", 4))
            {
                gt_native_disc_close(context);
                return 0;
            }
        }
    }
    offset = sector - file->sector;
    if (gt_native_disc_source.raw)
    {
        if (fseek(gt_native_disc_source.stream, 44 + offset * 2352, SEEK_SET))
        {
            return 0;
        }
        *sector_bytes = 2352;
        return xport_fread(buffer, 1, 2352, gt_native_disc_source.stream) == 2352;
    }
    offset *= 2048;
    bytes = file->bytes - offset;
    if (bytes > 2048)
    {
        bytes = 2048;
    }
    memset(buffer, 0, 2352);
    if (fseek(gt_native_disc_source.stream, offset, SEEK_SET))
    {
        return 0;
    }
    *sector_bytes = 2048;
    return xport_fread(buffer + 24, 1, bytes, gt_native_disc_source.stream) == bytes;
}

static CdlFILE *gt_native_disc_search(void *context, CdlFILE *result, const char *path)
{
    const GT_NATIVE_DISC_FILE *file = gt_native_disc_find_path(path);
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

void gt_native_disc_mount(void)
{
    XPORT_CD_SOURCE source = {0};
    source.sectors = 294927;
    source.read_sector = gt_native_disc_sector;
    source.search_file = gt_native_disc_search;
    source.close = gt_native_disc_close;
    if (!xport_cd_mount_source(&source))
    {
        gt_draft_failure("extracted DATA CD source", 0x800830F8);
    }
    gt_project_disc_toc_bind();
}

const GT_NATIVE_DISC_FILE *gt_native_disc_find_path(const char *path)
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
    for (index = 0; index < sizeof(gt_native_disc_files) / sizeof(gt_native_disc_files[0]); ++index)
    {
        const char *original = gt_native_disc_files[index].path + 5;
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
                    return gt_native_disc_files + index;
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

const GT_NATIVE_DISC_FILE *gt_native_disc_find_sector(uint32 sector)
{
    uint32 index;
    for (index = 0; index < sizeof(gt_native_disc_files) / sizeof(gt_native_disc_files[0]); ++index)
    {
        const GT_NATIVE_DISC_FILE *file = gt_native_disc_files + index;
        if (sector >= file->sector && sector - file->sector < (file->bytes + 2047) / 2048)
        {
            return file;
        }
    }
    return NULL;
}

FILE *gt_native_disc_open(const GT_NATIVE_DISC_FILE *file, uint32 offset, uint32 error_address)
{
    size_t bytes;
    FILE *stream;
    if (!xport_file_size(file->path, &bytes))
    {
        w_u32(error_address, 2);
        return NULL;
    }
    /* reject raw-sector assets at this cooked-archive boundary */
    if (bytes != file->bytes || offset > file->bytes || offset > 0x7FFFFFFF)
    {
        w_u32(error_address, 5);
        return NULL;
    }
    stream = xport_fopen(file->path, "rb");
    if (!stream)
    {
        w_u32(error_address, 5);
        return NULL;
    }
    if (fseek(stream, (long)offset, SEEK_SET))
    {
        fclose(stream);
        w_u32(error_address, 5);
        return NULL;
    }
    return stream;
}

uint8 *gt_native_disc_read_packed(FILE *stream, uint32 packed_bytes, uint32 decoded_bytes, uint32 *input_capacity, uint32 error_address)
{
    uint8 *input;
    if (packed_bytes > 0xFFFFFFF7 || (!packed_bytes && decoded_bytes))
    {
        w_u32(error_address, 5);
        return NULL;
    }
    *input_capacity = (packed_bytes + 7) & ~3;
    input = malloc(*input_capacity);
    if (!input)
    {
        w_u32(error_address, 12);
        return NULL;
    }
    /* alignment lookahead is separate from the exact file read */
    memset(input, 0, *input_capacity);
    if (xport_fread(input, 1, packed_bytes, stream) != packed_bytes)
    {
        free(input);
        w_u32(error_address, 5);
        return NULL;
    }
    return input;
}

sint32 gt_native_disc_read_guest(uint32 path, uint32 buffer, uint32 capacity, size_t *size)
{
    const GT_NATIVE_DISC_FILE *file = gt_native_disc_find_path((const char *)psx_addr(path, 1));
    uint8 *input = NULL;
    sint32 loaded = 0;
    /* preserve the disc's case-insensitive names through the original asset catalogue */
    if (buffer && file)
    {
        input = malloc(capacity ? capacity : 1);
        if (input)
        {
            loaded = xport_file_read(file->path, input, capacity, size) &&
                (!*size || xport_guest_copy(xport_guest_ref(buffer), xport_host_ref(input), *size));
        }
    }
    free(input);
    return loaded;
}
