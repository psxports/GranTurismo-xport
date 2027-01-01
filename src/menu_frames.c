#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "menu_frames.h"
#include "arcade_frame.h"
#include "arcade_program.h"
#include "boot.h"
#include "frame_run.h"
#include "game_state.h"
#include "menu_session.h"
#include "game_runtime.h"
#include "game_services.h"
#include "xport_trace.h"
#include "frame.h"
#include "render.h"

uint8 *menu_ordering_end(uint32 index)
{
    FUNCTION_MARKER(0x8003EC68, "GTMENU.EXE");
    return ordering_end(&menu_frame.ordering, index);
}

void menu_ordering_submit(uint32 index)
{
    FUNCTION_MARKER(0x80036954, "GTMENU.EXE");
    DrawOTag((uint32 *)menu_ordering_end(index));
}

void menu_frame_send(uint32 alternate)
{
    FUNCTION_MARKER(0x80032350, "GTMENU.EXE");
    menu_ordering_submit((alternate ? menu_frame.draw : menu_frame.display));
}

uint32 menu_packets_select(uint32 index)
{
    FUNCTION_MARKER(0x80040420, "GTMENU.EXE");
    return packet_buffer_select(&menu_frame, index);
}

uint32 menu_packets_for_frame(uint32 alternate)
{
    FUNCTION_MARKER(0x8003E618, "GTMENU.EXE");
    return menu_packets_select((alternate ? menu_frame.draw : menu_frame.display));
}

uint32 menu_frame_clear(sint32 mode)
{
    FUNCTION_MARKER(0x80034C24, "GTMENU.EXE");
    display_buffers_clear(mode);
    return menu_packets_for_frame(mode);
}

void menu_frame_begin(sint32 mode)
{
    FUNCTION_MARKER(0x8002394C, "GTMENU.EXE");
    menu_frame_clear(mode);
    input_update();
}

/* GTMAIN.EXE 8007B9A4 */
/* GTOS.EXE 8003BC70 */
/* GTMENU.EXE 80041888 */
/* GTEND.EXE 80016720 */
uint32 pad_scan_ports(void)
{
    uint32 present = 0;
    for (uint32 physical = 0; physical < 2; ++physical)
    {
        const uint8 *packet = pad_bus.snapshot[physical];
        uint32 port = physical * 16;
        uint32 slot = physical * 4;
        pad_bus.ports[physical].state = 0;
        if (packet[0])
            continue;
        present |= 1u << (physical + 8);
        if ((packet[1] & 0xF0) == 0x80)
        {
            present |= 1u << (physical + 10);
            for (uint32 tap = 0; tap < 4; ++tap)
            {
                present |= pad_port_update(port + tap, slot + tap);
            }
        }
        else
            present |= pad_port_update(port, slot);
    }
    return present;
}

/* GTMAIN.EXE 8007A9EC */
/* GTOS.EXE 8003AD4C */
/* GTMENU.EXE 80041104 */
/* GTEND.EXE 80016200 */
uint32 pad_poll_ports(void)
{
    memcpy(pad_bus.snapshot, pad_bus.live, sizeof(pad_bus.snapshot));
    memset(pad_bus.counts, 0, sizeof(pad_bus.counts));
    uint32 present = pad_scan_ports();
    pad_bus.changed = pad_bus.present ^ present;
    pad_bus.present = present;
    for (uint32 slot = 0; slot < 8; ++slot)
    {
        uint8 type = 0;
        if (present & 1u << slot)
        {
            type = pad_packet(slot)[1];
            ++pad_bus.counts[type >> 4];
        }
        pad_bus.types[slot] = type;
    }
    return pad_bus.changed;
}

/* GTMAIN.EXE 8007B848 */
/* GTOS.EXE 8003BB14 */
/* GTMENU.EXE 8004172C */
/* GTEND.EXE 800165C4 */
uint32 pad_port_update(uint32 port, uint32 slot)
{
    static uint8 alignment[6] = {0, 1, 255, 255, 255, 255};
    PAD_PORT *entry = &pad_bus.ports[slot];
    uint32 present = 1u << slot;
    uint8 state = (uint8)PadGetState(port);
    sint32 actuators = entry->actuators;
    entry->state = state;
    if (state == 2)
        actuators = 1;
    else if (!state)
    {
        present = 0;
        actuators = 0;
    }
    else if (state == 6)
        actuators = PadInfoAct(port, -1, 0);
    entry->actuators = (uint8)actuators;
    if (!entry->pending)
        return present;
    uint8 small = entry->small, large = entry->large;
    if (actuators == 1)
    {
        if (!small)
            small = large >= 97;
        large = small;
        small = 64;
    }
    entry->output[0] = small;
    entry->output[1] = large;
    PadSetAct(port, entry->output, 2);
    if (!state || state == 2 || state == 6 && PadSetActAlign(port, alignment))
        entry->pending = 0;
    return present;
}

uint32 menu_vblank_insert(VBLANK_NODE *node)
{
    FUNCTION_MARKER(0x80040A24, "GTMENU.EXE");
    critical_enter();
    vblank_insert(&menu_frame, node);
    return bios_critical_exit_result();
}

uint32 menu_vblank_remove(VBLANK_NODE *node)
{
    FUNCTION_MARKER(0x80041558, "GTMENU.EXE");
    critical_enter();
    vblank_remove(&menu_frame, node);
    return bios_critical_exit_result();
}

void menu_pad_start(void)
{
    FUNCTION_MARKER(0x80040674, "GTMENU.EXE");
    pad_bus = (PAD_BUS){0};
    PadInitDirect(pad_bus.live[0], pad_bus.live[1]);
    xport_input_init();
    PadStartCom();
}

static void menu_vblank_callback(void)
{
    menu_vblank_run();
}

sint32 menu_vblank_init(sint32 mode)
{
    FUNCTION_MARKER(0x800406B8, "GTMENU.EXE");
    if (menu_frame.registered)
    {
        return -1;
    }
    menu_frame.registered = 1;
    menu_frame.clock = 0;
    menu_frame.elapsed = 0;
    ResetGraph(mode);
    menu_frame.head = NULL;
    VSyncCallback(menu_vblank_callback);
    return 0;
}

uint32 menu_vblank_run(void)
{
    FUNCTION_MARKER(0x800414E4, "GTMENU.EXE");
    return frame_callbacks_run(&menu_frame);
}

sint32 menu_controller_ready(uint32 port)
{
    sint32 state;

    FUNCTION_MARKER(0x8004091C, "GTMENU.EXE");
    state = PadGetState(port ^ port & 4 | (port & 4) << 2);
    return state == 0 || state == 2 || state == 6;
}

void menu_controllers_stop(void)
{
    uint32 port;

    FUNCTION_MARKER(0x80040980, "GTMENU.EXE");
    do
    {
        VSync(0);
        for (port = 0; port < 8; ++port)
        {
            if (!menu_controller_ready(port))
            {
                break;
            }
        }
    } while (port != 8);
    PadStopCom();
}

sint32 menu_vblank_stop(void)
{
    FUNCTION_MARKER(0x800409E4, "GTMENU.EXE");
    if (!menu_frame.registered)
    {
        return -1;
    }
    menu_frame.registered = 0;
    VSyncCallback(NULL);
    return 0;
}

sint32 menu_pad_decode(PAD_STATE *state, const uint8 *packet)
{
    FUNCTION_MARKER(0x8004131C, "GTMENU.EXE");
    return pad_decode(state, packet, input_prefix_clear, controller_buttons_update, controller_repeat);
}

uint8 *arcade_ordering_end(uint32 index)
{
    FUNCTION_MARKER(0x8003A474, "GTOS.EXE");
    return ordering_end(&arcade_frame.ordering, index);
}

uint32 race_card_event(uint32 flags)
{
    FUNCTION_MARKER(0x8007A468, "GTMAIN.EXE");
    race_frame.card_events |= (uint16)flags;
    return race_frame.card_events;
}

sint32 race_card_hardware_complete(void)
{
    FUNCTION_MARKER(0x8007A484, "GTMAIN.EXE");
    return race_card_event(1);
}

sint32 race_card_hardware_error(void)
{
    FUNCTION_MARKER(0x8007A4A4, "GTMAIN.EXE");
    return race_card_event(2);
}

sint32 race_card_hardware_timeout(void)
{
    FUNCTION_MARKER(0x8007A4C4, "GTMAIN.EXE");
    return race_card_event(4);
}

sint32 race_card_hardware_new(void)
{
    FUNCTION_MARKER(0x8007A4E4, "GTMAIN.EXE");
    return race_card_event(8);
}

sint32 race_card_software_complete(void)
{
    FUNCTION_MARKER(0x8007A504, "GTMAIN.EXE");
    return race_card_event(16);
}

sint32 race_card_software_error(void)
{
    FUNCTION_MARKER(0x8007A524, "GTMAIN.EXE");
    return race_card_event(32);
}

sint32 race_card_software_timeout(void)
{
    FUNCTION_MARKER(0x8007A544, "GTMAIN.EXE");
    return race_card_event(64);
}

sint32 race_card_software_new(void)
{
    FUNCTION_MARKER(0x8007A564, "GTMAIN.EXE");
    return race_card_event(128);
}

uint32 *ordering_arrays_allocate(uint32 count)
{
    FUNCTION_MARKER(0x8001D790, "GTMENU.EXE");
    static uint32 tables[2 * 2049];
    if (count != 2049)
        game_failure("menu ordering count", count);
    return tables;
}

uint32 *primitive_arrays_allocate(uint32 count)
{
    FUNCTION_MARKER(0x8001D7D4, "GTMENU.EXE");
    static uint32 packets[2 * 0x4000];
    if (count != 0x4000)
        game_failure("menu primitive count", count);
    return packets;
}

uint32 render_lists_initialize(uint32 ordering_count, uint32 primitive_count)
{
    FUNCTION_MARKER(0x8001D818, "GTMENU.EXE");
    ordering_arrays_bind(ordering_arrays_allocate(ordering_count), ordering_count);
    primitive_arrays_bind(primitive_arrays_allocate(primitive_count), primitive_count);
    render_layers.menu_primary = (ORDERING_LAYER){.priority = 0, .count = 1};
    render_list_insert(&render_layers.menu_primary);
    render_layers.menu_secondary = (ORDERING_LAYER){.priority = 1, .count = 1024};
    render_list_insert(&render_layers.menu_secondary);
    render_layers.menu_tertiary = (ORDERING_LAYER){.priority = 2, .count = 128};
    return render_list_insert(&render_layers.menu_tertiary);
}

void render_lists_release(void)
{
    FUNCTION_MARKER(0x8001D8BC, "GTMENU.EXE");
    render_list_remove(&render_layers.menu_tertiary);
    render_list_remove(&render_layers.menu_secondary);
    render_list_remove(&render_layers.menu_primary);
    menu_frame.ordering = (ORDERING_TABLE){0};
    menu_frame.base[0] = menu_frame.base[1] = menu_frame.cursor = menu_frame.end = NULL;
    menu_frame.capacity = 0;
}

uint8 *secondary_ordering(void)
{
    FUNCTION_MARKER(0x8001D94C, "GTMENU.EXE");
    return render_layers.menu_secondary.current;
}

void primitive_arrays_bind(uint32 *storage, uint32 count)
{
    FUNCTION_MARKER(0x800328A0, "GTMENU.EXE");
    packet_buffers_publish(&menu_frame, storage, count * 4);
}

void render_pool_initialize(uint32 *storage, uint32 capacity)
{
    FUNCTION_MARKER(0x80036A6C, "GTMENU.EXE");
    ordering_init(&menu_frame.ordering, storage, capacity);
}

void render_lists_partition(void)
{
    FUNCTION_MARKER(0x80036A8C, "GTMENU.EXE");
    ordering_partition(&menu_frame.ordering);
}

uint32 ordering_arrays_bind(uint32 *storage, uint32 count)
{
    FUNCTION_MARKER(0x80032878, "GTMENU.EXE");
    render_pool_initialize(storage, count);
    return display_buffers_clear(2);
}

uint32 render_list_insert(ORDERING_LAYER *node)
{
    FUNCTION_MARKER(0x800328C0, "GTMENU.EXE");
    if (!ordering_node_insert(node, &menu_frame.ordering))
        return 0;
    render_lists_partition();
    return 1;
}

void render_list_remove(ORDERING_LAYER *node)
{
    FUNCTION_MARKER(0x80032988, "GTMENU.EXE");
    ORDERING_TABLE *table = &menu_frame.ordering;
    table->used -= node->count;
    if (node->previous)
        node->previous->next = node->next;
    else
        table->head = node->next;
    if (node->next)
        node->next->previous = node->previous;
    render_lists_partition();
}

void menu_frame_wait(void)
{
    FUNCTION_MARKER(0x8003697C, "GTMENU.EXE");
    frame_wait(menu_frame.interval);
}

void menu_frame_swap(uint32 mode)
{
    uint32 display;
    FUNCTION_MARKER(0x80032390, "GTMENU.EXE");
    display = menu_frame.display;
    menu_frame.display = menu_frame.draw;
    menu_frame.draw = display;
    if (mode == 2)
        DrawSync(0);
    if (mode == 1 || mode == 2)
        menu_frame_wait();
    render_environments_bind();
    if (!menu_frame.visible)
        menu_display_mask_set(1);
}

void frame_wait(uint32 fields)
{
    if (fields == 1)
        VSync(0);
    else if (fields)
        VSync(fields);
}

uint32 menu_frame_tick(uint32 previous_count)
{
    uint32 next_count = previous_count + 1;

    FUNCTION_MARKER(0x80035FE4, "GTMENU.EXE");
    menu_frame.frames = next_count;
    runtime_noop();
    return next_count;
}

void menu_frame_vblank(void)
{
    FUNCTION_MARKER(0x80035FC0, "GTMENU.EXE");
    menu_frame.ticks += 1;
    menu_frame_tick(menu_frame.frames);
}

/* GTEND.EXE 80012B38 */
void ending_frame_interval(uint32 frames)
{
    FUNCTION_MARKER(0x80012B38, "GTEND.EXE");
    ending_frame.interval = frames;
}

/* GTMENU.EXE 80035F5C */
void menu_frame_interval(uint32 frames)
{
    FUNCTION_MARKER(0x80035F5C, "GTMENU.EXE");
    menu_frame.interval = frames;
}

/* GTEND.EXE 80012B48 */
uint32 ending_layer_insert(ORDERING_LAYER *node)
{
    FUNCTION_MARKER(0x80012B48, "GTEND.EXE");
    if (!ordering_node_insert(node, &ending_frame.ordering))
        return 0;
    ending_ordering_partition();
    return 1;
}

/* GTEND.EXE 80012C38 */
uint32 ending_background_set(uint8 clear, uint8 red, uint8 green, uint8 blue)
{
    FUNCTION_MARKER(0x80012C38, "GTEND.EXE");
    return frame_background_draw(&ending_frame, clear, red, green, blue);
}

/* GTMENU.EXE 80035F6C */
uint32 menu_background_set(uint8 clear, uint8 red, uint8 green, uint8 blue)
{
    FUNCTION_MARKER(0x80035F6C, "GTMENU.EXE");
    return frame_background_draw(&menu_frame, clear, red, green, blue);
}

void ending_frame_wait(void)
{
    FUNCTION_MARKER(0x8001440C, "GTEND.EXE");
    frame_wait(ending_frame.interval);
}

void race_frame_wait(void)
{
    FUNCTION_MARKER(0x8007A1FC, "GTMAIN.EXE");
    frame_wait(race_frame.interval);
}

void vblank_insert(FRAME_BUFFERS *frame, VBLANK_NODE *node)
{
    VBLANK_NODE *previous = NULL, *next = frame->head;
    while (next && next->priority <= node->priority)
    {
        previous = next;
        next = next->next;
    }
    node->previous = previous;
    node->next = next;
    if (previous)
        previous->next = node;
    else
        frame->head = node;
    if (next)
        next->previous = node;
}

void vblank_remove(FRAME_BUFFERS *frame, VBLANK_NODE *node)
{
    if (node->previous)
        node->previous->next = node->next;
    else
        frame->head = node->next;
    if (node->next)
        node->next->previous = node->previous;
}

uint32 frame_callbacks_run(FRAME_BUFFERS *frame)
{
    VBLANK_NODE *node = frame->head;
    while (node)
    {
        VBLANK_NODE *next = node->next;
        if (node->invoke)
            node->invoke();
        node = next;
    }
    ++frame->clock;
    ++frame->elapsed;
    return frame->clock;
}

uint32 arcade_vblank_run(void)
{
    FUNCTION_MARKER(0x8003AB08, "GTOS.EXE");
    return frame_callbacks_run(&arcade_frame);
}

uint32 boot_vblank_run(void)
{
    FUNCTION_MARKER(0x80013204, "SCUS_941.94");
    return frame_callbacks_run(&boot_frame);
}

void arcade_frame_vblank(void)
{
    FUNCTION_MARKER(0x8002A47C, "GTOS.EXE");
    frame_counter_tick(&arcade_frame);
}

void boot_frame_vblank(void)
{
    FUNCTION_MARKER(0x80011550, "SCUS_941.94");
    frame_counter_tick(&boot_frame);
}

static void frame_remove(VBLANK_NODE *node)
{
    arcade_vblank_remove(node);
}

static void arcade_scene_prepare(void)
{
    arcade_frame_prepare(0);
}

static void boot_frame_prepare(void)
{
    boot_tables_prepare(0);
}

static void arcade_scene_swap(void)
{
    arcade_frame_swap(0);
}

static void boot_scene_swap(void)
{
    boot_frame_swap(0);
}

static void arcade_frame_submit(void)
{
    arcade_frame_send(1);
}

static void boot_frame_submit(void)
{
    boot_frame_send(1);
}

static const GT_FRAME_RUN_PROFILE arcade_frame_profile = {&arcade_frame, arcade_frame_vblank, arcade_vblank_insert, frame_remove, arcade_graph_reset, arcade_scene_prepare, arcade_scene_swap, arcade_frame_submit};

static const GT_FRAME_RUN_PROFILE boot_frame_profile = {&boot_frame, boot_frame_vblank, boot_vblank_insert, boot_vblank_remove, boot_graph_reset, boot_frame_prepare, boot_scene_swap, boot_frame_submit};

sint32 arcade_scene_run(FRAME_SCENE *scene)
{
    FUNCTION_MARKER(0x8002A4CC, "GTOS.EXE");
    return frame_profile_run(scene, &arcade_frame_profile);
}

sint32 boot_scene_run(FRAME_SCENE *scene)
{
    FUNCTION_MARKER(0x800115A0, "SCUS_941.94");
    return frame_profile_run(scene, &boot_frame_profile);
}
