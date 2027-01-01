#include <stdio.h>

#include "arcade_frame.h"
#include "arcade_interface.h"
#include "arcade_scenes.h"
#include "game_state.h"
#include "menu_frames.h"
#include "replay.h"
#include "font.h"
#include "frame.h"

PAD_STATE arcade_pads[2], arcade_intro_pad;

void arcade_ordering_partition(void)
{
    FUNCTION_MARKER(0x8002F394, "GTOS.EXE");
    ordering_partition(&arcade_frame.ordering);
}

uint32 arcade_layer_insert(ORDERING_LAYER *node)
{
    FUNCTION_MARKER(0x8002A3AC, "GTOS.EXE");
    if (!ordering_node_insert(node, &arcade_frame.ordering))
        return 0;
    arcade_ordering_partition();
    return 1;
}

uint32 arcade_pad_reset(PAD_STATE *state)
{
    FUNCTION_MARKER(0x8003AB7C, "GTOS.EXE");
    return pad_reset(state, 30, 10);
}

uint32 arcade_menu_input_reset(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80017F00, "GTOS.EXE");
    render_layers.arcade_panel = (ORDERING_LAYER){.count = 4097};
    arcade_layer_insert(&render_layers.arcade_panel);
    arcade_pad_reset(&arcade_pads[0]);
    result = arcade_pad_reset(&arcade_pads[1]);
    arcade_navigation.exit_requested = 0;
    arcade_navigation.motion = 0;
    return result;
}

void arcade_packets_bind(void)
{
    FUNCTION_MARKER(0x8002A118, "GTOS.EXE");
    static uint32 packets[2 * 16384];
    packet_buffers_publish(&arcade_frame, packets, 65536);
}

uint32 arcade_display_init(uint32 mode)
{
    FUNCTION_MARKER(0x8002A138, "GTOS.EXE");
    return display_mode_init(mode, &arcade_frame, 1);
}

void arcade_frame_interval(uint32 frames)
{
    FUNCTION_MARKER(0x8002A350, "GTOS.EXE");
    arcade_frame.interval = frames;
}

uint32 arcade_background_set(uint32 clear, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8002A360, "GTOS.EXE");
    return frame_background_draw(&arcade_frame, clear, red, green, blue);
}

static const GT_FONT_DEFAULT_PROFILE arcade_font_default_profile = {arcade_font_upload, arcade_font_select, arcade_text_flags_set, arcade_text_color_set};

uint32 arcade_font_defaults(uint32 page)
{
    FUNCTION_MARKER(0x8002C21C, "GTOS.EXE");
    return font_defaults_apply(page, &arcade_font_default_profile);
}

static sint32 arcade_step(void)
{
    arcade_menu_tick();
    sint32 result = arcade_menu_exit_requested();
    if (!result)
        arcade_menu_draw();
    return result;
}

void arcade_scene_init(FRAME_SCENE *context)
{
    FUNCTION_MARKER(0x80017E58, "GTOS.EXE");
    arcade_frame_buffers_initialize();
    arcade_display_init(1);
    arcade_frame_interval(1);
    arcade_background_set(1, 0, 0, 0);
    arcade_font_defaults(5);
    *context = (FRAME_SCENE){.step = arcade_step, .after_swap = arcade_overlay_tick};
}

uint32 font_defaults_apply(uint32 page, const GT_FONT_DEFAULT_PROFILE *profile)
{
    profile->initialize(page);
    profile->select(1);
    profile->command(0);
    return profile->color(0x00808080);
}

void arcade_ordering_init(void)
{
    FUNCTION_MARKER(0x8002F2D8, "GTOS.EXE");
    static uint32 tables[2 * 5120];
    ordering_init(&arcade_frame.ordering, tables, 5120);
}

uint32 arcade_ordering_clear(uint32 index)
{
    FUNCTION_MARKER(0x80038C24, "GTOS.EXE");
    return ordering_clear(&arcade_frame.ordering, index, 0x80038C24);
}

uint32 arcade_tables_clear(sint32 mode)
{
    FUNCTION_MARKER(0x8002F2F8, "GTOS.EXE");
    if (mode == 0)
        return arcade_ordering_clear(arcade_frame.display);
    if (mode == 1)
        return arcade_ordering_clear(arcade_frame.draw);
    if (mode == 2)
    {
        arcade_ordering_clear(0);
        arcade_ordering_clear(1);
        return 0;
    }
    return mode < 2 ? 1 : 2;
}

uint32 arcade_tables_bind(void)
{
    FUNCTION_MARKER(0x8002A0F0, "GTOS.EXE");
    arcade_ordering_init();
    return arcade_tables_clear(2);
}

uint32 arcade_font_upload(uint32 page)
{
    FUNCTION_MARKER(0x80030F48, "GTOS.EXE");
    return font_upload_file(&arcade_text, page);
}

uint32 arcade_frame_buffers_initialize(void)
{
    FUNCTION_MARKER(0x80017D50, "GTOS.EXE");
    arcade_tables_bind();
    arcade_packets_bind();
    printf("otag 1 : %x\n", 0x8015EF7C);
    printf("otag 2 : %x\n", 0x80163F7C);
    printf("otag size : %x\n", 0x1400u);
    printf("packet 1 : %x\n", 0x80168F7C);
    printf("packet 2 : %x\n", 0x80178F7C);
    printf("packet size : %x\n", 0x10000u);
    printf("save data area : %x (size=%x)\n", 0x80188F7C, 0x1F000u);
    return printf("kanji cache area : %x (size=%x)\n", 0x801A9F7C, 0x801AA7AC);
}

uint32 arcade_replay_seal(REPLAY_DIRECTORY *directory)
{
    FUNCTION_MARKER(0x80013AD0, "GTOS.EXE");
    return race_replay_seal(directory);
}

sint32 arcade_replay_header_check(REPLAY_DIRECTORY *directory)
{
    FUNCTION_MARKER(0x80013B24, "GTOS.EXE");
    return replay_header_check(directory);
}

uint32 arcade_pad_decode(PAD_STATE *state, const uint8 *packet)
{
    FUNCTION_MARKER(0x8003AC1C, "GTOS.EXE");
    return pad_decode(state, packet, controller_buttons_clear, controller_buttons_update, controller_repeat);
}

sint32 arcade_music_count_get(void)
{
    FUNCTION_MARKER(0x8002F17C, "GTOS.EXE");
    return system_catalog.music_count;
}

const char *arcade_music_code(uint32 index)
{
    FUNCTION_MARKER(0x80038DAC, "GTOS.EXE");
    return catalog_music(index)->code;
}

uint32 arcade_packets_select(uint32 index)
{
    FUNCTION_MARKER(0x8003A438, "GTOS.EXE");
    return packet_buffer_select(&arcade_frame, index);
}

uint32 arcade_packets_for_frame(uint32 draw)
{
    uint32 index;
    FUNCTION_MARKER(0x80038CA0, "GTOS.EXE");
    if (draw)
        index = arcade_frame.draw;
    else
        index = arcade_frame.display;
    return arcade_packets_select(index);
}

uint32 arcade_pad_start(void)
{
    FUNCTION_MARKER(0x8003A6AC, "GTOS.EXE");
    pad_bus = (PAD_BUS){0};
    PadInitDirect(pad_bus.live[0], pad_bus.live[1]);
    xport_input_init();
    arcade_options = (ARCADE_OPTIONS){.calibration = 3};
    return PadStartComPSX();
}

uint32 arcade_card_event(uint32 bit)
{
    FUNCTION_MARKER(0x8003A758, "GTOS.EXE");
    arcade_frame.card_events |= (uint16)bit;
    return arcade_frame.card_events;
}

sint32 arcade_card_hardware_complete(void)
{
    FUNCTION_MARKER(0x8003A774, "GTOS.EXE");
    return arcade_card_event(1);
}

sint32 arcade_card_hardware_error(void)
{
    FUNCTION_MARKER(0x8003A794, "GTOS.EXE");
    return arcade_card_event(2);
}

sint32 arcade_card_hardware_timeout(void)
{
    FUNCTION_MARKER(0x8003A7B4, "GTOS.EXE");
    return arcade_card_event(4);
}

sint32 arcade_card_hardware_new(void)
{
    FUNCTION_MARKER(0x8003A7D4, "GTOS.EXE");
    return arcade_card_event(8);
}

sint32 arcade_card_software_complete(void)
{
    FUNCTION_MARKER(0x8003A7F4, "GTOS.EXE");
    return arcade_card_event(16);
}

sint32 arcade_card_software_error(void)
{
    FUNCTION_MARKER(0x8003A814, "GTOS.EXE");
    return arcade_card_event(32);
}

sint32 arcade_card_software_timeout(void)
{
    FUNCTION_MARKER(0x8003A834, "GTOS.EXE");
    return arcade_card_event(64);
}

sint32 arcade_card_software_new(void)
{
    FUNCTION_MARKER(0x8003A854, "GTOS.EXE");
    return arcade_card_event(128);
}

uint32 arcade_event_open(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback)
{
    sint32 event;
    FUNCTION_MARKER(0x8003BA00, "GTOS.EXE");
    critical_enter();
    event = OpenEvent(event_class, specification, mode, callback);
    if (event != -1)
        EnableEvent(event);
    critical_exit();
    return event;
}

void arcade_events_close(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8003A9A4, "GTOS.EXE");
    critical_enter();
    for (index = 0; index < 8; ++index)
    {
        CloseEvent(arcade_frame.card_handles[index]);
    }
    critical_exit();
}

uint32 arcade_controller_ready(uint32 port)
{
    sint32 state;
    FUNCTION_MARKER(0x8003AA00, "GTOS.EXE");
    port = port ^ port & 4 | (port & 4) << 2;
    state = PadGetState(port);
    return state == 0 || state == 2 || state == 6;
}

void arcade_controllers_stop(void)
{
    uint32 port;
    FUNCTION_MARKER(0x8003AA64, "GTOS.EXE");
    do
    {
        VSync(0);
        for (port = 0; port < 8; ++port)
        {
            if (!arcade_controller_ready(port))
                break;
        }
    } while (port != 8);
    PadStopCom();
}

sint32 arcade_vblank_stop(void)
{
    FUNCTION_MARKER(0x8003AAC8, "GTOS.EXE");
    if (!arcade_frame.registered)
        return -1;
    arcade_frame.registered = 0;
    VSyncCallback(NULL);
    return 0;
}

uint32 arcade_vblank_remove(VBLANK_NODE *node)
{
    FUNCTION_MARKER(0x8003AE34, "GTOS.EXE");
    critical_enter();
    vblank_remove(&arcade_frame, node);
    return bios_critical_exit_result();
}

void arcade_voices_update(void)
{
    FUNCTION_MARKER(0x8003BF50, "GTOS.EXE");
    if (menu_mixer.enabled)
        voices_commit();
}

void arcade_display_apply(uint32 draw)
{
    FUNCTION_MARKER(0x8002FCD0, "GTOS.EXE");
    PutDispEnv(&arcade_frame.screens[draw ? arcade_frame.draw : arcade_frame.display]);
}

void arcade_drawing_apply(uint32 draw)
{
    FUNCTION_MARKER(0x8002FD24, "GTOS.EXE");
    frame_draw_apply(draw, &arcade_frame);
}

void arcade_buffers_apply(void)
{
    FUNCTION_MARKER(0x8002B224, "GTOS.EXE");
    arcade_display_apply(0);
    arcade_drawing_apply(1);
}

void arcade_frame_wait(void)
{
    FUNCTION_MARKER(0x80038CE0, "GTOS.EXE");
    frame_wait(arcade_frame.interval);
}

void arcade_ordering_submit(uint32 index)
{
    FUNCTION_MARKER(0x80038D2C, "GTOS.EXE");
    DrawOTag((uint32 *)arcade_ordering_end(index));
}

void arcade_graph_reset(void)
{
    FUNCTION_MARKER(0x8002F3E4, "GTOS.EXE");
    ResetGraph(1);
    arcade_buffers_apply();
}

uint32 arcade_frame_prepare(uint32 draw)
{
    FUNCTION_MARKER(0x8002F40C, "GTOS.EXE");
    arcade_tables_clear(draw);
    return arcade_packets_for_frame(draw);
}

void arcade_frame_swap(uint32 mode)
{
    uint32 display;
    FUNCTION_MARKER(0x8002F438, "GTOS.EXE");
    display = arcade_frame.display;
    arcade_frame.display = arcade_frame.draw;
    arcade_frame.draw = display;
    if (mode == 2)
        DrawSync(0);
    if (mode == 1 || mode == 2)
        arcade_frame_wait();
    arcade_buffers_apply();
    if (!arcade_frame.visible)
        arcade_display_mask_set(1);
}

void arcade_frame_send(uint32 draw)
{
    FUNCTION_MARKER(0x8002F4C0, "GTOS.EXE");
    arcade_ordering_submit((draw ? arcade_frame.draw : arcade_frame.display));
}
