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
    if (!arcade_selection.preview_active)
        gt_xa_play(&arcade_stream);
    return 0;
}

uint32 arcade_music_select(uint32 resource, uint32 mode)
{
    gt_xa_select(&arcade_stream, resource, mode);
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
