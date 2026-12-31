#include "batch.h"
#include "game_native_assets.h"
#include "game_native_policy.h"
#include "psx_spu.h"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    FILE *file;
    uint32 first;
    uint32 count;
} GT_NATIVE_XA_INPUT;

/* validate stored packet identity without decoding or manufacturing sector data */
static sint32 gt_native_xa_packet_valid(uint8 packet[2352], uint32 sector)
{
    uint32 index;
    if (packet[0] || packet[11] || packet[15] != 2 || memcmp(packet + 16, packet + 20, 4))
    {
        return 0;
    }
    for (index = 1; index < 11; ++index)
    {
        if (packet[index] != 255)
        {
            return 0;
        }
    }
    for (index = 12; index < 15; ++index)
    {
        if ((packet[index] >> 4) > 9 || (packet[index] & 15) > 9)
        {
            return 0;
        }
    }
    if (((packet[13] >> 4) * 10 + (packet[13] & 15)) >= 60 || ((packet[14] >> 4) * 10 + (packet[14] & 15)) >= 75)
    {
        return 0;
    }
    return CdPosToInt((CdlLOC *)(packet + 12)) == (sint32)sector;
}

/* the shared CD source owns this file; its numeric sectors retain original LBAs */
static sint32 gt_native_xa_read(void *context, uint32 sector, uint8 packet[2352], uint32 *sector_bytes)
{
    GT_NATIVE_XA_INPUT *input = context;
    uint32 offset;
    if (!input || !packet || !sector_bytes || sector < input->first || sector - input->first >= input->count)
    {
        return 0;
    }
    offset = 44u + (sector - input->first) * 2352u;
    if (fseek(input->file, (long)offset, SEEK_SET) || xport_fread(packet, 1, 2352, input->file) != 2352 || !gt_native_xa_packet_valid(packet, sector))
    {
        return 0;
    }
    *sector_bytes = 2352;
    return 1;
}

static void gt_native_xa_close(void *context)
{
    GT_NATIVE_XA_INPUT *input = context;
    if (input)
    {
        fclose(input->file);
        free(input);
    }
}

/* open and validate on the game thread before publishing an audio-thread reader */
static sint32 gtos_native_music_input_mount(void)
{
    uint32 base = r_u32(0x8004F6B4);
    uint32 start = r_u32(0x8007A16C), end = r_u32(0x8007A170);
    const GT_NATIVE_DISC_FILE *asset = gt_native_disc_find_sector(base);
    GT_NATIVE_XA_INPUT *input;
    XPORT_CD_SOURCE source = {0};
    uint8 header[44], packet[2352];
    uint32 count, bytes, riff_bytes, format_bytes, payload_bytes;
    size_t size;
    FILE *file;

    w_u32(0x80073AC0, 5);
    if (!asset || asset->sector != base || (asset->bytes & 2047u))
    {
        return 0;
    }
    count = asset->bytes >> 11;
    if (!count || count > (0x7FFFFFFFu - 44u) / 2352u || base > 0x7FFFFFFFu - count || start < base || start - base >= count || end <= start || end - base > count)
    {
        return 0;
    }
    bytes = count * 2352u;
    if (!xport_file_size(asset->path, &size))
    {
        w_u32(0x80073AC0, 2);
        return 0;
    }
    if (size != 44u + bytes)
    {
        return 0;
    }
    file = xport_fopen(asset->path, "rb");
    if (!file)
    {
        w_u32(0x80073AC0, 2);
        return 0;
    }
    if (xport_fread(header, 1, sizeof(header), file) != sizeof(header))
    {
        fclose(file);
        return 0;
    }
    memcpy(&riff_bytes, header + 4, sizeof(riff_bytes));
    memcpy(&format_bytes, header + 16, sizeof(format_bytes));
    memcpy(&payload_bytes, header + 40, sizeof(payload_bytes));
    if (memcmp(header, "RIFF", 4) || riff_bytes != bytes + 36u || memcmp(header + 8, "CDXA", 4) || memcmp(header + 12, "fmt ", 4) || format_bytes != 16 || memcmp(header + 36, "data", 4) || payload_bytes != bytes || xport_fread(packet, 1, sizeof(packet), file) != sizeof(packet) || !gt_native_xa_packet_valid(packet, base))
    {
        fclose(file);
        return 0;
    }
    input = malloc(sizeof(*input));
    if (!input)
    {
        fclose(file);
        w_u32(0x80073AC0, 12);
        return 0;
    }
    input->file = file;
    input->first = base;
    input->count = count;
    source.context = input;
    source.sectors = base + count;
    source.read_sector = gt_native_xa_read;
    source.close = gt_native_xa_close;
    if (!xport_cd_mount_source(&source))
    {
        gt_native_xa_close(input);
        return 0;
    }
    w_u32(0x80073AC0, 0);
    return 1;
}

/* native input boundary; retain original GTOS stream requests and publications */
uint32 sub_80030EA4(void)
{
    uint32 pending, state;
    if (r_s8(0x80079250))
    {
        /* native preview owns its frames and audio, including its startup delay */
        return 0;
    }
    pending = sub_8002AD20();
    if (pending)
    {
        return pending;
    }
    (void)gt_native_critical_enter();
    state = r_u8(0x8004F6A6);
    if (gtmain_stream_state_active(state))
    {
        if (!state)
        {
            if (!gtos_native_music_input_mount())
            {
                gt_draft_failure("GTOS extracted XA input", 0x80030EA4);
            }
            sub_8003087C();
            sub_80030920();
            w_u8(0x8004F6A3, 0);
        }
        else if (state < 15u || state >= 17u)
        {
            sub_8002FAD8(1);
            w_u8(0x8004F6A3, 1);
        }
        else
        {
            w_u8(0x8004F6A3, 0);
        }
    }
    gt_native_critical_exit();
    return 0;
}
