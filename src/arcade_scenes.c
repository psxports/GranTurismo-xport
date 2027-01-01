#include <string.h>
#include <stdio.h>

#include "arcade_scenes.h"
#include "arcade_audio.h"
#include "arcade_display.h"
#include "arcade_frame.h"
#include "arcade_interface.h"
#include "arcade_options.h"
#include "arcade_program.h"
#include "arcade_replays.h"
#include "arcade_selection.h"
#include "arcade_video.h"
#include "game_services.h"
#include "game_state.h"
#include "menu_frames.h"
#include "pit_menu.h"
#include "race_transitions.h"
#include "replay.h"
#include "save.h"
#include "stream.h"
#include "game_runtime.h"
#include "psx_press.h"

void arcade_replay_import_hook(void)
{
    FUNCTION_MARKER(0x800105A0, "GTOS.EXE");
}

uint32 intro_frame_advance(void)
{
    FUNCTION_MARKER(0x8001064C, "GTOS.EXE");
    return ++arcade_selection.intro_frames;
}

uint32 intro_delay_elapsed(void)
{
    FUNCTION_MARKER(0x80010668, "GTOS.EXE");
    return (sint32)arcade_selection.intro_frames >= 36;
}

uint32 arcade_profile_import(const PROFILE_FILE *source)
{
    FUNCTION_MARKER(0x80010CCC, "GTOS.EXE");
    if (data_checksum((const uint8 *)source, 27556) != source->checksum)
        return 0;
    arcade_status.profile = *source;
    return 1;
}

uint32 arcade_profile_export(void)
{
    FUNCTION_MARKER(0x80010D1C, "GTOS.EXE");
    PROFILE_FILE *profile = &arcade_status.profile;
    profile->checksum = data_checksum((const uint8 *)profile, 27556);
    return sizeof(*profile);
}

uint32 arcade_replay_size(void)
{
    FUNCTION_MARKER(0x80010D88, "GTOS.EXE");
    uint32 size = race_record_size(arcade_status.records[0].input.length);
    if (arcade_status.records[0].config.run_mode == 2)
    {
        size += race_record_size(arcade_status.records[1].input.length);
    }
    return size;
}

void arcade_record_copy(RACE_REPLAY *record, const uint8 *source, uint32 size)
{
    FUNCTION_MARKER(0x80010DE4, "GTOS.EXE");
    race_record_copy(record, source, size);
}

void arcade_ghost_import(const uint8 *source, uint32 bytes)
{
    FUNCTION_MARKER(0x80010E38, "GTOS.EXE");
    uint32 size = replay_payload_size(source, bytes);
    arcade_record_copy(&arcade_status.records[1], source, size);
    arcade_replay_import_hook();
}

void arcade_replay_import(const uint8 *source, uint32 bytes)
{
    FUNCTION_MARKER(0x80010E78, "GTOS.EXE");
    uint32 first = replay_payload_size(source, bytes);
    arcade_record_copy(&arcade_status.records[0], source, first);
    if (arcade_status.records[0].config.run_mode != 2)
        return;
    source += first;
    uint32 second = replay_payload_size(source, bytes - first);
    arcade_record_copy(&arcade_status.records[1], source, second);
}

void arcade_replay_export(uint8 *destination)
{
    FUNCTION_MARKER(0x80010EE8, "GTOS.EXE");
    uint32 count = arcade_status.records[0].config.run_mode == 2 ? 2 : 1;
    for (uint32 slot = 0; slot < count; ++slot)
    {
        const RACE_REPLAY *record = &arcade_status.records[slot];
        uint32 size = race_record_size(record->input.length);
        if (size > sizeof(*record))
            game_failure("replay export size", size);
        memcpy(destination, record, size);
        destination += size;
    }
}

void arcade_effects_load(uint32 section)
{
    FUNCTION_MARKER(0x80010F68, "GTOS.EXE");
    arcade_instrument_load(&menu_audio.bank, 0x1010, section);
}

void arcade_music_load(void)
{
    FUNCTION_MARKER(0x80010FA0, "GTOS.EXE");
    arcade_instrument_load(&arcade_music_bank, 0x2C800, 2);
}

uint32 arcade_effect_play(uint32 index)
{
    FUNCTION_MARKER(0x80010FD8, "GTOS.EXE");
    if (index >= menu_audio.bank.sample_count)
        game_failure("arcade sample", index);
    return arcade_sample_play(&menu_audio.bank.samples[index], 0);
}

uint32 arcade_effect_mix(uint32 index, sint32 gain, uint32 pan, sint32 priority)
{
    FUNCTION_MARKER(0x80011010, "GTOS.EXE");
    if (index >= menu_audio.bank.sample_count)
        game_failure("arcade sample", index);
    return arcade_sample_mix(&menu_audio.bank.samples[index], gain, pan, priority);
}

uint32 title_draw(uint32 selection)
{
    uint32 slot;
    FUNCTION_MARKER(0x800113F8, "GTOS.EXE");
    for (slot = 0; slot < 4; ++slot)
    {
        uint32 image = ((selection & 1) << 2) + slot;
        PSX_RECT area = title_regions[slot];
        LoadImagePSX(&area, title_menu.pixels[image]);
        DrawSync(0);
        selection >>= 1;
    }
    return 0;
}

uint32 title_blink(void)
{
    uint32 shift;
    FUNCTION_MARKER(0x80011494, "GTOS.EXE");
    shift = title_menu.selection & 31;
    return title_draw((uint32)((sint32)title_menu.blink >= 5) << shift | ~((uint32)1 << shift));
}

uint32 title_finished(void)
{
    FUNCTION_MARKER(0x80011634, "GTOS.EXE");
    return title_menu.finished;
}

void arcade_display_hide(void)
{
    FUNCTION_MARKER(0x80011780, "GTOS.EXE");
    VSync(0);
    arcade_display_mask_set(0);
}

uint32 language_input(void)
{
    FUNCTION_MARKER(0x80012190, "GTOS.EXE");
    uint32 keys;
    arcade_page_music_poll();
    if (!arcade_navigation.enabled)
        return 0;
    keys = arcade_pads[0].pressed | arcade_pads[0].repeated;
    if (keys & 0x6000)
    {
        arcade_ui_effect_play(4);
        arcade_menu_push(&arcade_pages.exit_delay);
        return 3;
    }
    if (keys & 0x10)
    {
        arcade_ui_effect_play(0);
        if ((sint8)--arcade_selection.language <= 0)
            arcade_selection.language = 5;
    }
    if (keys & 0x40)
    {
        arcade_ui_effect_play(0);
        if ((sint8)++arcade_selection.language >= 6)
            arcade_selection.language = 1;
    }
    return 0;
}

uint32 arcade_replay_music_start(void)
{
    FUNCTION_MARKER(0x800123B4, "GTOS.EXE");
    arcade_page_music_select(6);
    return 0;
}

sint32 arcade_car_index(uint32 row, uint32 column)
{
    FUNCTION_MARKER(0x80012590, "GTOS.EXE");
    static const char codes[10][4][6] = {
        {"nr34n", "nzxsn", "n18nn", "npron"},
        {"hnssn", "hprvn", "hinrn", "hcvon"},
        {"afb7n", "afc7n", "amian", "arodn"},
        {"mgntn", "mecln", "mfton", "mmgrn"},
        {"ld7cn", "ld7vn", "ld7cn", "ld7cn"},
        {"ccamn", "ccrcn", "ccrvn", "cc67n"},
        {"tspnn", "tcegn", "tmr2n", "tsoan"},
        {"sipbn", "slgbn", "sipdn", "slgan"},
        {"dcphn", "dvpgn", "dvprn", "dvprn"},
        {"vcrbn", "vgr5n", "vgrfn", "vgrfn"},
    };
    if (row >= 10 || column >= 4)
        game_failure("arcade model selection", column);
    return arcade_model_find(codes[row][column]);
}

sint32 arcade_variant_count_get(uint32 row, uint32 column)
{
    FUNCTION_MARKER(0x800125CC, "GTOS.EXE");
    if (row >= 10 || column >= 4)
        game_failure("arcade variant count", column);
    return (sint8)arcade_selection.variant_counts[row][column];
}

uint32 arcade_spinner_next(void)
{
    static const uint32 frames[13] = {0x7CFD90D8, 0x7CFE90D8, 0x7CFF90D8, 0x7D3C90D8, 0x7D3D90D8, 0x7D3E90D8, 0x7D3F90D8, 0x7D7C90D8, 0x7D7D90D8, 0x7D7E90D8, 0x7D7F90D8, 0x7DBC90D8, 0x7DBD90D8};
    FUNCTION_MARKER(0x80012718, "GTOS.EXE");
    if (++arcade_icons.frame >= 13)
        arcade_icons.frame = 0;
    arcade_icons.spinner[0].uv = frames[arcade_icons.frame];
    return arcade_icons.spinner[0].uv;
}

void arcade_bank_load(void)
{
    FUNCTION_MARKER(0x8001276C, "GTOS.EXE");
    arcade_music_load();
}

sint32 arcade_replay_free_block(const REPLAY_DIRECTORY *directory, sint32 index)
{
    FUNCTION_MARKER(0x8001349C, "GTOS.EXE");
    return race_replay_free_block(directory, index);
}

void arcade_replay_set_entry(REPLAY_DIRECTORY *directory, uint32 index, const REPLAY_ENTRY *entry)
{
    FUNCTION_MARKER(0x800134E0, "GTOS.EXE");
    race_replay_set_entry(directory, index, entry);
}

void arcade_replay_name_set(REPLAY_DIRECTORY *directory, uint32 index, const char *name)
{
    FUNCTION_MARKER(0x80013564, "GTOS.EXE");
    race_replay_name_set(directory, index, name);
}

uint32 arcade_ui_effect_play(uint32 index)
{
    FUNCTION_MARKER(0x8001409C, "GTOS.EXE");
    return arcade_effect_mix(index, 0x4000, 64, 0);
}

void arcade_next_page(ARCADE_PAGE *state)
{
    FUNCTION_MARKER(0x80017B70, "GTOS.EXE");
    arcade_selection.next_page = state;
}

uint32 arcade_page_music_stop(void)
{
    FUNCTION_MARKER(0x80017BF4, "GTOS.EXE");
    arcade_selection.resource_active = 0;
    return arcade_cd_stop_wait(1);
}

uint32 arcade_page_music_select(uint32 selection)
{
    uint32 resource;
    FUNCTION_MARKER(0x80017B94, "GTOS.EXE");
    if (arcade_selection.resource_active)
        arcade_page_music_stop();
    arcade_selection.resource_active = 1;
    resource = arcade_music_index(selection);
    return arcade_music_select(resource, 1);
}

uint32 arcade_page_music_poll(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80017C1C, "GTOS.EXE");
    if ((sint8)arcade_selection.resource_active != 1)
        return 1;
    result = arcade_music_stop_state();
    if (result)
        return result;
    return arcade_music_restart();
}

void arcade_display_mask_set(uint32 mode)
{
    FUNCTION_MARKER(0x8002A704, "GTOS.EXE");
    arcade_frame.visible = mode;
    SetDispMask(mode != 0);
}

uint32 arcade_sample_play(const SOUND_SAMPLE *instrument, uint32 alternate)
{
    FUNCTION_MARKER(0x8002AF44, "GTOS.EXE");
    if (alternate)
    {
        arcade_sample_mix(instrument, 0x4000, 0, 0);
        return arcade_sample_mix(instrument + 1, 0x4000, 127, 0);
    }
    return arcade_sample_mix(instrument, 0x4000, 64, 0);
}

sint32 arcade_car_count_get(void)
{
    FUNCTION_MARKER(0x8003040C, "GTOS.EXE");
    return system_catalog.model_count;
}

const char *arcade_model_code(uint32 index)
{
    FUNCTION_MARKER(0x8003041C, "GTOS.EXE");
    return catalog_model(index)->code;
}

sint32 arcade_model_find(const char *name)
{
    FUNCTION_MARKER(0x8002BAC0, "GTOS.EXE");
    sint32 count = arcade_car_count_get();
    for (sint32 index = 0; index < count; ++index)
    {
        if (!strcmp(name, arcade_model_code(index)))
            return index;
    }
    return -1;
}

uint32 arcade_sample_mix(const SOUND_SAMPLE *instrument, sint32 gain, uint32 pan, sint32 priority)
{
    FUNCTION_MARKER(0x80029920, "GTOS.EXE");
    if (!menu_audio.effects)
        return 0;
    sint32 amplitude = (sint32)((uint32)gain * menu_audio.effects) / 16384;
    amplitude = (sint32)(amplitude * (uint32)instrument->gain) / 16384;
    MENU_VOICE_PARAMS params;
    voice_pan(&params, amplitude, pan);
    params.pitch = (uint16)voice_pitch((uint32)instrument->low << 8, instrument->reference);
    params.duration = instrument->duration;
    params.adsr1 = instrument->adsr1;
    params.adsr2 = instrument->adsr2;
    params.start = instrument->start;
    params.priority = priority < 0 ? instrument->priority : (uint8)priority;
    params.flags = instrument->flags;
    return (uint32)voice_start(NULL, &params);
}

uint32 arcade_pad_poll(void)
{
    const uint8 *packet;
    FUNCTION_MARKER(0x800140C4, "GTOS.EXE");
    pad_poll_ports();
    packet = pad_packet(0);
    arcade_pad_decode(&arcade_pads[0], packet);
    packet = pad_packet(0);
    arcade_navigation.packets[0] = packet;
    packet = pad_packet(4);
    arcade_pad_decode(&arcade_pads[1], packet);
    packet = pad_packet(4);
    arcade_navigation.packets[1] = packet;
    return 1;
}

uint32 arcade_menu_transition(uint32 mode)
{
    uint32 result = 4;
    sint32 previous, next;
    FUNCTION_MARKER(0x800142CC, "GTOS.EXE");
    previous = (sint8)arcade_navigation.motion;
    next = (sint8)mode;
    if (previous == 0 || previous == 1 && next == 1 || previous == 2 && next == 2)
    {
        arcade_navigation.horizontal = arcade_navigation.width;
    }
    else if (previous == 1 && next == 2 || previous == 2 && next == 1)
    {
        arcade_navigation.horizontal = 320 - arcade_navigation.horizontal;
    }
    if (next == 3 || next == 4)
    {
        result = arcade_navigation.height;
        arcade_navigation.vertical = result;
    }
    arcade_navigation.motion = mode;
    return result;
}

uint32 arcade_menu_transition_tick(void)
{
    uint32 difference, result;
    sint32 mode;
    FUNCTION_MARKER(0x800143A4, "GTOS.EXE");
    mode = (sint8)arcade_navigation.motion;
    result = mode < 3;
    if (mode <= 0)
        return result;
    if (mode < 3)
    {
        difference = arcade_navigation.horizontal - arcade_navigation.horizontal_step;
        arcade_navigation.horizontal = difference;
    }
    else
    {
        if (mode >= 5)
            return 0;
        difference = arcade_navigation.vertical - arcade_navigation.vertical_step;
        arcade_navigation.vertical = difference;
    }
    result = difference << 16;
    if ((sint32)result < 0)
        arcade_navigation.motion = 0;
    return result;
}

uint32 arcade_menu_tick(void)
{
    uint32 counter, action, active;
    ARCADE_PAGE *descriptor;
    FUNCTION_MARKER(0x80014414, "GTOS.EXE");
    arcade_caption_disable();
    arcade_menu_flags_set(4);
    counter = arcade_navigation.pulse;
    arcade_navigation.pulse = counter + 1;
    if ((sint8)counter >= 16)
        arcade_navigation.pulse = 0;
    counter = arcade_navigation.blink_frame;
    arcade_navigation.blink_frame = counter + 1;
    if ((sint8)counter >= 32)
        arcade_navigation.blink_frame = 0;
    arcade_navigation.visible = 0x00FFFFFFu >> ((uint32)arcade_navigation.blink_frame & 31) & 1;
    if (arcade_navigation.motion)
        arcade_menu_transition_tick();
    if (!arcade_pad_poll())
        return 0;
    active = arcade_navigation.motion - 3u >= 2;
    arcade_navigation.enabled = active;

    descriptor = arcade_navigation.pages[arcade_navigation.depth].arcade;
    action = arcade_action_run(descriptor->tick);
    if (!active)
        return 1;
    switch (action)
    {
        case 0:
            break;
        case 1:
        case 2:
        {
            if (action == 2 && arcade_menu_pop() < 0)
                arcade_navigation.exit_requested = 1;
            if (arcade_menu_pop() < 0)
            {
                arcade_navigation.exit_requested = 1;
            }
            else
            {
                arcade_action_run(arcade_navigation.pages[arcade_navigation.depth].arcade->resume);
            }
            arcade_navigation.previous.arcade = descriptor;
            arcade_menu_transition(3);
            break;
        }
        case 3:
        {
            arcade_navigation.previous.arcade = descriptor;
            arcade_action_run(arcade_navigation.pages[arcade_navigation.depth].arcade->enter);
            arcade_menu_transition(4);
            break;
        }
        case 5:
            arcade_navigation.previous.arcade = descriptor;
            arcade_menu_transition(1);
            break;
        case 6:
            arcade_navigation.previous.arcade = descriptor;
            arcade_menu_transition(2);
            break;
        case 7:
            arcade_navigation.exit_requested = 1;
            printf("menu escape com.\n");
            break;
        default:
            break;
    }
    return 1;
}

uint32 arcade_menu_bind_full(ARCADE_PAGE *descriptor)
{
    FUNCTION_MARKER(0x80017F54, "GTOS.EXE");
    arcade_action_run(descriptor->enter);
    arcade_navigation.full_screen = 1;
    arcade_navigation.width = 320;
    arcade_navigation.height = 240;
    arcade_navigation.horizontal_step = 27;
    arcade_navigation.depth = 0;
    arcade_navigation.pages[0].arcade = descriptor;
    arcade_navigation.vertical_step = 12;
    return 12;
}

uint32 arcade_menu_bind_panel(ARCADE_PAGE *descriptor)
{
    FUNCTION_MARKER(0x80017FBC, "GTOS.EXE");
    arcade_action_run(descriptor->enter);
    arcade_navigation.depth = 0;
    arcade_navigation.pages[0].arcade = descriptor;
    arcade_navigation.width = 320;
    arcade_navigation.height = 208;
    arcade_navigation.horizontal_step = 20;
    arcade_navigation.full_screen = 0;
    arcade_navigation.vertical_step = 13;
    return 13;
}

sint32 arcade_selection_scene_run(void)
{
    FRAME_SCENE scene;
    FUNCTION_MARKER(0x80018038, "GTOS.EXE");
    arcade_selection.resource_active = 0;
    arcade_scene_init(&scene);
    arcade_menu_input_reset();
    return -((uint32)arcade_scene_run(&scene) == 2);
}

uint32 arcade_intro_reset(void)
{
    FUNCTION_MARKER(0x800105A8, "GTOS.EXE");
    return arcade_pad_reset(&arcade_intro_pad);
}

uint32 arcade_intro_poll(void)
{
    const uint8 *packet;
    FUNCTION_MARKER(0x800105D0, "GTOS.EXE");
    packet = pad_packet(0);
    arcade_pad_decode(&arcade_intro_pad, packet);
    return arcade_intro_pad.pressed;
}

uint32 arcade_intro_vram_clear(void)
{
    uint32 pixels[720];
    PSX_RECT rectangle;
    sint32 row;
    FUNCTION_MARKER(0x800108A4, "GTOS.EXE");
    memset(pixels, 0, sizeof(pixels));
    DrawSync(0);
    for (row = 0; row < 480; ++row)
    {
        rectangle.x = 0;
        rectangle.y = row;
        rectangle.w = 960;
        rectangle.h = 1;
        LoadImagePSX(&rectangle, pixels);
        DrawSync(0);
    }
    return 0;
}

uint32 arcade_intro_blank(void)
{
    FUNCTION_MARKER(0x80010928, "GTOS.EXE");
    VSync(0);
    arcade_display_mask_set(0);
    return arcade_intro_vram_clear();
}

static struct
{
    PSX_RECT area;
    uint32 *pixels;
    uint32 words, remaining;
} title_strip;

void title_strip_ready(void)
{
    FUNCTION_MARKER(0x80011044, "GTOS.EXE");
    LoadImagePSX(&title_strip.area, title_strip.pixels);
    title_strip.area.x += 24;
    DrawSync(0);
    if (--title_strip.remaining)
        DecDCTout(title_strip.pixels, title_strip.words);
}

void title_upload(const ARCHIVE_TABLE *table, uint32 index, const PSX_RECT *rectangle)
{
    FUNCTION_MARKER(0x800110D4, "GTOS.EXE");
    ARCHIVE_SECTION section = archive_section(table, index);
    if (section.offset < 496 || section.offset & 3 || section.size < 14)
        game_failure("title image section", index);
    const uint32 *image = (const uint32 *)(table->data - 16 + section.offset);
    if ((image[1] & 65535) != (uint32)rectangle->w || image[1] >> 16 != (uint32)rectangle->h)
        game_failure("title image dimensions", index);
    uint32 words = 1 + (image[0] & 65535);
    title_strip.area = *rectangle;
    title_strip.area.w = 24;
    title_strip.words = (rectangle->h + 15 & ~15) * 12;
    title_strip.remaining = (rectangle->w + 15) >> 4;
    title_strip.pixels = temp_acquire(title_strip.words * 4);
    uint32 *input = temp_acquire(words * 4);
    if (title_image_decode(image, section.size, input, words) < 0)
        game_failure("title MDEC stream", index);
    DecDCTReset(1);
    DecDCToutCallback(title_strip_ready);
    DecDCTin(input, 1);
    DecDCTout(title_strip.pixels, title_strip.words);
    while (title_strip.remaining)
    {
    }
    DecDCToutCallback(0);
    temp_release(input);
    temp_release(title_strip.pixels);
    title_strip.pixels = NULL;
}

uint32 arcade_replay_launch(void)
{
    FUNCTION_MARKER(0x8001055C, "GTOS.EXE");
    arcade_status.launch.exec_mode = (uint8)3;
    return arcade_program_exit(2);
}

uint32 intro_wait_vblank(void)
{
    FUNCTION_MARKER(0x80010680, "GTOS.EXE");
    return VSync(0);
}

sint32 language_select(uint8 restore)
{
    FUNCTION_MARKER(0x80012504, "GTOS.EXE");
    arcade_next_page(&arcade_pages.language);
    arcade_menu_bind_full(&arcade_pages.begin);
    language_assets_load();
    arcade_music_location();
    arcade_cd_stop_wait(1);
    autoload_begin(restore);
    if (restore)
        goto finish_autoload;
    arcade_selection_scene_run();
finish_autoload:
    arcade_cd_stop_wait(1);
    printf("language select : %d\n", (sint8)arcade_selection.language);
    return (sint8)arcade_selection.language;
}

sint32 arcade_sequence_stop(void)
{
    FUNCTION_MARKER(0x800125EC, "GTOS.EXE");
    printf("stop midi.\n");
    if (arcade_selection.sequence_active)
        sequence_stop(&menu_audio.sequence);
    arcade_selection.sequence_active = 0;
    return printf("stop midi.\n");
}

uint32 arcade_options_run(void)
{
    FUNCTION_MARKER(0x80013398, "GTOS.EXE");
    printf("option menu.\n");
    arcade_next_page(&arcade_pages.options);
    arcade_menu_bind_full(&arcade_pages.begin);
    arcade_options_load(0);
    arcade_music_location();
    arcade_cd_stop_wait(1);
    arcade_selection_scene_run();
    return arcade_cd_stop_wait(1);
}

uint32 arcade_replay_run(void)
{
    FUNCTION_MARKER(0x8001340C, "GTOS.EXE");
    arcade_next_page(&arcade_pages.replay);
    arcade_menu_bind_full(&arcade_pages.begin);
    arcade_options_load(1);
    arcade_music_location();
    arcade_cd_stop_wait(1);
    arcade_selection_scene_run();
    arcade_cd_stop_wait(1);
    if ((sint8)arcade_replays.delay_started == 1)
    {
        printf("goto replay\n");
        arcade_replay_launch();
    }
    return 0;
}

uint32 arcade_mode_box_draw(uint8 *ordering, sint32 x, sint32 y, uint32 palette, sint32 intensity)
{
    sint16 corners[4];
    uint32 color;
    FUNCTION_MARKER(0x80019974, "GTOS.EXE");
    corners[0] = (sint16)((uint32)x + 1);
    corners[1] = (sint16)((uint32)y + 1);
    corners[2] = (sint16)((uint32)x + 12);
    corners[3] = (sint16)((uint32)y + 12);
    color = arcade_palette_color_get(palette, intensity);
    arcade_fill_rect(ordering, corners, color);
    corners[0] = (sint16)x;
    corners[1] = (sint16)y;
    corners[2] = (sint16)((uint32)x + 13);
    corners[3] = (sint16)((uint32)y + 13);
    return arcade_fill_rect(ordering, corners, 0);
}

uint32 arcade_mode_music_start(void)
{
    FUNCTION_MARKER(0x80019A3C, "GTOS.EXE");
    arcade_selection.mode_resource = 1;
    arcade_music_select(arcade_music_index(23), 1);
    return printf("set xa\n");
}

uint32 arcade_mode_music_stop(void)
{
    FUNCTION_MARKER(0x80019A80, "GTOS.EXE");
    arcade_selection.mode_resource = 0;
    arcade_cd_stop_wait(0);
    return printf("stop xa\n");
}

sint32 arcade_mode_open(void)
{
    FUNCTION_MARKER(0x80019E70, "GTOS.EXE");
    arcade_mode_music_start();
    menu_selector_reset(&arcade_selectors.mode);
    return 0;
}

sint32 arcade_mode_music_restore(sint32 previous)
{
    FUNCTION_MARKER(0x80019EA8, "GTOS.EXE");
    if (previous > 0 && previous < 3)
        arcade_mode_music_start();
    return -1;
}

sint32 arcade_mode_return(void)
{
    FUNCTION_MARKER(0x80019EA0, "GTOS.EXE");
    return arcade_mode_music_restore((sint8)arcade_selection.previous_mode);
}

sint32 arcade_selector_input(VERTICAL_MENU *selector, const PAD_STATE *input)
{
    uint8 previous;
    uint16 buttons;
    FUNCTION_MARKER(0x80022AE4, "GTOS.EXE");
    previous = selector->selected;
    selector->previous = previous;
    buttons = input->pressed;
    if (buttons & 0x9000)
        return -2;
    if (buttons & 0x6000)
    {
        if (!selector->rows)
            return (sint8)previous;
        if ((uint32)previous >= (uint32)selector->count)
            game_failure("menu input row", previous);
        if (!(selector->rows[previous].flags & 0x40))
            return (sint8)previous;
        arcade_ui_effect_play(6);
    }
    buttons = input->pressed;
    buttons |= input->repeated;
    selector->selected = (sint8)arcade_selection_move(buttons, (sint8)previous, selector->count, 16, 64, 0, selector->wrap);
    return -1;
}

sint32 arcade_race_input(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x80019EE0, "GTOS.EXE");
    arcade_mode_music_poll();
    if (!arcade_navigation.enabled)
        return 0;
    selected = arcade_selector_input(&arcade_selectors.race, &arcade_pads[0]);
    if (selected == -2)
    {
        arcade_ui_effect_play(2);
        return 1;
    }
    if (selected == -1)
        return 0;
    arcade_ui_effect_play(4);
    arcade_selection.level = (uint8)selected;
    arcade_menu_push(&arcade_pages.manufacturer);
    return 3;
}

sint32 arcade_race_choices_open(void)
{
    FUNCTION_MARKER(0x8001A014, "GTOS.EXE");
    menu_selector_reset(&arcade_selectors.race);
    menu_list_select(&arcade_selectors.race, 1);
    return 0;
}

sint32 arcade_race_choices_return(void)
{
    FUNCTION_MARKER(0x8001A050, "GTOS.EXE");
    printf("level ret ok\n");
    arcade_mode_music_start();
    return 0;
}

uint32 arcade_time_format(char *destination, uint32 milliseconds)
{
    FUNCTION_MARKER(0x8002C9B4, "GTOS.EXE");
    return time_string_format(destination, milliseconds);
}

static uint32 page_root(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_mode_draw(ordering, x, y, framebuffer, intensity);
}

static uint32 page_race(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_race_choices_draw(ordering, x, y, framebuffer, intensity);
}

static uint32 page_category(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_makers_draw(ordering, x, y, framebuffer, intensity);
}

static uint32 page_car(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_single_car_draw(ordering, x, y, intensity);
}

static uint32 page_track(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_track_draw(ordering, x, y, intensity);
}

static uint32 page_two_players(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_duel_draw(ordering, x, y, framebuffer, intensity);
}

static uint32 page_replay(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_theater_draw(ordering, x, y, framebuffer, intensity);
}

static uint32 page_bonus(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_bonus_draw(ordering, x, y, framebuffer, intensity);
}

static uint32 page_demonstration(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return arcade_demonstration_draw(ordering, x, y, framebuffer, intensity);
}

ARCADE_PAGES arcade_pages;
const uint8 arcade_palettes[7] = {12, 13, 14, 15, 16, 17, 24};

void arcade_pages_reset(void)
{
    static const ARCADE_PAGES initial = {
        .language = {"",                           2, 15, {language_input, NULL},            {arcade_replay_music_start, NULL},     {NULL, menu_default_callback},         language_draw       },
        .begin = {NULL,                         2, 0,  {NULL, arcade_effect_tick},        {arcade_transition_begin, NULL},       {arcade_timed_transition_begin, NULL}, NULL                },
        .exit_delay = {NULL,                         2, 0,  {arcade_exit_tick, NULL},          {arcade_transition_reset, NULL},       {NULL, menu_default_callback},         NULL                },
        .mode = {arcade_strings.mode,          2, 8,  {NULL, arcade_mode_input},         {NULL, arcade_mode_open},              {NULL, arcade_mode_return},            page_root           },
        .race = {arcade_strings.mode,          2, 12, {NULL, arcade_race_input},         {NULL, arcade_race_choices_open},      {NULL, arcade_race_choices_return},    page_race           },
        .manufacturer = {arcade_strings.manufacturer,  2, 0,  {NULL, arcade_manufacturer_input}, {NULL, arcade_makers_open},            {NULL, menu_default_callback},         page_category       },
        .car = {arcade_strings.car,           2, 0,  {NULL, arcade_single_car_input},   {arcade_single_car_open, NULL},        {arcade_single_car_reload, NULL},      page_car            },
        .course = {arcade_strings.course,        2, 0,  {NULL, arcade_track_input},        {arcade_track_init, NULL},             {NULL, menu_default_callback},         page_track          },
        .two_players = {arcade_strings.car,           3, 0,  {NULL, arcade_duel_input},         {arcade_duel_open, NULL},              {arcade_duel_reload, NULL},            page_two_players    },
        .options = {arcade_strings.options,       2, 16, {NULL, arcade_options_input},      {arcade_controls_open, NULL},          {NULL, menu_default_callback},         arcade_controls_draw},
        .replay = {arcade_strings.theater,       2, 15, {NULL, arcade_replay_menu_tick},   {NULL, arcade_replay_menu_initialize}, {NULL, menu_default_callback},         page_replay         },
        .delay = {NULL,                         2, 0,  {NULL, arcade_replay_delay_tick},  {NULL, arcade_replay_delay_begin},     {NULL, menu_default_callback},         NULL                },
        .bonus = {arcade_strings.items,         2, 17, {NULL, arcade_bonus_input},        {NULL, arcade_bonus_open},             {NULL, arcade_bonus_close},            page_bonus          },
        .demos = {arcade_strings.demonstration, 2, 19, {NULL, arcade_replay_choice_tick}, {NULL, arcade_replay_list_initialize}, {NULL, arcade_replay_list_initialize}, page_demonstration  },
    };
    arcade_pages = initial;
}

uint32 arcade_draw_page_content(ARCADE_PAGE_CALLBACK callback, uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    FUNCTION_MARKER(0x8001E694, "GTOS.EXE");
    return callback(ordering, x, y, framebuffer, intensity, background_color);
}

/* GTOS.EXE 80012298 */
uint32 language_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    sint16 corners[4];
    static const sint16 anchors[6][2] = {
        {0,   0  },
        {184, 41 },
        {184, 75 },
        {184, 109},
        {184, 142},
        {184, 176},
    };
    uint32 component;
    uint8 *previous;
    sint32 half;
    FUNCTION_MARKER(0x80012298, "GTOS.EXE");
    previous = ordering - 32;
    if (arcade_selection.language >= 6)
        game_failure("language cursor", arcade_selection.language);
    const sint16 *anchor = anchors[arcade_selection.language];
    corners[0] = (sint16)(anchor[0] + (uint32)x - 2);
    corners[1] = (sint16)(anchor[1] + (uint32)y - 2);
    corners[2] = (sint16)(anchor[0] + (uint32)x + 105);
    component = intensity >> 3 & 255;
    corners[3] = (sint16)(anchor[1] + (uint32)y + 24);
    half = intensity >> 1;
    arcade_fill_rect(previous, corners, (uint32)intensity << 6 & 0xFF00 | component | component << 16 | 0x02000000);
    arcade_texture_page(ordering, 0x220);
    arcade_background_draw(previous, x, y, half, half, half);
    return 0;
}

void arcade_replay_rename(REPLAY_DIRECTORY *directory, const char *name, uint32 index)
{
    FUNCTION_MARKER(0x80013AA8, "GTOS.EXE");
    arcade_replay_name_set(directory, index, name);
}

sint32 arcade_menu_pop(void)
{
    FUNCTION_MARKER(0x80013C50, "GTOS.EXE");
    if (arcade_navigation.depth <= 0)
        return -1;
    arcade_navigation.depth -= 1;
    return 0;
}

void arcade_menu_flags_set(uint32 mode)
{
    FUNCTION_MARKER(0x80013CAC, "GTOS.EXE");
    arcade_navigation.flags = mode;
}

uint32 arcade_caption_enable(void)
{
    FUNCTION_MARKER(0x800148C8, "GTOS.EXE");
    arcade_navigation.caption = 1;
    return 1;
}

void arcade_caption_disable(void)
{
    FUNCTION_MARKER(0x800148D8, "GTOS.EXE");
    arcade_navigation.caption = 0;
}

uint32 arcade_transition_begin(void)
{
    FUNCTION_MARKER(0x80017CCC, "GTOS.EXE");
    arcade_selection.transition_ticks = 24;
    arcade_selection.timed_transition = 0;
    return 0;
}

uint32 arcade_timed_transition_begin(void)
{
    FUNCTION_MARKER(0x80017CE8, "GTOS.EXE");
    arcade_selection.timed_transition = 1;
    arcade_selection.transition_ticks = 24;
    return 0;
}

uint32 arcade_exit_tick(void)
{
    uint32 count;
    FUNCTION_MARKER(0x80017D08, "GTOS.EXE");
    count = arcade_selection.transition_ticks - 1;
    arcade_selection.transition_ticks = (uint8)count;
    return (sint32)(count << 24) < 1 ? 7 : 0;
}

uint32 arcade_transition_reset(void)
{
    FUNCTION_MARKER(0x80017D3C, "GTOS.EXE");
    arcade_selection.transition_ticks = 24;
    return 0;
}
