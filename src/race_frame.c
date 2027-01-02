#include <string.h>

#include "game_state.h"
#include "game_services.h"
#include "psx.h"
#include "render.h"
#include "game_runtime.h"
#include "psx_gpu.h"
#include "frame_run.h"
#include "hd.h"
#include "frame.h"
#include "menu_frames.h"

/* GTMAIN.EXE 8002B5D8 */
uint32 race_frame_finish(void)
{
    if (race_session.split_screen)
        race_ordering_submit(1);
    if (race_status.launch.run_mode == 4)
        return license_caption_upload();
    return 4;
}

/* GTMAIN.EXE 8002BA60 */
FRAME_SCENE *race_frame_draw(void)
{
    sint32 mode = (sint8)race_session.split_screen;
    uint8 submitted = 0;
    FRAME_SCENE *context;
    if (mode == 0)
    {
        race_session.view_camera = driver_leader();
        race_view_draw(0);
        race_overlay_draw(0);
    }
    else if (mode == 1)
    {
        ordering_select(&race_frame.ordering, 0, 0);
        race_packet_buffer_select(0);
        race_session.view_camera = &race_session.cameras[1];
        race_view_draw(1);
        // emit the shared menu once and submit it after both views
        race_ordering_clear(1);
        race_overlay_draw(1);
        ordering_select(&race_frame.ordering, 0, 0);
        DrawSync(0);
        race_ordering_submit(0);
        ordering_select(&race_frame.ordering, 1, 0);
        race_packet_buffer_select(1);
        race_session.view_camera = &race_session.cameras[0];
        race_view_draw(2);
        submitted = 1;
    }
    else if (mode == 2)
    {
        DrawSync(0);
        race_ordering_clear(1);
        race_packet_buffer_select(1);
        submitted = 1;
        race_session.view_camera = driver_leader();
        race_view_draw(0);
        race_overlay_draw(0);
    }
    context = race_context_get();
    context->manual_submit = submitted;
    return context;
}

/* GTMAIN.EXE 80027288 */
uint32 race_frame_reset(uint32 font)
{
    return font_load(font);
}

/* GTMAIN.EXE 8006F0C0 */
void frame_enabled(uint32 enabled)
{
    race_frame.interval = enabled;
}

/* GTMAIN.EXE 8006EFB4 */
void race_display_mask_set(uint32 enabled)
{
    FUNCTION_MARKER(0x8006EFB4, "GTMAIN.EXE");
    display_mask_set(enabled, &race_frame.visible);
}

/* GTMAIN.EXE 8006ED9C */
typedef struct
{
    uint16 interlaced;
    sint16 width, height, second_x, second_y;
} VIDEO_MODE;

static const VIDEO_MODE video_modes[8] = {
    {0, 256, 240, 256, 0  },
    {0, 320, 240, 0,   240},
    {0, 368, 240, 384, 0  },
    {0, 512, 240, 512, 0  },
    {0, 640, 240, 0,   240},
    {0, 640, 256, 0,   256},
    {1, 640, 480, 0,   0  },
    {1, 640, 512, 0,   0  },
};

sint32 display_mode_init(uint32 flags, FRAME_BUFFERS *frame, uint32 set_video)
{
    uint32 mode = flags & 7;
    const VIDEO_MODE *format = &video_modes[mode];
    if (set_video && flags & 32)
        SetVideoMode(1);
    for (uint32 i = 0; i < 2; ++i)
    {
        sint16 x = i ? format->second_x : 0;
        sint16 y = i ? format->second_y : 0;
        DISPENV *screen = &frame->screens[i];
        SetDefDispEnv(screen, x, y, format->width, format->height);
        SetDefDrawEnv(&frame->canvases[i], x, y, format->width, format->height);
        if (flags & 16)
            screen->isrgb24 = 1;
        if (flags & 8)
            screen->isinter = 1;
        if (flags & 32)
            screen->screen.y = mode == 7 ? 16 : 24;
    }
    if (!(flags & 64))
    {
        frame->display = 0;
        frame->draw = 1;
    }
    frame->interval = 1;
    return 1;
}

/* GTMAIN.EXE 8006ED9C */
sint32 race_display_mode_init(uint32 flags)
{
    FUNCTION_MARKER(0x8006ED9C, "GTMAIN.EXE");
    return display_mode_init(flags, &race_frame, 1);
}

void display_mask_set(uint32 enabled, uint32 *visible)
{
    *visible = enabled;
    SetDispMask(enabled != 0);
}

FRAME_SCENE *frame_context_get(void)
{
    return race_frame.scene;
}

static void frame_wait_missing(void)
{
    /* TODO Bind the unselected no-argument frame wait */
    game_failure("GTMAIN frame wait service", 0x8007A1FC);
}

/* GTMAIN.EXE 8006A21C */
uint8 *resource_read_retry(const char *path, uint8 *buffer, uint32 capacity, uint32 decoded_bytes)
{
    return data_file_load(path, buffer, capacity, capacity, decoded_bytes);
}

/* GTMAIN.EXE 80078914 */
void font_texture_upload(sint32 page, const uint8 *data)
{
    uint32 *pixels = temp_acquire(32768);
    uint32 bits = page, x = (bits & 15) << 6, y = (bits >> 4) << 8;
    PSX_RECT rectangle = {(sint16)x, (sint16)y, 64, 256};
    uint8 *decoded;
    DrawSync(0);
    decoded = lz_decode((uint8 *)pixels, 32768, data, 32768, 32768);
    LoadImagePSX(&rectangle, (uint32 *)decoded);
    font_texture_reset(&race_text, bits);
    DrawSync(0);
    temp_release(pixels);
}

/* GTMAIN.EXE 8006F078 */
uint32 frame_tables_bind(uint32 *storage, uint32 count)
{
    race_ordering_init(storage, count);
    frame_tables_clear(2);
    return 0;
}

/* GTMAIN.EXE 80070240 */
uint32 race_ordering_clear(uint32 index)
{
    return ordering_clear(&race_frame.ordering, index, 0x80070240);
}

static uint32 ordering_tail[2][5] = {
    {0x04000000, 0x80000000, 0, 0, 2},
    {0x04FFFFFF, 0,          0, 0, 0},
};

uint32 ordering_clear(ORDERING_TABLE *table, uint32 index, uint32 owner)
{
    if (index >= 2 || !table->capacity || table->capacity > 0x80000 || !gpu_register_packet_range(ordering_tail, sizeof(ordering_tail)))
        game_failure("ordering table extent", owner);
    uint32 *words = (uint32 *)table->base[index];
    ClearOTagR(words, table->capacity);
    ((P_TAG *)ordering_tail[0])->addr = gpu_packet_link((uintptr)ordering_tail[1]);
    ((P_TAG *)words)->addr = gpu_packet_link((uintptr)ordering_tail[0]);
    return ordering_select(table, index, gpu_packet_link((uintptr)words));
}

/* GTMAIN.EXE 8006C410 */
uint32 frame_tables_clear(sint32 selection)
{
    if (selection == 0)
        return race_ordering_clear(race_frame.display);
    else if (selection == 1)
        return race_ordering_clear(race_frame.draw);
    else if (selection == 2)
    {
        race_ordering_clear(0);
        race_ordering_clear(1);
    }
    return selection == 2 ? 0 : selection < 2 ? 1 : 2;
}

static struct
{
    GpuRenderList *lists[4];
    uint32 count;
    sint32 race, recording;
    const uint32 *swaps[ROSTER_CAPACITY * 2];
    uint32 tiles[ROSTER_CAPACITY], brakes;
} frozen;

void race_pause_release(void)
{
    for (uint32 i = 0; i < 4; ++i)
    {
        if (frozen.lists[i])
            gpu_render_list_free(frozen.lists[i]);
    }
    memset(&frozen, 0, sizeof(frozen));
}

void race_palette_swap(const uint8 *packet, uint32 tile, sint32 restore)
{
    if (!frozen.race || !race_session.paused || !gpu_get_raster())
        return;
    if (frozen.brakes >= ROSTER_CAPACITY)
        game_failure("paused brake count", frozen.brakes);
    frozen.swaps[2 * frozen.brakes + restore] = (const uint32 *)packet;
    frozen.tiles[frozen.brakes] = tile + 194;
    frozen.brakes += restore;
}

static void race_end_capture(void)
{
    if (!frozen.recording)
        return;
    GpuRenderList *list = frozen.lists[frozen.count++];
    if (!gpu_render_list_end(list) || !gpu_render_list_replay(list))
        game_failure("paused ordering completion", frozen.count);
    for (uint32 i = 0; i < frozen.brakes; ++i)
    {
        for (uint32 j = 0; j < 2; ++j)
        {
            uint32 tile = frozen.tiles[i] + j;
            if (!gpu_render_list_preserve_texture(list, (tile & 63) * 16, (tile >> 6) & ~15u))
                game_failure("paused palette", tile);
        }
    }
    frozen.recording = 0;
}

static void race_capture_tag(void *context, const uint32 *tag)
{
    if (tag == ordering_tail[0] || tag == ordering_tail[1])
    {
        race_end_capture();
        return;
    }
    // the two swaps bracket the world and must execute only on the original submission
    for (uint32 i = 0; i < frozen.brakes * 2; ++i)
    {
        if (tag == frozen.swaps[i])
        {
            race_end_capture();
            return;
        }
    }
    if (frozen.recording || !(*tag >> 24))
        return;
    if (frozen.count >= 4)
        game_failure("paused views", frozen.count);
    GpuRenderList **slot = frozen.lists + frozen.count;
    if (!*slot)
        *slot = gpu_render_list_create();
    if (!gpu_render_list_suspend(*slot))
        game_failure("paused ordering capture", frozen.count);
    frozen.recording = 1;
}

static void race_redraw(void)
{
    for (uint32 i = 0; i < frozen.count; ++i)
    {
        if (!gpu_render_list_replay(frozen.lists[i]))
            game_failure("paused ordering replay", i);
    }
}

/* GTMAIN.EXE 800702F8 */
void race_ordering_submit(uint32 index)
{
    sint32 paused = frozen.race && race_session.paused;
    sint32 capture = paused && gpu_get_raster();
    // pause can start after ordering_clear, skip the VRAM self-copy on this submission
    uint32 tail = ordering_tail[0][0];
    if (paused)
        ordering_tail[0][0] &= 0x00FFFFFFu;
    if (capture)
        gpu_set_linked_tag_observer(race_capture_tag, NULL);
    DrawOTag((uint32 *)race_ordering_end(index));
    if (paused)
        ordering_tail[0][0] = tail;
    if (capture)
    {
        gpu_set_linked_tag_observer(NULL, NULL);
        race_end_capture();
        frozen.brakes = 0;
    }
}

/* GTMAIN.EXE 80078B60 */
void race_frame_submit(uint32 alternate)
{
    race_ordering_submit((alternate ? race_frame.draw : race_frame.display));
}

/* GTMAIN.EXE 80078BF0 */
uint32 frame_links_reset(uint32 alternate)
{
    return race_packet_buffer_select((alternate ? race_frame.draw : race_frame.display));
}

/* GTMAIN.EXE 8006F900 */
uint32 race_frame_prepare(uint32 alternate)
{
    frame_tables_clear(alternate);
    return frame_links_reset(alternate);
}

/* GTMAIN.EXE 80078AB0 */
void frame_display_begin(void)
{
    ResetGraph(1);
    frame_environments_apply();
}

/* GTMAIN.EXE 80078AD8 */
void race_frame_swap(uint32 wait_mode)
{
    uint32 second = race_frame.draw, first = race_frame.display;
    race_frame.display = second;
    race_frame.draw = first;
    if (wait_mode == 1 || wait_mode == 2)
    {
        if (wait_mode == 2)
            DrawSync(0);
        frame_wait_missing();
    }
    frame_environments_apply();
    if (!race_frame.visible)
        race_display_mask_set(1);
}

static void main_frame_begin(void)
{
    frame_display_begin();
}

static void main_frame_prepare(void)
{
    race_frame_prepare(0);
}

static void main_frame_swap(void)
{
    race_frame_swap(0);
}

static void main_frame_submit(void)
{
    race_frame_submit(1);
}

static const GT_FRAME_RUN_PROFILE main_frame_profile = {&race_frame, main_frame_begin, main_frame_prepare, main_frame_swap, main_frame_submit};

sint32 frame_profile_run(FRAME_SCENE *scene, const GT_FRAME_RUN_PROFILE *profile)
{
    FRAME_BUFFERS *buffers = profile->buffers;
    sint32 result;
    buffers->scene = scene;
    HD_CLOCK clock = {0};
    sint32 previous_mode = xport_hd;
    frozen.race = scene->after_swap == race_frame_finish;
    profile->begin();
    for (;;)
    {
        gpu_frame_begin();
        uint32 steps = hd_clock_steps(&clock, frame_poll(), buffers->interval);
        sint32 active = xport_hd;
        result = 0;
        if (!steps && frozen.count)
            race_redraw();
        for (uint32 step = 0; step < steps; ++step)
        {
            frozen.count = 0;
            uint8 paused = race_session.paused;
            hd_begin_step(active);
            if (scene->before_prepare)
                scene->before_prepare();
            if (!scene->manual_submit)
                profile->prepare();
            result = scene->step();
            if (result)
            {
                hd_end_step(buffers);
                break;
            }
            if (!scene->reset_graph)
                DrawSync(0);
            if (scene->reset_graph)
                ResetGraph(1);
            if (scene->before_swap)
                scene->before_swap();
            profile->swap();
            if (scene->after_swap)
                scene->after_swap();
            if (!scene->manual_submit)
                profile->submit();
            hd_end_step(buffers);
            clock.cursor += clock.advance;
            if (previous_mode != active || (frozen.race && paused != race_session.paused))
            {
                previous_mode = active;
                clock.cursor = xport_frame();
                break;
            }
            if (buffers->interval && buffers->interval != clock.fields)
                break;
        }
        gpu_frame_end();
        if (result)
            break;
        // present the completed race page even on the first frame after HD
        sint32 show_draw = frozen.race && gpu_get_raster();
        if (show_draw)
            frame_display_apply(1);
        hd_present(hd_clock_phase(&clock));
        if (show_draw)
            frame_display_apply(0);
    }
    gpu_set_raster(1);
    if (frozen.race)
    {
        race_pause_release();
        hd_course_release();
    }
    DrawSync(0);
    buffers->scene = NULL;
    return result;
}

/* GTMAIN.EXE 8006F174 */
sint32 frame_run(FRAME_SCENE *context)
{
    FUNCTION_MARKER(0x8006F174, "GTMAIN.EXE");
    return frame_profile_run(context, &main_frame_profile);
}

uint32 loading_frames;

/* GTMAIN.EXE 80028968 */
sint32 race_loading_tick(void)
{
    uint32 value = loading_frames - 1;
    loading_frames = value;
    return value;
}

/* GTMAIN.EXE 80028984 */
sint32 race_loading_done(void)
{
    return loading_frames == 0;
}

/* GTMAIN.EXE 80028A60 */
sint32 race_pad_axes_reset(RACE_PAD *state)
{
    state->flags = (uint8)0;
    state->steering = (uint8)128;
    state->throttle = (uint8)0;
    state->brake = (uint8)0;
    return -128;
}

/* GTMAIN.EXE 80028A78 */
sint32 race_pad_reset(RACE_PAD *state)
{
    state->connected = (uint8)0;
    race_input_reset(&state->buttons, 15, 5);
    state->pressed = (uint16)0;
    state->held = (uint16)0;
    return race_pad_axes_reset(state);
}

/* GTMAIN.EXE 800288F4 */
sint32 race_loading_draw(void)
{
    sint32 width;
    uint8 *ordering_link;
    width = font_string_width_measure(3, race_messages.loading);
    text_font(3);
    race_text_color_set(0x808080);
    ordering_link = frame_ordering(0);
    return font_string_draw(ordering_link, (sint16)((sint32)(320u - width) >> 1), 108, race_messages.loading);
}

static sint32 loading_step(void)
{
    race_loading_tick();
    sint32 result = race_loading_done();
    if (!result)
    {
#if 0
        // legacy loading caption before the opening movie
        race_loading_draw();
#else
        if (race_status.initialized)
            race_loading_draw();
#endif
    }
    return result;
}

/* GTMAIN.EXE 80028994 */
sint32 race_loading_screen(void)
{
    static uint32 tables[2 * 32], packets[2 * 2048];
    FRAME_SCENE scene = {.step = loading_step};
    frame_tables_bind(tables, 32);
    packet_buffers(packets, 8192);
    race_display_mode_init(1);
    frame_enabled(1);
    race_background_draw(1, 0, 0, 0);
    frame_wait(1);
    race_display_mask_set(0);
    frame_wait(1);
    race_frame_reset(5);
    loading_frames = 4;
    return frame_run(&scene);
}

/* GTMAIN.EXE 8007A400 */
sint32 frame_init(uint32 mode)
{
    frame_clock_start(&race_frame, mode);
    return 0;
}

uint32 display_init(uint32 flags)
{
    return display_mode_init(flags, &race_frame, 1);
}

static void initial_ot_clear(uint32 index)
{
    ordering_clear(&race_frame.ordering, index, 0x80028994);
}

uint32 initial_frame(void)
{
    static uint32 tables[2 * 32], packets[2 * 2048];
    ordering_init(&race_frame.ordering, tables, 32);
    initial_ot_clear(0);
    initial_ot_clear(1);
    packet_buffers_publish(&race_frame, packets, 8192);
    display_init(1);
    race_frame.interval = 1;
    frame_background_draw(&race_frame, 1, 0, 0, 0);
    frame_wait(1);
    race_frame.visible = 0;
    SetDispMask(0);
    frame_wait(1);
    font_init(5);
    loading_frames = 4;
    return frame_engine();
}

static void initial_text_draw(void)
{
    sint32 width = font_string_width_measure(3, race_messages.loading);
    const char *text = race_messages.loading;
    uint32 character = (uint8)*text;
    uint32 index = race_frame.display;
    uint8 *table = race_ordering_end(index);
    uint8 *mode_packet = race_frame.cursor, *packet = mode_packet + 8;
    uint32 x = (sint32)(320u - width) >> 1;
    text_font(3);
    race_text_color_set(0x808080);
    ((uint32 *)mode_packet)[0] = 0x01000000;
    ((uint32 *)mode_packet)[1] = 0xE1000000 | race_text.page | gpu_display_status_get() & 0x600;
    AddPrim(table, mode_packet);
    while (character)
    {
        const FONT_GLYPH *glyph = &race_text.glyphs[character];
        if (glyph->height && packet > race_frame.end - 20)
            game_failure("loading glyph packet", 0x80072418);
        packet = font_emit_glyph(&race_text, mode_packet, packet, glyph, x, 108);
        character = (uint8) * ++text;
        x += 1 + font_glyph_width_measure(glyph, (uint8)character);
    }
    race_frame.cursor = packet;
}

static void frame_environments(void)
{
    uint32 display = race_frame.display;
    uint32 draw = race_frame.draw;
    PutDispEnv(&race_frame.screens[display]);
    PutDrawEnv(&race_frame.canvases[draw]);
}

static void frame_buffers(void)
{
    uint32 index = race_frame.display;
    initial_ot_clear(index);
    packet_buffer_select(&race_frame, index);
}

static void initial_begin(void)
{
    DrawSync(1);
    frame_environments();
}

static sint32 initial_step(void)
{
    race_loading_tick();
    sint32 result = race_loading_done();
    if (!result)
        initial_text_draw();
    return result;
}

static void initial_swap(void)
{
    uint32 index = race_frame.display;
    race_frame.display = race_frame.draw;
    race_frame.draw = index;
    frame_environments();
    if (!race_frame.visible)
    {
        race_frame.visible = 1;
        SetDispMask(1);
    }
}

uint32 frame_engine(void)
{
    static const GT_FRAME_RUN_PROFILE profile = {&race_frame, initial_begin, frame_buffers, initial_swap, main_frame_submit};
    FRAME_SCENE scene = {.step = initial_step};
    return frame_profile_run(&scene, &profile);
}
