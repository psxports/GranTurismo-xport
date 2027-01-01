#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#include "arcade_program.h"
#include "arcade_audio.h"
#include "arcade_controls.h"
#include "arcade_display.h"
#include "arcade_frame.h"
#include "arcade_interface.h"
#include "arcade_scenes.h"
#include "arcade_selection.h"
#include "arcade_video.h"
#include "boot.h"
#include "car_catalog.h"
#include "game_main.h"
#include "game_services.h"
#include "game_state.h"
#include "menu_frames.h"
#include "race_transitions.h"
#include "save.h"
#include "stream.h"
#include "psx_spu.h"
#include "disc_files.h"
#include "game_runtime.h"

GAME_STATUS arcade_status;

static void arcade_vblank(void)
{
    arcade_vblank_run();
}

sint32 arcade_vblank_init(uint32 mode)
{
    FUNCTION_MARKER(0x8003A6F0, "GTOS.EXE");
    if (arcade_frame.registered)
        return -1;
    arcade_frame.registered = 1;
    arcade_frame.clock = 0;
    arcade_frame.elapsed = 0;
    ResetGraph(mode);
    arcade_frame.head = NULL;
    VSyncCallback(arcade_vblank);
    return 0;
}

uint32 arcade_events_start(void)
{
    FUNCTION_MARKER(0x8003A874, "GTOS.EXE");
    static const PsxEventCallback callbacks[8] = {arcade_card_hardware_complete, arcade_card_hardware_error, arcade_card_hardware_timeout, arcade_card_hardware_new, arcade_card_software_complete, arcade_card_software_error, arcade_card_software_timeout, arcade_card_software_new};
    static const uint16 signals[4] = {4, 0x8000, 0x100, 0x2000};
    for (uint32 i = 0; i < 8; ++i)
    {
        uint32 event_class = i < 4 ? 0xF0000011 : 0xF4000001;
        arcade_frame.card_handles[i] = arcade_event_open(event_class, signals[i & 3], 0x1000, callbacks[i]);
    }
    return 16;
}

void arcade_vblank_insert(VBLANK_NODE *node)
{
    FUNCTION_MARKER(0x8003A8F8, "GTOS.EXE");
    critical_enter();
    vblank_insert(&arcade_frame, node);
    critical_exit();
}

const ARCADE_TRACK *arcade_track(uint32 mode, uint32 index)
{
    static const ARCADE_TRACK tracks[2][8] = {
        {{"testline", 0}, {"mountain", 1}, {"short", 2}, {"shortway", 3}, {"autumn", 4}, {"test_in2", 5}, {"highway", 6}, {"circuit", 7}},
        {{"hifi_shortway", 3}, {"hifi_highway", 6}, {"hifi_outbahn", 8}},
    };
    if (index >= (mode == 6 ? 3 : 8u))
        game_failure("arcade track", index);
    return &tracks[mode == 6][index];
}

void arcade_race_choices(void)
{
    const char *track_name;
    uint32 mode, level, category, selected, first_index;
    uint32 first_color, second_color, first_gear, second_gear;
    sint32 track, first_car, second_car, first_transmission, second_transmission;
    FUNCTION_MARKER(0x80012EEC, "GTOS.EXE");
    mode = arcade_selection.mode;
    level = arcade_selection.level;
    arcade_status.launch.run_mode = (uint8)mode;
    arcade_status.launch.race = (uint8)level;
    track = (sint8)arcade_selection.track;
    track_name = arcade_track(mode, track)->code;
    arcade_status.launch.event = (uint8)arcade_course_find(track_name);
    first_car = arcade_car_index(((sint8)arcade_selection.players[0].category), ((sint8)arcade_selection.players[0].car));
    category = ((sint8)arcade_selection.players[1].category);
    selected = ((sint8)arcade_selection.players[1].car);
    arcade_status.launch.choices.arcade[0].car_id = (uint16)first_car;
    second_car = arcade_car_index(category, selected);
    first_index = arcade_status.launch.choices.arcade[0].car_id;
    arcade_status.launch.choices.arcade[1].car_id = (uint16)second_car;
    printf("1p machine <%s>\n", arcade_model_title(first_index));
    first_color = arcade_selection.players[0].color;
    second_color = arcade_selection.players[1].color;
    first_gear = arcade_selection.players[0].model_variant;
    second_gear = arcade_selection.players[1].model_variant;
    arcade_status.launch.choices.arcade[0].variant = (uint8)first_color;
    first_transmission = (sint8)arcade_selection.players[0].transmission;
    arcade_status.launch.choices.arcade[1].variant = (uint8)second_color;
    second_transmission = (sint8)arcade_selection.players[1].transmission;
    arcade_status.launch.choices.arcade[0].model_variant = (uint8)first_gear;
    arcade_status.launch.choices.arcade[1].model_variant = (uint8)second_gear;
    arcade_status.launch.choices.arcade[0].transmission = (uint8)(first_transmission != 0);
    arcade_status.launch.choices.arcade[1].transmission = (uint8)(second_transmission != 0);
}

uint32 arcade_mode_music_poll(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80019AB4, "GTOS.EXE");
    if ((sint8)arcade_selection.mode_resource != 1)
        return 1;
    result = arcade_music_stop_state();
    if (result)
        return result;
    arcade_music_restart();
    return printf("restart xa\n");
}

/* previews use prepared videos and only need the original base sector */
sint32 arcade_video_location(void)
{
    const DISC_FILE *stream = disc_find_path("stream.dat");
    if (!stream)
    {
        game_failure("stream.dat location", 0);
    }
    arcade_file_error = 0;
    arcade_selection.video_sector = stream->sector;
    return stream->sector;
}

/* native music metadata uses the existing configuration resolver */
uint32 arcade_music_location(void)
{
    const char *path;
    uint32 sector;
    spu_control_bit(1);
    if (!system_catalog.music_count)
    {
        return 0;
    }
    path = arcade_setting("music.file");
    if (!path)
    {
        arcade_file_error = 2;
    }
    if (!path || file_location(path, &sector))
    {
        game_failure("music.file", 0x80029D78);
        abort();
    }
    arcade_stream.music_sector = sector;
    return sector;
}

/* keep the existing native bootstrap interface */
void music_location_init(void)
{
    arcade_music_location();
}

void arcade_resources_init(void)
{
    arcade_status.launch.run_mode = (uint8)0;
    arcade_controls_initialize(&arcade_status.profile.options.controls[0]);
    arcade_controls_initialize(&arcade_status.profile.options.controls[1]);
    arcade_catalog_load();
    arcade_video_location();
}

ARCADE_LISTS arcade_lists;
ARCADE_ICONS arcade_icons;

void arcade_lists_init(void)
{
    arcade_icons = (ARCADE_ICONS){
        .makers = {{31, 0x7C3E1888u, 120, 24}, {31, 0x7C3F3000u, 160, 24}, {31, 0x7C7C4800u, 112, 24}, {31, 0x7C7D6000u, 160, 24}, {31, 0x7C7E7800u, 232, 24}, {31, 0x7C7F9000u, 216, 24}, {31, 0x7C3D1800u, 136, 24}, {31, 0x7C3C0000u, 168, 24}, {31, 0x7CBC4870u, 144, 24}, {31, 0x7CBE30A0u, 96, 24}, {31, 0x7CBDA800u, 152, 24}, {31, 0x7CBFC000u, 160, 24}, {31, 0x7CFCD800u, 120, 24}},
        .courses = {{31, 0x7E3D60F0u, 16, 16}, {31, 0x7E3E70F0u, 16, 16}, {31, 0x7E3F80E8u, 16, 16}, {31, 0x7E7CD0A0u, 16, 16}, {31, 0x7E7DD0B0u, 16, 16}, {31, 0x7E7ED0C0u, 16, 16}, {31, 0x7E7FD0D0u, 16, 16}, {31, 0x7EBCD0E0u, 16, 16}},
        .induction = {{31, 0x7DBE00A8u, 88, 16}, {31, 0x7DBF60A0u, 40, 24}, {31, 0x7DFC60C8u, 40, 24}},
        .badges = {{31, 0x7DFDA898u, 48, 16}, {31, 0x7DFEB0C8u, 48, 16}, {31, 0x7DFFC0A0u, 48, 16}, {31, 0x7E3CC0D0u, 48, 16}},
        .cars = {{30, 0x7FF80000u, 256, 48}, {30, 0x7FF93000u, 256, 48}, {30, 0x7FFA6000u, 256, 48}, {30, 0x7FFB9000u, 256, 48}},
        .headings = {{25, 0x7C250080u, 128, 13}, {25, 0x7C240000u, 128, 13}, {25, 0x7C270D80u, 128, 13}, {25, 0x7C641A00u, 128, 13}, {25, 0x7C651A80u, 128, 13}, {25, 0x7C662700u, 128, 13}},
        .medals = {{25, 0x7CA42790u, 16, 16}, {25, 0x7CA527A0u, 16, 16}, {25, 0x7C672780u, 16, 16}},
        .frames = {{25, 0x7CA627B0u, 48, 12}, {25, 0x7CA727E0u, 24, 32}},
        .events = {{25, 0x7CE43400u, 56, 24}, {25, 0x7CE53438u, 56, 24}, {25, 0x7CE63770u, 56, 24}, {25, 0x7CE737A8u, 56, 24}, {25, 0x7D244C00u, 56, 24}, {25, 0x7D254C38u, 56, 24}, {25, 0x7D264F70u, 56, 24}, {25, 0x7D274FA8u, 56, 24}},
        .rewards = {{25, 0x7D646400u, 56, 24}, {25, 0x7D656438u, 56, 24}, {25, 0x7D666770u, 56, 24}, {25, 0x7D6767A8u, 56, 24}},
        .buttons = {{25, 0x7DA447E0u, 16, 16}, {25, 0x7DA547F0u, 16, 16}, {25, 0x7DA657E0u, 16, 16}, {25, 0x7DA757F0u, 16, 16}, {25, 0x7DE467E0u, 16, 16}, {25, 0x7DE567F0u, 16, 16}, {25, 0x7DE677E0u, 32, 16}, {25, 0x7DE77C00u, 32, 16}, {25, 0x7E247C20u, 32, 16}, {25, 0x7E257C40u, 32, 16}, {25, 0x7E267F60u, 32, 16}, {25, 0x7E277F80u, 32, 16}, {25, 0x7E647FA0u, 32, 16}, {25, 0x7E657FC0u, 32, 16}, {25, 0x7E6687E0u, 32, 16}, {25, 0x7E678C00u, 32, 16}, {25, 0x7EA48C20u, 32, 16}, {25, 0x7EA58C40u, 32, 16}, {25, 0x7EA68F60u, 16, 16}, {25, 0x7EA78F70u, 16, 16}, {25, 0x7EE48F80u, 16, 16}, {25, 0x7EE58F90u, 16, 16}, {25, 0x7EE68FA0u, 16, 16}, {25, 0x7EE78FB0u, 16, 16}, {25, 0x7F248FC0u, 32, 16}, {25, 0x7F259C00u, 64, 40}, {25, 0x7F269F40u, 64, 40}, {25, 0x7F279F80u, 64, 40}, {25, 0x7F6497E0u, 32, 16}, {25, 0x7F659FC0u, 32, 16}, {25, 0x7F66A7E0u, 32, 16}, {25, 0x7F67AFC0u, 32, 16}, {25, 0x7FA4B7E0u, 12, 12}, {25, 0x7FA527F8u, 8, 6}},
        .spinner = {{31, 0x7CFD90D8u, 32, 32}},
    };
    arcade_lists = (ARCADE_LISTS){
        .tracks = {8,
                   256, 16,
                   {
                       {2, &arcade_icons.courses[0], 0, arcade_strings.high_speed},
                       {2, &arcade_icons.courses[1], 0, arcade_strings.mountain},
                       {2, &arcade_icons.courses[2], 0, arcade_strings.east_section},
                       {2, &arcade_icons.courses[3], 0, arcade_strings.clubman_five},
                       {2, &arcade_icons.courses[4], 0, arcade_strings.autumn_ring},
                       {2, &arcade_icons.courses[5], 0, arcade_strings.forest},
                       {2, &arcade_icons.courses[6], 0, arcade_strings.special_five},
                       {2, &arcade_icons.courses[7], 0, arcade_strings.grand_valley},
                   }      },
        .short_tracks = {3,
                   256, 16,
                   {
                             {2, &arcade_icons.courses[0], 0, arcade_strings.clubman_five},
                             {2, &arcade_icons.courses[1], 0, arcade_strings.special_five},
                             {2, &arcade_icons.courses[2], 0, arcade_strings.special_eleven},
                         }},
        .cars = {4,
                   256, 48,
                   {
                     {1, 0x00000000, 0x00000000},
                     {1, 0x00000000, 0x00000000},
                     {1, 0x00000000, 0x00000000},
                     {1, 0x00000000, 0x00000000},
                 }        },
        .first_cars = {4,
                   128, 24,
                   {
                           {0, 0x00000000, 0x00000040},
                           {0, 0x00000000, 0x00000040},
                           {0, 0x00000000, 0x00000040},
                           {0, 0x00000000, 0x00000040},
                       }  },
        .second_cars = {4,
                   128, 24,
                   {
                            {0, 0x00000000, 0x00000040},
                            {0, 0x00000000, 0x00000040},
                            {0, 0x00000000, 0x00000040},
                            {0, 0x00000000, 0x00000040},
                        } },
        .controls = {5,
                   240, 48,
                   {
                         {3, 0x00000000, 0x00000000},
                         {3, 0x00000000, 0x00000000},
                         {3, 0x00000000, 0x00000000},
                         {3, 0x00000000, 0x00000000},
                         {3, 0x00000000, 0x00000000},
                     }    },
    };
}

void arcade_input_reset(void)
{
    arcade_pad_reset(&arcade_intro_pad);
}

static uint32 input_poll_at(PAD_STATE *state, uint32 port)
{
    xport_poll();
    uint32 pad_bits = PadRead(port);
    uint32 current = (pad_bits & 255) << 8 | pad_bits >> 8 & 255;
    controller_buttons_update(state, current);
    pad_repeat(state, current, controller_repeat);
    return state->pressed;
}

uint32 input_poll(void)
{
    return input_poll_at(&arcade_intro_pad, 0);
}

TITLE_MENU title_menu;
const PSX_RECT title_regions[4] = {
    {168, 336, 336, 40},
    {504, 336, 336, 40},
    {168, 376, 336, 40},
    {504, 376, 336, 40},
};

uint32 title_assets_load(void)
{
    FUNCTION_MARKER(0x800111C4, "GTOS.EXE");
    static const uint8 entries[4][2][6] = {
        {{12, 12, 12, 12, 12, 12}, {15, 15, 15, 15, 15, 15}},
        {{18, 22, 19, 20, 22, 21}, {23, 27, 24, 25, 27, 26}},
        {{28, 28, 28, 28, 28, 28}, {30, 30, 30, 30, 30, 30}},
        {{35, 35, 35, 32, 33, 34}, {39, 39, 39, 36, 37, 38}},
    };
    const DISC_FILE *file = disc_find_path("TITLE.DAT");
    size_t bytes = 0;
    if (!file || file->bytes < 496)
        game_failure("title archive", 0);
    uint8 *data = calloc(1, file->bytes + 4);
    if (!data || !xport_file_read(file->path, data, file->bytes, &bytes) || bytes != file->bytes || data[14] != 40 || data[15] != 0)
        game_failure("title directory", file->bytes);
    ARCHIVE_TABLE table = {.data = data + 16, .entries = 40, .file_size = file->bytes};
    for (uint32 index = 0; index < 12; ++index)
    {
        PSX_RECT rect = {240 * (index & 3), 160 * (index >> 2), 160, 160};
        title_upload(&table, index, &rect);
    }
    for (uint32 index = 0; index < 4; ++index)
    {
        PSX_RECT region = title_regions[index];
        PSX_RECT rect = {region.x, region.y, 224, 40};
        for (sint32 state = 1; state >= 0; --state)
        {
            uint8 language = arcade_status.language;
            if (language >= 6)
                game_failure("title language", language);
            title_upload(&table, entries[index][state][language], &rect);
            StoreImage(&region, title_menu.pixels[index + 4 * state]);
            DrawSync(0);
        }
    }
    free(data);
    return 0;
}

uint32 title_input(void)
{
    uint32 blink, pressed, direction, remaining;
    FUNCTION_MARKER(0x800114DC, "GTOS.EXE");
    pad_poll_ports();
    blink = title_menu.blink + 1;
    title_menu.blink = blink;
    if ((sint32)blink >= 12)
        title_menu.blink = 0;
    pressed = arcade_intro_poll();
    if (pressed)
        title_menu.remaining = 1800;
    direction = pressed & 0xF0;
    if (direction == 16 || direction == 64)
    {
        arcade_effect_play(0);
        title_menu.selection ^= 2;
    }
    else if (direction == 32 || direction == 128)
    {
        arcade_effect_play(0);
        title_menu.selection ^= 1;
    }
    else if (!direction && pressed & 0x6008)
    {
        title_menu.finished = 1;
        arcade_effect_play(4);
        title_draw(1u << (title_menu.selection & 31));
    }
    remaining = title_menu.remaining - 1;
    title_menu.remaining = remaining;
    if (!remaining)
    {
        title_draw(0);
        title_menu.finished = 1;
        return 1;
    }
    return remaining;
}

static sint32 title_step(void)
{
    title_input();
    sint32 result = title_finished();
    if (!result)
        title_blink();
    return result;
}

uint32 title_run(void)
{
    FRAME_SCENE scene = {.step = title_step};
    uint32 result;
    FUNCTION_MARKER(0x80011644, "GTOS.EXE");
    for (;;)
    {
        arcade_tables_bind();
        arcade_packets_bind();
        arcade_display_init(22);
        arcade_frame_interval(1);
        render_layers.arcade_title = (ORDERING_LAYER){.priority = 0, .count = 32};
        arcade_layer_insert(&render_layers.arcade_title);
        VSync(0);
        arcade_display_mask_set(0);
        title_menu.pixels = malloc(8 * sizeof(*title_menu.pixels));
        if (!title_menu.pixels)
            game_failure("title pixels", 8);
        title_assets_load();
        arcade_intro_reset();
        title_menu.selection = 0;
        title_menu.blink = 0;
        title_menu.remaining = 1800;
        title_menu.finished = 0;
        arcade_status.flags[1] = 0;
        arcade_scene_run(&scene);
        free(title_menu.pixels);
        title_menu.pixels = NULL;
        result = title_menu.remaining;
        if (result)
            break;
        arcade_demo_next();
        arcade_intro_play();
    }
    return result;
}

sint32 arcade_menu_push(ARCADE_PAGE *descriptor)
{
    sint32 previous;
    FUNCTION_MARKER(0x80013C00, "GTOS.EXE");
    previous = arcade_navigation.depth;
    if (previous >= 15)
        return -1;
    return menu_push_tail((MENU_PAGE_REF){.arcade = descriptor}, &arcade_navigation, previous);
}

sint32 arcade_mode_input(void)
{
    ARCADE_PAGE *page;
    sint32 selected;
    FUNCTION_MARKER(0x80019BA8, "GTOS.EXE");
    arcade_mode_music_poll();
    if (!arcade_navigation.enabled)
        return 0;
    selected = arcade_selector_input(&arcade_selectors.mode, &arcade_pads[0]);
    if (selected == -1)
        return 0;
    if (selected == -2)
    {
        arcade_mode_music_stop();
        arcade_ui_effect_play(2);
        return 1;
    }
    if (selected >= 0 && selected < 4)
    {
        switch (selected)
        {
            case 0:
                page = &arcade_pages.race;
                break;
            case 1:
                page = &arcade_pages.manufacturer;
                break;
            case 2:
                page = &arcade_pages.two_players;
                break;
            default:
                page = &arcade_pages.bonus;
                break;
        }
        arcade_ui_effect_play(4);
        arcade_selection.mode = (uint8)(selected == 3 ? 6 : selected);
        arcade_menu_push(page);
        if (selected < 3)
            arcade_palette_select(selected);
        arcade_selection.previous_mode = (uint8)selected;
        return 3;
    }
    if (selected == 4 || selected == 5)
    {
        if (selected == 5)
            arcade_selection.save_profile = 1;
        arcade_ui_effect_play(4);
        if (selected == 4)
            arcade_selection.save_profile = 0;
        if (profile_action(selected == 4) <= 0)
            arcade_ui_effect_play(6);
        return 4;
    }
    arcade_ui_effect_play(6);
    return 0;
}

sint32 arcade_sequence_play(sint32 index)
{
    FUNCTION_MARKER(0x80012654, "GTOS.EXE");
    printf("start midi %d.\n", index);
    if (arcade_selection.sequence_active)
        sequence_stop(&menu_audio.sequence);
    MENU_READER archive = {arcade_sequence_data, arcade_sequence_data + sizeof(arcade_sequence_data)};
    SEQUENCE_SOURCE data = sequence_relocate(archive, index);
    sequence_initialize(&menu_audio.sequence, &data, &arcade_music_bank);
    sequence_start(&menu_audio.sequence);
    arcade_selection.sequence_active = 1;
    return printf("start midi %d.\n", index);
}

sint32 arcade_manufacturer_input(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x8001A084, "GTOS.EXE");
    if (!arcade_navigation.enabled)
        return 0;
    selected = arcade_selector_input(&arcade_selectors.maker, &arcade_pads[0]);
    if (selected == -2)
    {
        arcade_sequence_stop();
        arcade_ui_effect_play(2);
        return 1;
    }
    if (selected == -1)
        return 0;
    arcade_ui_effect_play(4);
    arcade_selection.players[0].category = (uint8)selected;
    arcade_menu_push(&arcade_pages.car);
    if ((uint32)selected >= 10)
        game_failure("arcade category", (uint32)selected);
    arcade_lists.cars.count = arcade_category_count[selected];
    return 3;
}

sint32 arcade_makers_open(void)
{
    uint32 completed;
    FUNCTION_MARKER(0x8001A290, "GTOS.EXE");
    arcade_mode_music_stop();
    if (!arcade_status.language)
        arcade_selectors.maker.rows[1].flags = 8;
    completed = arcade_bonus_unlock_count_get();
    if (completed > 4)
        game_failure("manufacturer unlocks", completed);
    arcade_selectors.maker.count = completed + 6;
    arcade_sequence_play(1);
    menu_selector_reset(&arcade_selectors.maker);
    return 0;
}

void arcade_load_reset(void)
{
    FUNCTION_MARKER(0x80019924, "GTOS.EXE");
    arcade_load_cancel();
    arcade_selection.owner = 0;
    return;
}

uint32 arcade_request_cars(uint32 player)
{
    sint32 category;
    FUNCTION_MARKER(0x800197E4, "GTOS.EXE");
    category = (sint8)arcade_selection.players[player].category;
    arcade_selection.players[player].load_stage = 1;
    return arcade_car_buffers(category, player);
}

uint32 arcade_single_car_initialize(uint32 unlocked)
{
    sint32 category, count, selected;
    FUNCTION_MARKER(0x8001AA34, "GTOS.EXE");
    if (!unlocked)
    {
        arcade_selection.alternate_logos = 1;
    }
    category = (sint8)arcade_selection.players[0].category;
    arcade_selection.players[0].phase = 1;
    count = arcade_variant_count_get(category, 0);
    arcade_selection.players[0].variant_count = (uint8)count;
    selected = arcade_default_variant((sint8)count, 0, 0);
    arcade_selection.players[0].variant_cursor = (uint8)selected;
    arcade_selection.players[0].rotation = 3584;
    menu_parameter_selector_reset(&arcade_lists.cars);
    arcade_ratings_init(arcade_selection.players[0].ratings, ((sint8)arcade_selection.players[0].category));
    category = (sint8)arcade_selection.players[0].category;
    selected = (sint8)arcade_lists.cars.selected;
    arcade_selection.players[0].logo_slot = 0;
    arcade_car_logo_load(category, selected, 0);
    arcade_car_logo_bind(&arcade_lists.cars, arcade_selection.players[0].ratings, ((sint8)arcade_lists.cars.selected), 0);
    arcade_load_reset();
    arcade_request_cars(0);
    arcade_car_change(0, 0);
    return 0;
}

sint32 arcade_choice_input(MENU_CHOICE *list, const PAD_STATE *input)
{
    uint32 directions;
    sint32 result = -1;
    FUNCTION_MARKER(0x8001F24C, "GTOS.EXE");
    if (list->step > 0)
        return -1;
    directions = input->pressed | input->repeated;
    if (directions & 128)
    {
        arcade_effect_mix(0, 0x4000, 64, 0);
        list->selected = 0;
    }
    if (directions & 32)
    {
        arcade_effect_mix(0, 0x4000, 64, 0);
        list->selected = 1;
    }
    if (input->pressed & 0x6000)
        result = list->selected;
    if (input->pressed & 0x9000)
        result = -2;
    return result;
}

sint32 arcade_list_input(MENU_LIST *list, const PAD_STATE *input)
{
    uint32 selected, layout, directions, back, forward;
    FUNCTION_MARKER(0x80023D98, "GTOS.EXE");
    layout = list->layout & 31;
    selected = list->selected;
    if (list->motion)
    {
        uint8 tick = (uint8)(list->tick + 1);
        list->tick = tick;
        if ((sint8)tick >= 12)
        {
            list->motion = 0;
            list->tick = 0;
        }
        return -1;
    }
    list->previous = (uint8)selected;
    if (input->pressed & 0x6000)
        return (sint8)selected;
    if (input->pressed & 0x9000)
        return -2;
    directions = input->pressed | input->repeated;
    back = directions & (layout == 1 ? 16 : 128);
    forward = directions & (layout == 1 ? 64 : 32);
    if (back && forward)
        return -1;
    if (back)
    {
        arcade_effect_mix(1, 0x4000, 64, 0);
        if (layout < 2)
            list->motion = layout == 1 ? 3 : 1;
        do
        {
            --selected;
            if ((sint8)selected < 0)
                selected = list->count - 1;
        } while (list->items[selected].flags & 64);
    }
    else if (forward)
    {
        arcade_effect_mix(1, 0x4000, 64, 0);
        if (layout < 2)
        {
            list->motion = layout == 1 ? 4 : 2;
            list->tick = 0;
        }
        do
        {
            ++selected;
            if ((sint8)selected >= (sint8)list->count)
                selected = 0;
        } while (list->items[selected].flags & 64);
    }
    {
        sint32 previous = (sint8)list->previous;
        list->selected = selected;
        return previous == (sint8)selected ? -1 : -3;
    }
}

sint32 arcade_read_part(sint32 index, uint8 *destination)
{
    sint32 state = (sint8)arcade_selection.read_state;
    if (state == 1)
    {
        FILE *file = NULL;
        uint32 offset, bytes;
        size_t received = 0;
        uint32 error = 0;
        file = xport_fopen("DATA/CARCADE.DAT", "rb");
        if (!file)
            return -1;
        ARCHIVE_SECTION entry = archive_section(&arcade_selection.directory, index);
        offset = entry.offset & 0xFFFFF800;
        bytes = entry.compressed_size + 3 & ~3;
        if (offset > LONG_MAX || fseek(file, offset, SEEK_SET))
            error = 1;
        else
        {
            if (bytes > 16384 || entry.offset & 2047)
                game_failure("arcade packed car extent", index);
            received = xport_fread(destination, 1, bytes, file);
            memset(destination + bytes, 0, 4);
            if (received != bytes)
                error = 1;
        }
        fclose(file);
        /* Native file completion replaces guest CD command execution */
        arcade_stream.pending = (uint8)error;
        arcade_stream.state = (uint8)0;
        arcade_selection.read_state = 2;
        return 2;
    }
    if (state == 2)
    {
        if (arcade_stream.state)
            return 3;
        arcade_selection.read_state = 3;
        if (arcade_stream.pending)
        {
            arcade_selection.read_state = 1;
            return 1;
        }
        return 3;
    }
    return 2;
}

uint32 arcade_load_pairs(sint32 category, uint32 player)
{
    sint32 state, part, pair;
    uint32 index;
    FUNCTION_MARKER(0x8001881C, "GTOS.EXE");
    state = (sint8)arcade_selection.read_state;
    if (state < 3)
    {
        if (state < 0)
            return 0;
        if (!state)
            arcade_selection.read_state = 1;
        part = (sint8)arcade_selection.part;
        if (part == 0 || part == 1)
        {
            pair = arcade_selection.pair;
            if ((uint32)category >= 10 || pair >= 4 || player >= 2)
                game_failure("arcade car pair", pair);
            index = arcade_category_base[category] + 2u * pair + part;
            ARCADE_CAR_PAIR *row = &arcade_selection.players[player].pairs[pair];
            arcade_read_part(index, part ? row->model : row->texture);
        }
        return 0;
    }
    if (state != 3)
        return 0;
    part = (sint8)arcade_selection.part;
    arcade_selection.read_state = 0;
    if (!part)
    {
        arcade_selection.part = 1;
    }
    else if (part == 1)
    {
        pair = (sint8)arcade_selection.pair;
        if ((uint32)pair >= 4 || player >= 2)
            game_failure("arcade completion", pair);
        arcade_selection.players[player].pairs[pair].loaded = 1;
        index = arcade_selection.pair;
        arcade_selection.part = 0;
        arcade_selection.pair = (uint8)(index + 1);
    }
    if ((sint8)arcade_selection.pair < 4)
        return 0;
    arcade_selection.busy = 0;
    return 1;
}

uint32 arcade_player_load(uint32 player)
{
    sint32 owner;
    FUNCTION_MARKER(0x80019824, "GTOS.EXE");
    if ((sint8)arcade_selection.players[player].load_stage != 1)
        return 0;
    owner = (sint8)arcade_selection.owner;
    if ((uint32)owner == player + 1)
    {
        if (arcade_load_pairs((sint8)arcade_selection.players[player].category, player) == 1)
        {
            arcade_selection.owner = 0;
            arcade_selection.players[player].load_stage = 2;
            return 1;
        }
    }
    else if (!owner)
    {
        arcade_selection.owner = (uint8)(player + 1);
        arcade_load_begin();
    }
    return 0;
}

uint32 arcade_car_unpack(sint32 category, sint32 choice, uint32 player)
{
    static uint32 textures[2][41056 / 4], sizes[2];
    sint32 group, stage;
    uint32 page;
    sint32 palette;
    FUNCTION_MARKER(0x80018274, "GTOS.EXE");
    static const uint8 groups[10][4] = {
        {2, 3, 0, 1},
        {2, 3, 1, 0},
        {0, 1, 2, 3},
        {2, 0, 1, 3},
        {0, 1, 0, 0},
        {1, 2, 3, 0},
        {3, 0, 1, 2},
        {0, 3, 1, 2},
        {0, 1, 2, 0},
        {0, 1, 2, 0},
    };
    if ((uint32)category >= 10 || (uint32)choice >= 4 || player >= 2)
    {
        game_failure("arcade model choice", (uint32)choice);
    }
    group = groups[category][choice];
    const ARCADE_CAR_PAIR *row = &arcade_selection.players[player].pairs[group];
    if (!row->loaded)
    {
        arcade_selection.players[player].model_ready = 0;
        return 0;
    }
    stage = (sint8)arcade_selection.players[player].unpack_stage;
    switch (stage)
    {
        case 0:
            arcade_selection.players[player].unpack_stage = 1;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            arcade_selection.players[player].unpack_stage = (uint8)(arcade_selection.players[player].unpack_stage + 1);
            break;
        case 5:
            if ((arcade_navigation.blink_frame & 1) != (player != 0))
                break;
            sizes[player] = row->texture_bytes;
            lz_decode((uint8 *)textures[player], sizeof(textures[player]), row->texture, 16388, sizes[player]);
            arcade_selection.players[player].unpack_stage = 6;
            break;
        case 6:
            if ((arcade_navigation.blink_frame & 1) != (player != 0))
                break;
            page = player ? 23 : 21;
            palette = player ? 32 : 24;
            CAR_TEXTURE texture = car_texture_view((uint8 *)textures[player], sizes[player]);
            texture_page_upload(&texture, page);
            for (uint32 i = 0; i < texture.colors; ++i)
            {
                texture_palette_upload(&texture, palette | (256 + 4 * i) << 6, i);
            }
            arcade_selection.players[player].unpack_stage = 7;
            break;
        case 7:
            if ((arcade_navigation.blink_frame & 1) != (player != 0))
                break;
            page = player ? 23 : 21;
            lz_decode((uint8 *)car_models[player].file, sizeof(car_models[player].file), row->model, 16388, row->model_bytes);
            arcade_selection.players[player].unpack_stage = 8;
            arcade_model_bind(&car_models[player], row->model_bytes, page);
            break;
    }
    arcade_selection.players[player].model_ready = 1;
    return 1;
}

sint32 arcade_single_car_input(void)
{
    uint32 pressed, phase, car;
    sint32 mode, selected, category, choice, count;
    FUNCTION_MARKER(0x8001A2F8, "GTOS.EXE");
    arcade_spinner_next();
    arcade_player_load(0);
    arcade_car_unpack(((sint8)arcade_selection.players[0].category), ((sint8)arcade_lists.cars.selected), 0);
    if (!arcade_navigation.enabled)
        return 0;
    mode = (sint8)arcade_selection.players[0].phase;
    if (mode == 1)
    {
        selected = arcade_list_input(&arcade_lists.cars, &arcade_pads[0]);
        if (selected == -2)
        {
            arcade_ui_effect_play(2);
            arcade_load_reset();
            arcade_player_cancel(0);
            return 1;
        }
        if (selected == -1)
        {
            pressed = arcade_pads[0].pressed;
            choice = (sint8)arcade_selection.players[0].variant_cursor;
            if (pressed & 16)
            {
                --choice;
                if (choice < 0)
                    choice = (sint8)arcade_selection.players[0].variant_count - 1;
            }
            if (pressed & 64)
            {
                count = (sint8)arcade_selection.players[0].variant_count;
                ++choice;
                if (choice >= count)
                    choice = 0;
            }
            if (choice != (sint8)arcade_selection.players[0].variant_cursor)
                arcade_ui_effect_play(0);
            arcade_selection.players[0].variant_cursor = (uint8)choice;
            return 0;
        }
        if (selected == -3)
        {
            choice = (sint8)arcade_lists.cars.selected;
            category = (sint8)arcade_selection.players[0].category;
            phase = arcade_selection.players[0].logo_slot ^ 1;
            arcade_selection.players[0].logo_slot = (uint8)phase;
            arcade_car_logo_load(category, choice, ((sint8)phase));
            arcade_car_logo_bind(&arcade_lists.cars, arcade_selection.players[0].ratings, choice, ((sint8)arcade_selection.players[0].logo_slot));
            arcade_car_change(choice, 0);
            count = arcade_variant_count_get(((sint8)arcade_selection.players[0].category), choice);
            arcade_selection.players[0].variant_count = (uint8)count;
            selected = arcade_default_variant((sint8)count, choice, 0);
            arcade_selection.players[0].variant_cursor = (uint8)selected;
            arcade_selection.players[0].rotation = 3584;
            return 0;
        }
        arcade_ui_effect_play(5);
        car = arcade_selection.players[0].variant_cursor;
        arcade_selection.players[0].car = (uint8)selected;
        arcade_selection.players[1].car = (uint8)selected;
        arcade_selection.players[0].phase = 2;
        arcade_selection.players[0].model_variant = (uint8)car;
        choice_enter_left(&arcade_choices.style[0]);
        return 0;
    }
    if (mode == 2)
    {
        selected = arcade_choice_input(&arcade_choices.style[0], &arcade_pads[0]);
        if (selected == -2)
        {
            arcade_ui_effect_play(3);
            arcade_selection.players[0].phase = 1;
        }
        else if (selected != -1)
        {
            arcade_ui_effect_play(5);
            arcade_selection.players[0].transmission = (uint8)selected;
            arcade_selection.players[1].transmission = (uint8)selected;
            arcade_selection.players[0].phase = 24;
            choice_enter_left(&arcade_choices.transmission[0]);
        }
        return 0;
    }
    if (mode == 24)
    {
        selected = arcade_choice_input(&arcade_choices.transmission[0], &arcade_pads[0]);
        if (selected == -2)
        {
            arcade_ui_effect_play(3);
            arcade_selection.players[0].phase = 2;
            choice_resume(&arcade_choices.style[0]);
        }
        else if (selected != -1)
        {
            arcade_ui_effect_play(4);
            arcade_load_reset();
            arcade_request_cars(0);
            arcade_car_change(((sint8)arcade_lists.cars.selected), 0);
            arcade_selection.players[0].color = (uint8)selected;
            arcade_selection.players[1].color = (uint8)selected;
            arcade_menu_push(&arcade_pages.course);
            return 3;
        }
    }
    return 0;
}

sint32 arcade_track_input(void)
{
    MENU_LIST *list = &arcade_lists.tracks;
    uint32 mode = (sint8)arcade_selection.mode;
    uint32 label = 36;
    sint32 selected;
    FUNCTION_MARKER(0x8001AB7C, "GTOS.EXE");
    if (mode == 6)
    {
        list = &arcade_lists.short_tracks;
        label = 44;
    }
    arcade_track_preview_tick();
    if (!arcade_navigation.enabled)
        return 0;
    selected = arcade_list_input(list, &arcade_pads[0]);
    if (selected == -2)
    {
        arcade_track_preview_stop();
        arcade_ui_effect_play(2);
        return 1;
    }
    if (selected == -1)
        return 0;
    if (selected == -3)
    {
        uint32 index = (sint8)list->selected;
        arcade_track_logo_load(label + index);
        arcade_track_preview_stop();
        arcade_track_preview_request(arcade_track(mode, index)->preview);
        return 0;
    }
    arcade_track_preview_stop();
    arcade_ui_effect_play(4);
    arcade_selection.track = (uint8)selected;
    arcade_selection.command = 1;
    arcade_menu_push(&arcade_pages.exit_delay);
    arcade_sequence_stop();
    return 3;
}

sint32 arcade_mode_run(void)
{
    sint32 command;
    FUNCTION_MARKER(0x80013058, "GTOS.EXE");
    printf("arc main loop\n");
    arcade_selection.command = 0;
    arcade_next_page(&arcade_pages.mode);
    arcade_menu_bind_full(&arcade_pages.begin);
    arcade_bank_load();
    arcade_assets_load();
    arcade_music_location();
    arcade_cd_stop_wait(1);
    arcade_selection_scene_run();
    arcade_cd_stop_wait(1);
    printf("stoped music\n");
    command = (sint8)arcade_selection.command;
    if (command == 1)
    {
        arcade_race_choices();
        printf("com : race\n");
        return 0;
    }
    if (command == 2)
    {
        printf("com :ending\n");
        return 1;
    }
    if (!command)
        printf("com : exit\n");
    return -1;
}

uint32 arcade_demo_find(const char *name)
{
    FUNCTION_MARKER(0x80011918, "GTOS.EXE");
    uint32 entry;
    for (entry = 0; entry < demos.directory.count; ++entry)
    {
        if (!strncmp(demos.directory.entries[entry].name, name, 32))
            break;
    }
    if (entry == demos.directory.count)
    {
        printf("file <%s> not found.\n", name);
        return 0;
    }
    printf("found %d:<%s>\n", (sint32)entry, name);
    printf("sector : ");
    uint8 *payload = temp_acquire(18176);
    uint32 bytes = demo_read(entry, payload, arcade_replay_block);
    printf("\n");
    uint32 expected = demos.directory.entries[entry].checksum;
    if (data_checksum(payload, bytes) != expected)
    {
        temp_release(payload);
        printf("    edc error.\n");
        return 0;
    }
    printf("   edc <%d> ok.\n", (sint32)expected);
    arcade_replay_import(payload, bytes);
    temp_release(payload);
    return 1;
}

sint32 arcade_replay_block(const REPLAY_DIRECTORY *directory, uint32 entry, sint32 ordinal)
{
    FUNCTION_MARKER(0x80013A40, "GTOS.EXE");
    return race_replay_block(directory, entry, ordinal);
}

uint32 arcade_demo_next(void)
{
    FUNCTION_MARKER(0x800104C0, "GTOS.EXE");
    char name[32];
    demo_archive_load();
    uint8 demo = (uint8)(arcade_status.flags[0] + 1);
    arcade_status.flags[0] = demo;
    snprintf(name, sizeof(name), "Demo %d", demo);
    if (arcade_demo_find(name))
    {
        arcade_status.launch.exec_mode = 4;
        return arcade_program_exit(2);
    }
    arcade_status.flags[0] = 0;
    return 4;
}

void arcade_title_loop(void)
{
    uint32 selection, resume;
    sint32 result;
    FUNCTION_MARKER(0x800117A8, "GTOS.EXE");
    if (arcade_status.language == 6)
    {
        arcade_display_init(1);
        VSync(0);
        arcade_display_mask_set(0);
        arcade_buffers_apply();
        arcade_status.language = 0;
        language_select(1);
    }
    resume = arcade_status.flags[1];
    for (;;)
    {
        if (resume == 1)
            selection = 0;
        else if (resume == 2)
            selection = 1;
        else
        {
            title_run();
            selection = title_menu.selection;
        }
        resume = 0;
        if (selection == 0)
        {
            arcade_display_hide();
            arcade_status.flags[1] = 1;
            arcade_status.launch.exec_mode = arcade_status.flags[1];
            result = arcade_mode_run();
            if (!result)
                arcade_program_exit(0);
            else if (result == 1)
                arcade_program_exit(3);
        }
        else if (selection == 1)
        {
            arcade_display_hide();
            arcade_status.flags[1] = 2;
            arcade_replay_run();
        }
        else if (selection == 2)
        {
            arcade_program_exit(1);
        }
        else if (selection == 3)
        {
            arcade_display_hide();
            arcade_options_run();
        }
    }
}

static uint32 arcade_main(void)
{
    /* Resume native callbacks disabled by GTMAIN shutdown */
    ResetCallbackPSX();
    if (!CdInit())
        game_failure("arcade CD initialization", 0);
    arcade_sound_init();
    /* Guest BIOS card driver setup is skipped for the native build */
    arcade_pad_start();
    if (ResetGraph(0) < 0)
        game_failure("arcade graphics startup", 0x80046210);
    mdec_reset(0);
    InitGeom();
    arcade_vblank_init(1);
    arcade_events_start();
    program_status_read(&arcade_status);
    arcade_frame.audio = (VBLANK_NODE){.invoke = arcade_sound_tick, .priority = 0xFFFFFFFF};
    arcade_vblank_insert(&arcade_frame.audio);
    sequences_initialize();
    voice_rate_set(60);
    sequence_rate_set(60);
    reverb_preset_set(4, 0, 0);
    reverb_enable(1);
    arcade_volume_apply();
    arcade_resources_init();
    arcade_sound_bank_load();
    music_location_init();
    spu_control_bit(1);
    if (!arcade_status.initialized)
    {
        arcade_status.initialized = 1;
        arcade_intro_delay();
        arcade_intro_play();
    }
    reverb_depth_set(10922, 10922);
    arcade_title_loop();
    return 0;
}

sint32 arcade_shutdown(void)
{
    FUNCTION_MARKER(0x80010408, "GTOS.EXE");
    arcade_events_close();
    bios_card_stop();
    arcade_controllers_stop();
    arcade_voices_shutdown();
    arcade_vblank_stop();
    return StopCallback();
}

uint32 arcade_program_exit(uint32 mode)
{
    static const GAME_PROGRAM programs[] = {PROGRAM_RACE, PROGRAM_MENU, PROGRAM_RACE, PROGRAM_ENDING, PROGRAM_ARCADE};
    FUNCTION_MARKER(0x80010450, "GTOS.EXE");
    if (mode >= 5)
        game_failure("program index", mode);
    arcade_frame.clock = 0;
    program_status_upload(&arcade_status, arcade_frame.clock);
    arcade_shutdown();
    return program_switch(programs[mode]);
}

uint32 arcade_run(void)
{
    runtime_environment_reset();
    return arcade_main();
}
