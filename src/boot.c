#include <string.h>
#include <stdlib.h>

#include "boot.h"
#include "archive.h"
#include "game_state.h"
#include "menu_frames.h"
#include "race_program.h"
#include "game_services.h"
#include "psx_spu.h"
#include "frame.h"

uint32 arcade_catalog_load(void)
{
    FUNCTION_MARKER(0x80029B98, "GTOS.EXE");
    system_catalog_load();
    arcade_file_error = 0;
    return 1;
}

static PAD_STATE boot_pad;
static sint32 boot_port;

uint32 boot_license_targets(DRIVER_TIME *records, const uint32 *times)
{
    FUNCTION_MARKER(0x80010154, "SCUS_941.94");
    static const char labels[2][12] = {"G.T.GOLD", "G.T.SILVER"};
    for (uint32 index = 0; index < 2; ++index)
    {
        strcpy(records[index].name, labels[index]);
        records[index].time = times[index];
    }
    return 0;
}

uint32 boot_license_initialize(PROFILE_RESULTS *results)
{
    FUNCTION_MARKER(0x800101EC, "SCUS_941.94");
    static const uint32 times[3][8][2] = {
        {{34750, 35200}, {26400, 26700}, {28150, 28500},   {24800, 25500}, {23650, 24300}, {26350, 27000}, {25750, 26300},   {79500, 80500}  },
        {{32400, 33000}, {24760, 25200}, {42800, 43200},   {37400, 38300}, {30200, 30700}, {26150, 26500}, {29500, 31000},   {65600, 66000}  },
        {{63990, 65200}, {86350, 87000}, {117880, 119900}, {78630, 80500}, {80240, 81100}, {88540, 89500}, {126330, 130000}, {115428, 116600}},
    };
    for (uint32 group = 0; group < 3; ++group)
    {
        for (uint32 test = 0; test < 8; ++test)
        {
            boot_license_targets(results->license[group][test], times[group][test]);
        }
    }
    return 0;
}

uint32 boot_results_initialize(void)
{
    FUNCTION_MARKER(0x80010298, "SCUS_941.94");
    boot_license_initialize(&boot_status.profile.results);
    boot_playlist_initialize(&boot_status.playlists[0], 10);
    return boot_playlist_initialize(&boot_status.playlists[1], 10);
}

uint32 boot_pad_initialize(void)
{
    FUNCTION_MARKER(0x80010428, "SCUS_941.94");
    boot_pad_reset(&boot_pad);
    boot_port = -1;
    return 0xFFFFFFFF;
}

sint32 boot_pad_find(void)
{
    uint32 ports, index, kind;
    const uint8 *packet;
    FUNCTION_MARKER(0x8001045C, "SCUS_941.94");
    ports = pad_bus.present;
    for (index = 0; index < 8; ++index)
    {
        if (ports & 1u << index)
        {
            packet = pad_packet(index);
            kind = packet[1] & 0xF0;
            if (kind == 0x20 || kind == 0x40)
                return index;
        }
    }
    return -1;
}

PAD_STATE *boot_pad_poll(void)
{
    sint32 port;
    const uint8 *packet;
    FUNCTION_MARKER(0x80010500, "SCUS_941.94");
    port = boot_pad_find();
    if (port != boot_port)
        boot_pad_reset(&boot_pad);
    boot_port = port;
    if (port == -1)
        return 0;
    packet = pad_packet(port);
    boot_pad_decode(&boot_pad, packet);
    return &boot_pad;
}

uint32 boot_playlist_initialize(PLAYLIST *playlist, sint32 count)
{
    FUNCTION_MARKER(0x80010B70, "SCUS_941.94");
    if ((uint32)count > sizeof(playlist->tracks))
        game_failure("playlist size", count);
    playlist->index = 0;
    playlist->count = (uint8)count;
    return boot_playlist_shuffle(playlist->tracks, count);
}

void boot_pad_start(void)
{
    FUNCTION_MARKER(0x80012E80, "SCUS_941.94");
    pad_bus = (PAD_BUS){0};
    PadInitDirect(pad_bus.live[0], pad_bus.live[1]);
    xport_input_init();
    PadStartCom();
}

uint32 boot_playlist_shuffle(uint8 *destination, sint32 count)
{
    FUNCTION_MARKER(0x800117D8, "SCUS_941.94");
    return playlist_shuffle(destination, count);
}

uint32 boot_pad_decode(PAD_STATE *state, const uint8 *packet)
{
    FUNCTION_MARKER(0x800130D4, "SCUS_941.94");
    return pad_decode(state, packet, controller_buttons_clear, controller_buttons_update, controller_repeat);
}

sint32 boot_controls_initialize(RACE_CONTROLS *controls)
{
    FUNCTION_MARKER(0x80010B98, "SCUS_941.94");
    return frame_defaults(controls);
}

GAME_STATUS boot_status;

void boot_options_initialize(GAME_STATUS *status)
{
    memset(status, 0, sizeof(*status));
    status->magic = 0x47546F73;
    status->language = 6;
    RACE_OPTIONS *options = &status->profile.options;
    options->display[0] = 0xE1;
    options->display[1] = 0x0E;
    options->camera_scale = 214;
    options->camera = 2;
    options->music = 255;
    options->reverb = 255;
    options->arcade_laps = 1;
    options->versus_laps = 1;
    options->arcade.secondary = 1;
    options->simulation.secondary = 1;
    options->speed_unit = 1;
    boot_controls_initialize(&options->controls[0]);
    boot_controls_initialize(&options->controls[1]);
}

void boot_snapshot_seed(void)
{
    boot_options_initialize(&boot_status);
    /* native launch enters GTMAIN with the US locale already selected */
    boot_status.language = 0;
    boot_status.checksum = data_checksum((const uint8 *)&boot_status, 0xB398);
    if (!spu_upload(0x2000, &boot_status, sizeof(boot_status)))
        game_failure("Native boot GAMESTATUS upload", 0x2000);
}

void boot_packets_bind(void)
{
    FUNCTION_MARKER(0x800111EC, "SCUS_941.94");
    static uint32 packets[2 * 8192];
    packet_buffers_publish(&boot_frame, packets, 32768);
}

uint32 boot_display_init(uint32 mode)
{
    FUNCTION_MARKER(0x8001120C, "SCUS_941.94");
    return display_mode_init(mode, &boot_frame, 1);
}

uint32 boot_tables_clear(sint32 mode)
{
    FUNCTION_MARKER(0x80011C08, "SCUS_941.94");
    if (mode == 0)
        return boot_ordering_clear(boot_frame.display);
    if (mode == 1)
        return boot_ordering_clear(boot_frame.draw);
    if (mode == 2)
    {
        boot_ordering_clear(0);
        boot_ordering_clear(1);
        return 0;
    }
    return mode < 2 ? 1 : 2;
}

void boot_ordering_partition(void)
{
    FUNCTION_MARKER(0x80011CA4, "SCUS_941.94");
    ordering_partition(&boot_frame.ordering);
}

void boot_frame_interval(uint32 frames)
{
    FUNCTION_MARKER(0x80011424, "SCUS_941.94");
    boot_frame.interval = frames;
}

uint32 boot_background_set(uint32 clear, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80011434, "SCUS_941.94");
    return frame_background_draw(&boot_frame, clear, red, green, blue);
}

uint32 boot_layer_insert(ORDERING_LAYER *node)
{
    FUNCTION_MARKER(0x80011480, "SCUS_941.94");
    if (!ordering_node_insert(node, &boot_frame.ordering))
        return 0;
    boot_ordering_partition();
    return 1;
}

uint32 boot_pad_reset(PAD_STATE *state)
{
    FUNCTION_MARKER(0x80013034, "SCUS_941.94");
    return pad_reset(state, 30, 10);
}

uint32 boot_tables_prepare(sint32 mode)
{
    FUNCTION_MARKER(0x80011D1C, "SCUS_941.94");
    boot_tables_clear(mode);
    return boot_frame_packets_select(mode);
}

void boot_frame_swap(uint32 mode)
{
    uint32 display;
    FUNCTION_MARKER(0x80011D48, "SCUS_941.94");
    display = boot_frame.display;
    boot_frame.display = boot_frame.draw;
    boot_frame.draw = display;
    if (mode == 2)
        DrawSync(0);
    if (mode == 1 || mode == 2)
        boot_frame_wait();
    boot_buffers_apply();
    if (!boot_frame.visible)
        boot_display_mask_set(1);
}

void boot_frame_send(uint32 draw)
{
    FUNCTION_MARKER(0x80011DD0, "SCUS_941.94");
    boot_ordering_submit((draw ? boot_frame.draw : boot_frame.display));
}

void boot_buffers_apply(void)
{
    FUNCTION_MARKER(0x80012B10, "SCUS_941.94");
    boot_display_apply(0);
    boot_drawing_apply(1);
}

uint32 boot_frame_packets_select(uint32 draw)
{
    FUNCTION_MARKER(0x80012B38, "SCUS_941.94");
    return boot_packets_select(draw ? boot_frame.draw : boot_frame.display);
}

void boot_frame_wait(void)
{
    FUNCTION_MARKER(0x80012B78, "SCUS_941.94");
    frame_wait(boot_frame.interval);
}

void boot_display_mask_set(uint32 mode)
{
    FUNCTION_MARKER(0x80012BC4, "SCUS_941.94");
    boot_frame.visible = mode;
    SetDispMask(mode != 0);
}

void boot_ordering_submit(uint32 index)
{
    FUNCTION_MARKER(0x80012BEC, "SCUS_941.94");
    DrawOTag((uint32 *)boot_ordering_end(index));
}

void boot_display_apply(uint32 draw)
{
    FUNCTION_MARKER(0x80012D6C, "SCUS_941.94");
    PutDispEnv(&boot_frame.screens[draw ? boot_frame.draw : boot_frame.display]);
}

void boot_drawing_apply(uint32 draw)
{
    FUNCTION_MARKER(0x80012DC0, "SCUS_941.94");
    frame_draw_apply(draw, &boot_frame);
}

uint32 boot_packets_select(uint32 index)
{
    FUNCTION_MARKER(0x80012E1C, "SCUS_941.94");
    return packet_buffer_select(&boot_frame, index);
}

uint8 *boot_ordering_end(uint32 index)
{
    FUNCTION_MARKER(0x80012E58, "SCUS_941.94");
    return ordering_end(&boot_frame.ordering, index);
}

void boot_ordering_init(void)
{
    FUNCTION_MARKER(0x80011BE8, "SCUS_941.94");
    static uint32 tables[2 * 32];
    ordering_init(&boot_frame.ordering, tables, 32);
}

uint32 boot_tables_bind(void)
{
    FUNCTION_MARKER(0x800111C4, "SCUS_941.94");
    boot_ordering_init();
    return boot_tables_clear(2);
}

static void boot_vblank_callback(void)
{
    boot_vblank_run();
}

sint32 boot_vblank_init(uint32 mode)
{
    FUNCTION_MARKER(0x80012EC4, "SCUS_941.94");
    if (boot_frame.registered)
        return -1;
    boot_frame.registered = 1;
    boot_frame.clock = 0;
    boot_frame.elapsed = 0;
    ResetGraph(mode);
    boot_frame.head = NULL;
    VSyncCallback(boot_vblank_callback);
    return 0;
}

sint32 boot_vblank_stop(void)
{
    FUNCTION_MARKER(0x80012FF4, "SCUS_941.94");
    if (!boot_frame.registered)
        return -1;
    boot_frame.registered = 0;
    VSyncCallback(NULL);
    return 0;
}

void boot_vblank_insert(VBLANK_NODE *node)
{
    FUNCTION_MARKER(0x80013340, "SCUS_941.94");
    critical_enter();
    vblank_insert(&boot_frame, node);
    critical_exit();
}

void boot_vblank_remove(VBLANK_NODE *node)
{
    FUNCTION_MARKER(0x800133CC, "SCUS_941.94");
    critical_enter();
    vblank_remove(&boot_frame, node);
    critical_exit();
}

uint32 boot_wait_vblank(void)
{
    FUNCTION_MARKER(0x80010A18, "SCUS_941.94");
    return VSync(0);
}

/* reset the GPU before applying the SCUS environments */
void boot_graph_reset(void)
{
    FUNCTION_MARKER(0x80011CF4, "SCUS_941.94");
    ResetGraph(1);
    boot_buffers_apply();
}

/* retain the original SCUS ordering and packet header addresses */
uint32 boot_ordering_clear(uint32 index)
{
    FUNCTION_MARKER(0x80012A94, "SCUS_941.94");
    return ordering_clear(&boot_frame.ordering, index, 0x80012A94);
}

/* original SCUS startup screens are skipped by the port */
#if 0
typedef uint32 (*BOOT_LOGO_CALLBACK)(uint32 position, uint32 color);

typedef struct
{
    uint32 ticks, index;
} BOOT_LOGOS;

uint32 boot_logo_tiles(uint8 *ordering, uint32 position, uint32 texture, uint32 page, uint32 color);
uint32 boot_sprite_emit(uint8 *ordering, uint32 position, uint32 texture, uint32 size, uint32 color);
uint32 boot_page_emit(uint8 *ordering, uint32 mode);

uint32 boot_rectangle_emit(uint8 *ordering, const uint32 *corners, uint32 color)
{
    uint8 *packet;
    sint32 x_first, y_first, x_second, y_second;
    FUNCTION_MARKER(0x80011090, "SCUS_941.94");
    x_first = (sint16)corners[0];
    y_first = (sint32)corners[0] >> 16;
    x_second = (sint16)corners[1];
    y_second = (sint32)corners[1] >> 16;
    if (y_second < y_first)
        ++y_first;
    else
        ++y_second;
    packet = boot_frame.cursor;
    ((uint32 *)packet)[0] = 0x05000000;
    if (x_second < x_first)
        ++x_first;
    else
        ++x_second;
    ((uint32 *)packet)[1] = color ^ 0x29000000;
    ((uint16 *)packet)[4] = (uint16)x_first;
    ((uint16 *)packet)[5] = (uint16)y_first;
    ((uint16 *)packet)[6] = (uint16)x_second;
    ((uint16 *)packet)[7] = (uint16)y_first;
    ((uint16 *)packet)[8] = (uint16)x_first;
    ((uint16 *)packet)[9] = (uint16)y_second;
    ((uint16 *)packet)[10] = (uint16)x_second;
    ((uint16 *)packet)[11] = (uint16)y_second;
    AddPrim(ordering, packet);
    boot_frame.cursor = packet + 24;
    return gpu_packet_link((uintptr)packet);
}

uint32 boot_logo_upload(uint32 first_position, uint32 second_position, const PACKED_TEXTURE *texture)
{
    FUNCTION_MARKER(0x80010590, "SCUS_941.94");
    uint8 *image = malloc(texture->decoded);
    if (!image)
        game_failure("boot logo allocation", texture->decoded);
    texture_decode(image, texture->decoded, texture);
    uint32 result = tim_upload(image, texture->decoded, first_position, -1, second_position, -1, 1);
    free(image);
    return result;
}

uint32 boot_background_draw(uint8 *ordering, uint32 color)
{
    FUNCTION_MARKER(0x800105F0, "SCUS_941.94");
    static const uint32 corners[2] = {0, 0x01E00280};
    return boot_rectangle_emit(ordering, corners, color);
}

uint32 boot_background_clear(void)
{
    FUNCTION_MARKER(0x800107AC, "SCUS_941.94");
    return boot_background_draw(render_layers.boot_logo.current, 0);
}

uint32 boot_first_logo_draw(uint32 position, uint32 color)
{
    FUNCTION_MARKER(0x800107D4, "SCUS_941.94");
    return boot_logo_tiles(render_layers.boot_logo.current, position, 0x7FE80000, 10, color);
}

uint32 boot_second_logo_draw(uint32 position, uint32 color)
{
    FUNCTION_MARKER(0x80010808, "SCUS_941.94");
    return boot_logo_tiles(render_layers.boot_logo.current, position, 0x7FF40000, 13, color);
}

BOOT_LOGOS boot_logos;
const BOOT_LOGO_CALLBACK boot_logo_callbacks[4] = {NULL, boot_first_logo_draw, boot_second_logo_draw, NULL};

uint32 boot_logo_done(void)
{
    FUNCTION_MARKER(0x800109D4, "SCUS_941.94");
    if (boot_logos.index >= 3)
        game_failure("boot logo index", boot_logos.index);
    if (boot_logo_callbacks[boot_logos.index + 1])
        return 0;
    return (sint32)boot_logos.ticks >= 34;
}

uint32 boot_logo_tiles(uint8 *ordering, uint32 position, uint32 texture, uint32 page, uint32 color)
{
    uint32 x_second, x_third, y_second, texture_page;
    FUNCTION_MARKER(0x80010618, "SCUS_941.94");
    texture_page = page | 0x220;
    boot_sprite_emit(ordering, position, texture, 0x01000100, color);
    boot_page_emit(ordering, texture_page & 0xFFFF);
    x_second = position + 256 & 0xFFFF;
    boot_sprite_emit(ordering, x_second | position & 0xFFFF0000, texture, 0x01000100, color);
    boot_page_emit(ordering, texture_page + 1 & 0xFFFF);
    x_third = position + 512 & 0xFFFF;
    boot_sprite_emit(ordering, x_third | position & 0xFFFF0000, texture, 0x01000080, color);
    boot_page_emit(ordering, texture_page + 2 & 0xFFFF);
    y_second = position + 0x01000000 & 0xFFFF0000;
    boot_sprite_emit(ordering, position & 0xFFFF | y_second, texture, 0x00E00100, color);
    boot_page_emit(ordering, texture_page + 16 & 0xFFFF);
    boot_sprite_emit(ordering, x_second | y_second, texture, 0x00E00100, color);
    boot_page_emit(ordering, texture_page + 17 & 0xFFFF);
    boot_sprite_emit(ordering, x_third | y_second, texture, 0x00E00080, color);
    return boot_page_emit(ordering, texture_page + 18 & 0xFFFF);
}

uint32 boot_sprite_emit(uint8 *ordering, uint32 position, uint32 texture, uint32 size, uint32 color)
{
    uint8 *primitive;
    FUNCTION_MARKER(0x80011130, "SCUS_941.94");
    primitive = boot_frame.cursor;
    ((uint32 *)primitive)[0] = 0x04000000;
    ((uint32 *)primitive)[2] = position;
    ((uint32 *)primitive)[3] = texture;
    ((uint32 *)primitive)[4] = size;
    ((uint32 *)primitive)[1] = color ^ 0x65000000;
    AddPrim(ordering, primitive);
    boot_frame.cursor = primitive + 20;
    return gpu_packet_link((uintptr)primitive);
}

uint32 boot_page_emit(uint8 *ordering, uint32 mode)
{
    uint8 *primitive;
    uint32 page;
    FUNCTION_MARKER(0x80011180, "SCUS_941.94");
    primitive = boot_frame.cursor;
    ((uint32 *)primitive)[0] = 0x01000000;
    page = mode & 0xFFFF | 0xE1000000;
    ((uint32 *)primitive)[1] = page;
    AddPrim(ordering, primitive);
    boot_frame.cursor = primitive + 8;
    return gpu_packet_link((uintptr)primitive);
}

/* SCUS_941.94 8001083C */
uint32 boot_logo_blend(BOOT_LOGO_CALLBACK first, BOOT_LOGO_CALLBACK second, uint32 intensity)
{
    uint32 result = 128, component;
    uint32 complement = 128 - intensity;
    FUNCTION_MARKER(0x8001083C, "SCUS_941.94");
    if (first)
    {
        component = intensity & 255;
        result = first(0, component | component << 8 | component << 16 | 0x03000000);
    }
    if (second)
    {
        component = complement & 255;
        result = second(0, component | component << 8 | component << 16 | 0x01000000);
    }
    if (!first)
        return boot_background_clear();
    return result;
}

/* SCUS_941.94 800108D8 */
uint32 boot_logo_draw(void)
{
    uint32 fade = 0, scaled, index;
    BOOT_LOGO_CALLBACK first, second;
    FUNCTION_MARKER(0x800108D8, "SCUS_941.94");
    if ((sint32)boot_logos.ticks < 30)
    {
        scaled = boot_logos.ticks << 7;
        fade = ((sint32)((uint32)((uint64)((sint64)(sint32)scaled * -2004318071) >> 32) + scaled) >> 4) - ((sint32)scaled >> 31);
    }
    index = boot_logos.index;
    if (index >= 3)
        game_failure("boot logo draw", index);
    first = boot_logo_callbacks[index];
    second = boot_logo_callbacks[index + 1];
    return boot_logo_blend(first, second, 128 - fade);
}

static const uint32 boot_first_logo_data[] = {
    #include "boot_first_logo_data.inc"
};
const PACKED_TEXTURE boot_first_logo = {boot_first_logo_data, sizeof(boot_first_logo_data), 153664};

static const uint32 boot_second_logo_data[] = {
    #include "boot_second_logo_data.inc"
};
const PACKED_TEXTURE boot_second_logo = {boot_second_logo_data, sizeof(boot_second_logo_data), 153664};
#endif
