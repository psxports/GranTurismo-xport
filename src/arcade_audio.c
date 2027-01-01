#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "arcade_audio.h"
#include "arcade_frame.h"
#include "arcade_interface.h"
#include "arcade_scenes.h"
#include "arcade_video.h"
#include "cd.h"
#include "game_services.h"
#include "game_state.h"
#include "menu_versus.h"
#include "stream.h"
#include "game_runtime.h"
#include "sound_bank.h"
#include "psx_spu.h"
#include "disc_files.h"

void arcade_voices_initialize(void)
{
    FUNCTION_MARKER(0x8003CBE0, "GTOS.EXE");
    if (menu_mixer.enabled)
        return;
    spu_init();
    SpuCommonAttr master = {.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR};
    master.mvol.left = master.mvol.right = 0x3FFF;
    SpuSetCommonAttr(&master);
    SpuSetTransferMode(0);
    menu_mixer = (MENU_MIXER){.last = 23};
    voice_rate_set(60);
    menu_mixer.enabled = 1;
}

void arcade_voices_shutdown(void)
{
    FUNCTION_MARKER(0x8003CF40, "GTOS.EXE");
    if (!menu_mixer.enabled)
        return;
    menu_mixer.enabled = 0;
    voices_stop_all();
    if (menu_mixer.reverb)
    {
        reverb_preset_set(0, 0, 0);
        reverb_enable(0);
    }
    spu_shutdown();
}

uint8 arcade_sequence_data[11747];

void arcade_sequence_load(void)
{
    uint32 size = arcade_section_decode(&arcade_selection.archive, 88, arcade_sequence_data, sizeof(arcade_sequence_data));
    if (size != sizeof(arcade_sequence_data))
        game_failure("arcade sequence extent", size);
}

uint32 arcade_music_restart(void)
{
    FUNCTION_MARKER(0x8002C1F0, "GTOS.EXE");
    return arcade_music_start_if_selected(arcade_stream.track_sector);
}

uint32 arcade_music_start_if_selected(uint32 enabled)
{
    FUNCTION_MARKER(0x8002C1F8, "GTOS.EXE");
    if (enabled)
    {
        return arcade_stream_play();
    }
    return 0;
}

/* request stream stop and return the original status */
uint32 arcade_music_stop_state(void)
{
    FUNCTION_MARKER(0x8002C1D0, "GTOS.EXE");
    return arcade_cd_stop_state(1);
}

/* image-local CD stream parameters */
void arcade_stream_mode_set(uint8 mode)
{
    FUNCTION_MARKER(0x8002FA28, "GTOS.EXE");
    arcade_stream.read_mode = (uint8)(mode ^ 0x68);
}

void arcade_stream_channel_set(uint8 file, uint8 channel)
{
    FUNCTION_MARKER(0x8002FA3C, "GTOS.EXE");
    arcade_stream.filter = file;
    arcade_stream.channel = channel;
}

void arcade_stream_repeat_set(uint16 repeat)
{
    FUNCTION_MARKER(0x8002FA54, "GTOS.EXE");
    arcade_stream.repeat = repeat;
}

/* prepare the selected track using the original sector metadata */
uint32 arcade_music_select(uint32 resource, uint32 mode)
{
    uint32 first, bytes, end;
    FUNCTION_MARKER(0x8002C10C, "GTOS.EXE");
    arcade_cd_mode_set(0);
    const STREAM_EXTENT *record = &catalog_music(resource)->extent;
    first = record->sector;
    bytes = record->sectors << 11;
    first += arcade_stream.music_sector;
    arcade_stream.track_sector = first;
    end = cd_sector_end(first, bytes);
    arcade_stream_mode_set(0);
    arcade_stream_channel_set(1, resource & 3);
    arcade_stream_repeat_set(mode);
    arcade_stream_buffers_set(first, end, 3);
    arcade_stream.current = first;
    return 1;
}

void sound_bank_load(SOUND_BANK *bank, const char *path, uint32 spu_address, uint32 section, SAMPLE_UPLOAD upload)
{
    uint8 directory[16 + 249 * 12];
    if (!path || menu_compare_folded(path, "sound.dat") || section > 2)
        game_failure("instrument bank", section);
    FILE *file = xport_fopen("DATA/SOUND.DAT", "rb");
    if (!file || xport_fread(directory, 1, sizeof(directory), file) != sizeof(directory))
        game_failure("instrument directory", section);
    ARCHIVE_TABLE table = menu_directory(directory, sizeof(directory), 13426688, 249, 1);
    ARCHIVE_SECTION entry = archive_section(&table, section);
    MENU_DATA image = {calloc(1, entry.size + 63), entry.size};
    if (!image.data || fseek(file, (long)entry.offset, SEEK_SET) || xport_fread(image.data, 1, entry.size, file) != entry.size)
        game_failure("instrument section", section);
    fclose(file);
    MENU_DATA samples = instrument_bank_decode(bank, &image, spu_address);
    upload(spu_address, samples.data, samples.size);
    free(image.data);
}

SOUND_BANK arcade_music_bank;

void arcade_instrument_load(SOUND_BANK *bank, uint32 spu_address, uint32 section)
{
    FUNCTION_MARKER(0x8002AE80, "GTOS.EXE");
    sound_bank_load(bank, arcade_sound_path_get(), spu_address, section, arcade_samples_upload);
}

void arcade_sound_bank_load(void)
{
    arcade_effects_load(0);
}

sint32 arcade_volume_apply(void)
{
    uint32 second, cd_volume;
    FUNCTION_MARKER(0x8001017C, "GTOS.EXE");
    second = arcade_status.profile.options.music;
    cd_volume = second * 32767 / 255;
    menu_audio.effects = (uint16)(arcade_status.profile.options.reverb * 16384 / 255);
    sound_music_volume_set(second * 16384 / 255);
    arcade_stream.volume = (uint16)cd_volume;
    return arcade_stream_volume_apply(0);
}

void arcade_sound_init(void)
{
    if (menu_mixer.enabled)
        return;
    race_mixer_reset();
    SpuCommonAttr master = {.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR};
    master.mvol.left = master.mvol.right = 0x3FFF;
    SpuSetCommonAttr(&master);
    SpuSetTransferMode(0);
    menu_mixer = (MENU_MIXER){.last = 23, .rate = 60, .step = 256, .enabled = 1};
}

void arcade_sound_tick(void)
{
    FUNCTION_MARKER(0x80010154, "GTOS.EXE");
    arcade_voices_update();
    sequences_update();
}

typedef struct
{
    FILE *file;
    uint32 first;
    uint32 count;
} XA_INPUT;

/* validate stored packet identity without decoding or manufacturing sector data */
static sint32 xa_packet_valid(uint8 packet[2352], uint32 sector)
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
        if (packet[index] >> 4 > 9 || (packet[index] & 15) > 9)
        {
            return 0;
        }
    }
    if ((packet[13] >> 4) * 10 + (packet[13] & 15) >= 60 || (packet[14] >> 4) * 10 + (packet[14] & 15) >= 75)
    {
        return 0;
    }
    return CdPosToInt((CdlLOC *)(packet + 12)) == (sint32)sector;
}

/* the shared CD source owns this file; its numeric sectors retain original LBAs */
static sint32 xa_read(void *context, uint32 sector, uint8 packet[2352], uint32 *sector_bytes)
{
    XA_INPUT *input = context;
    uint32 offset;
    if (!input || !packet || !sector_bytes || sector < input->first || sector - input->first >= input->count)
    {
        return 0;
    }
    offset = 44 + (sector - input->first) * 2352;
    if (fseek(input->file, (long)offset, SEEK_SET) || xport_fread(packet, 1, 2352, input->file) != 2352 || !xa_packet_valid(packet, sector))
    {
        return 0;
    }
    *sector_bytes = 2352;
    return 1;
}

static void xa_close(void *context)
{
    XA_INPUT *input = context;
    if (input)
    {
        fclose(input->file);
        free(input);
    }
}

/* open and validate on the game thread before publishing an audio-thread reader */
static sint32 music_input_mount(void)
{
    uint32 base = arcade_stream.music_sector;
    uint32 start = arcade_stream.base, end = arcade_stream.end;
    const DISC_FILE *asset = disc_find_sector(base);
    XA_INPUT *input;
    XPORT_CD_SOURCE source = {0};
    uint8 header[44], packet[2352];
    uint32 count, bytes, riff_bytes, format_bytes, payload_bytes;
    size_t size;
    FILE *file;

    arcade_file_error = 5;
    if (!asset || asset->sector != base || asset->bytes & 2047)
    {
        return 0;
    }
    count = asset->bytes >> 11;
    if (!count || count > 913045 || base > 0x7FFFFFFF - count || start < base || start - base >= count || end <= start || end - base > count)
    {
        return 0;
    }
    bytes = count * 2352;
    if (!xport_file_size(asset->path, &size))
    {
        arcade_file_error = 2;
        return 0;
    }
    if (size != 44u + bytes)
    {
        return 0;
    }
    file = xport_fopen(asset->path, "rb");
    if (!file)
    {
        arcade_file_error = 2;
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
    if (memcmp(header, "RIFF", 4) || riff_bytes != bytes + 36 || memcmp(header + 8, "CDXA", 4) || memcmp(header + 12, "fmt ", 4) || format_bytes != 16 || memcmp(header + 36, "data", 4) || payload_bytes != bytes || xport_fread(packet, 1, sizeof(packet), file) != sizeof(packet) || !xa_packet_valid(packet, base))
    {
        fclose(file);
        return 0;
    }
    input = malloc(sizeof(*input));
    if (!input)
    {
        fclose(file);
        arcade_file_error = 12;
        return 0;
    }
    input->file = file;
    input->first = base;
    input->count = count;
    source.context = input;
    source.sectors = base + count;
    source.read_sector = xa_read;
    source.close = xa_close;
    if (!xport_cd_mount_source(&source))
    {
        xa_close(input);
        return 0;
    }
    arcade_file_error = 0;
    return 1;
}

/* native input boundary; retain original GTOS stream requests and publications */
uint32 arcade_stream_play(void)
{
    uint32 pending, state;
    if (arcade_selection.preview_active)
    {
        /* native preview owns its frames and audio, including its startup delay */
        return 0;
    }
    pending = arcade_cd_init_pending();
    if (pending)
    {
        return pending;
    }
    critical_enter();
    state = arcade_stream.state;
    if (stream_state_active(state))
    {
        if (!state)
        {
            if (!music_input_mount())
            {
                game_failure("GTOS extracted XA input", 0x80030EA4);
            }
            arcade_stream_install();
            arcade_stream_filter();
            arcade_stream.request = (uint8)0;
        }
        else if (state < 15 || state >= 17)
        {
            arcade_cd_stop_state(1);
            arcade_stream.request = (uint8)1;
        }
        else
        {
            arcade_stream.request = (uint8)0;
        }
    }
    critical_exit();
    return 0;
}
