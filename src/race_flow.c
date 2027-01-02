#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_state.h"
#include "hd.h"
#include "game_services.h"
#include "psx_gte.h"

static uint32 race_asr(uint32 value, uint32 bits)
{
    return (uint32)((sint32)value >> bits);
}

/* GTMAIN.EXE 8002B2A4 */
void race_stream_transition(sint32 previous, sint32 current)
{
    if (previous != current)
    {
        if (previous)
        {
            race_music_pause_pending();
            race_sound_callbacks_active();
        }
        else
        {
            gt_xa_pause(&race_stream);
            race_sound_callbacks_stopped();
        }
    }
    if (!gt_xa_active(&race_stream))
    {
        if (current)
            return;
        race_music_pause_pending();
    }
    if (!current)
        race_sound_update();
}

/* GTMAIN.EXE 8002B328 */
void race_frame_tick(void)
{
    sint32 mode, previous, current;
    race_input_poll();
    mode = (sint16)race_session.phase;
    previous = (sint8)race_session.paused;
    if (mode == 0)
        race_pause_input();
    else if (mode > 0 && mode < 3 || mode == 4)
        race_demo_input();
    current = (sint8)race_session.paused;
    race_stream_transition(previous, current);
    if (previous | current)
    {
        race_rumble_clear();
        return;
    }
    race_countdown_tick();
    race_mode_tick();
    race_cars_tick();
    race_hud_tick();
    race_camera_tick(&race_session.cameras[0], &driver_pads[0]);
    if (race_status.launch.run_mode == 2)
    {
        race_camera_tick(&race_session.cameras[1], &driver_pads[1]);
        race_split_screen_update();
    }
    race_pause_blink();
}

/* GTMAIN.EXE 8002D860 */
uint32 replay_stopped(const REPLAY_INPUT *stream)
{
    return stream ? stream->stopped : 1;
}

/* GTMAIN.EXE 8002B44C */
sint32 race_frame_status_check(void)
{
    if (race_session.replay == 1)
    {
        if (race_status.launch.run_mode == 2 && replay_stopped(race_session.recorders[1]) || replay_stopped(race_session.recorders[0]))
            return 3;
    }
    return (sint8)race_session.action;
}

/* GTMAIN.EXE 8002B4C0 */
void race_mode_prepare(void)
{
    uint32 state = race_session.replay;
    race_session.record_enabled = 1;
    if (!state)
    {
        race_rank_list_sort();
        race_player_positions();
        race_player_positions_latch();
    }
    switch (race_status.launch.run_mode)
    {
        case 0:
            race_mode0_prepare();
            break;
        case 1:
            race_summary_delay_begin();
            break;
        case 2:
            race_summary_delay_begin();
            break;
        case 3:
            event_results_begin();
            break;
        case 5:
            event_speed_maximum_select();
            return;
        default:
            return;
    }
    race_finish_music_start();
}

/* GTMAIN.EXE 8002B5A4 */
uint32 race_ordering_reset(void)
{
    if (race_session.split_screen)
    {
        race_ordering_clear(0);
        return race_packet_buffer_select(0);
    }
    return 0;
}

/* GTMAIN.EXE 800304A8 */
sint32 race_pause_draw(void)
{
    uint8 *link;
    sint32 result;
    if (!((sint16)race_session.countdown_ticks))
        return 0;
    if (race_session.replay != 1)
        return 1;
    link = render_layers.race_hud.current;
    race_label_font3_draw(link, 68, 0x808080, 6);
    result = (sint8)race_session.timing.replay_blink;
    if (result >= 0)
    {
        return race_label_font3_draw(link, 96, 0x808080, 2);
    }
    return result;
}

/* GTMAIN.EXE 80030548 */
void race_hud_draw(void)
{
    race_banner_draw();
    if (race_session.assist)
        race_choice_boxes_draw();
    switch (race_status.launch.run_mode)
    {
        case 0:
            race_standard_hud_draw();
            break;
        case 1:
            arcade_summary_draw();
            break;
        case 2:
            race_signed_text_if_enabled();
            race_countdown_text_draw(render_layers.race_hud.current, 110);
            break;
        case 3:
            race_phase_hud_draw();
            break;
        case 4:
            license_screen_draw();
            break;
        case 5:
            event_speed_summary_draw();
            break;
        default:
            break;
    }
}

/* GTMAIN.EXE 8002D1D0 */
void race_menu_draw(void)
{
    sint16 bounds[4];
    char formatted[256];
    sint32 x;
    sint32 y;
    uint32 width;
    sint32 count;
    sint32 selected;
    uint8 *ordering, *packet, *link;
    uint32 blink, index;
    if (!(sint8)race_session.paused || (sint16)race_session.phase)
        return;
    y = pause_menu.y;
    ordering = render_layers.race_tiles.current;
    x = pause_menu.x;
    bounds[0] = (sint16)x;
    bounds[1] = (sint16)y;
    width = pause_menu.width;
    bounds[2] = (sint16)(x + width);
    bounds[3] = (sint16)(y + (uint32)pause_menu.height);
    packet = packet_page_set(ordering, 64);
    link = packet_rectangle_draw(packet, bounds, 0x02606060);
    text_font(1);
    y += 3u;
    blink = pause_menu.blink;
    count = pause_menu.count;
    selected = pause_menu.selected;
    pause_menu.blink = blink + 1;
    for (index = 0; (sint32)index < count; ++index)
    {
        uint32 entry = pause_menu.items[index];
        const char *text = pause_item_text(entry);
        uint32 text_width;
        race_text_color_set(((blink & 1 && (sint32)index == selected) ? 128 : 0x00808080));
        if (entry == 7)
        {
            const char *second = race_status.profile.options.hud ? race_strings.off : race_strings.on;
            snprintf(formatted, sizeof(formatted), "%s %s", text, second);
            text_width = font_string_width_measure(1, formatted);
            race_text_draw(link, (sint16)(x + race_asr(width - text_width, 1)), (sint16)y, formatted);
        }
        else
        {
            text_width = font_string_width_measure(1, text);
            font_string_draw(link, (sint16)(x + race_asr(width - text_width, 1)), (sint16)y, text);
        }
        y += 10u;
    }
}

/* GTMAIN.EXE 8002B620 */
void race_overlay_draw(sint32 player)
{
    uint32 y;
    if (race_session.cameras[player].hide_hud)
        race_pause_draw();
    else
        race_hud_draw();
    race_menu_draw();
    y = race_frame.display ? 240 : 0;
    packet_draw_area_set(render_layers.race_hud.current, y << 11, y << 10, (y + 239) << 10 | 319);
}

/* GTMAIN.EXE 8002B8D8 */
void race_view_draw(sint32 view_index)
{
    const RACE_CAMERA *view = race_session.view_camera;
    uint32 horizontal, vertical, y;
    render_view_copy(&view->pose);
    render_fog_set(0, 256, 0);
    horizontal = (uint32)(uint16)view->pose.center_x << 16;
    gte_ctc2(((uint16)view->pose.distance), 26);
    vertical = (uint32)(uint16)view->pose.center_y << 16;
    gte_ctc2(horizontal, 24);
    gte_ctc2(vertical, 25);
    hd_race_view(view_index);
    background_draw(render_layers.race_viewport.current, view_index);
    uint8 *radial = race_frame.cursor;
    uint32 visible = course_scene_draw(render_layers.race_course.current, 0);
    hd_replaced_packets(radial);
    course_scenery_draw(visible);
    race_cars_draw();
    uint8 *effects = race_frame.cursor;
    race_effects_draw();
    hd_replaced_packets(effects);
    if (view_index)
    {
        if (!view->hide_hud)
            race_player_hud_draw(view_index - 1u, view->car);
        y = race_frame.display ? 240 : 0;
        if (view_index == 1)
            y += 120;
        packet_draw_area_set(render_layers.race_viewport.current + 4, y << 11, y << 10, (y + 119 & 511) << 10 | 319);
    }
    if ((sint8)race_session.demo_overlay && driver_demo_active())
        race_demo_view_draw();
}

/* GTMAIN.EXE 8002BB8C */
void race_updates_reset(void)
{
    race_time_reset();
    race_lap_history_reset();
    race_split_reset();
    race_best_reset();
    race_assist_reset();
    race_timers_reset();
}

/* GTMAIN.EXE 8002BEB4 */
uint32 race_messages_load(void)
{
    uint8 directory[2048];
    uint32 language = race_status.language;
    ARCHIVE_TABLE table = archive_open("messages.dat", directory, sizeof(directory));
    if (language >= 6 || archive_section(&table, language).size != sizeof(race_messages) || archive_section(&table, language + 6).size != sizeof(race_strings))
        game_failure("race language", language);
    uint8 *messages = archive_read_section("messages.dat", &table, language);
    memcpy(&race_messages, messages, sizeof(race_messages));
    free(messages);
    messages = archive_read_section("messages.dat", &table, language + 6);
    memcpy(&race_strings, messages, sizeof(race_strings));
    free(messages);
    if (race_status.launch.exec_mode == 2 && race_status.launch.run_mode == 4)
    {
        uint32 bytes = archive_section(&table, language + 18).size;
        messages = archive_read_section("messages.dat", &table, language + 18);
        license_lessons_load(messages, bytes);
        free(messages);
        return bytes;
    }
    return 1026;
}

/* GTMAIN.EXE 8002BF84 */
sint32 race_point_rotate(uint32 *point, uint32 angle, sint32 origin_x, sint32 origin_y)
{
    uint32 x = (sint16)*point;
    uint32 c = angle_cos(angle);
    uint32 xc = x * c;
    uint32 y = (sint16)(*point >> 16);
    uint32 yc = y * c;
    uint32 s = angle_sin(angle);
    uint32 ys = y * s;
    uint32 xs = x * s;
    uint32 rotated_x = race_asr(race_asr(xc, 12) - race_asr(ys, 12) + 576, 4);
    uint32 rotated_y = race_asr(race_asr(yc, 12) + race_asr(xs, 12) + 576, 4);
    *point = (uint16)(origin_x + rotated_x) | (origin_y + rotated_y) << 16;
    return rotated_x;
}

/* GTMAIN.EXE 800306E8 */
uint32 race_labels_draw(uint8 *ordering, sint32 y, uint32 mode, uint32 second_line)
{
    if (race_session.countdown_seconds)
    {
        race_label_font3_draw(ordering, y, 0x808080, (mode == 0 ? 4 : mode == 1 ? 6 : 3));
        y += 28u;
        if (second_line)
            race_label_font3_draw(ordering, y, 0x808080, mode == 1 ? 7 : 5);
        y += 44u;
    }
    else
        y = y + (mode ? 56 : 28u);
    return race_countdown_text_draw(ordering, y);
}

/* GTMAIN.EXE 80030198 */
void race_times_draw(uint8 *ordering)
{
    const uint8 *first = race_frame.cursor;
    race_current_time_draw(ordering, 16, 48);
    race_lap_times_draw(ordering, 16, 70);
    hd_hud_edge(first, -1);
    first = race_frame.cursor;
    race_best_time_draw(ordering, 224, 16);
    race_record_time_draw(ordering, 224, 38);
    hd_hud_edge(first, 1);
}

/* GTMAIN.EXE 8002E32C */
uint32 race_record_label_draw(void)
{
    sint32 enabled = (sint16)race_session.timing.message_ticks;
    if (!enabled)
        return enabled;
    return race_record_text_draw(((sint16)race_session.timing.message_style), race_captions.record);
}

/* GTMAIN.EXE 80030424 */
uint32 race_driver_hud_draw(uint8 *ordering)
{
    const uint8 *first = race_frame.cursor;
    race_instruments_draw(ordering, 238, 150, race_session.vehicles);
    hd_hud_edge(first, 1);
    race_status_draw(ordering, 68, race_session.vehicles);
    first = race_frame.cursor;
    race_lap_counter_draw(ordering, 16, 16, race_session.vehicles);
    race_position_hud_draw(ordering, race_session.vehicles);
    uint32 result = race_minimap_draw(ordering, 16, 144);
    hd_hud_edge(first, -1);
    return result;
}

/* GTMAIN.EXE 8003061C */
sint32 race_countdown_text_draw(uint8 *ordering, sint32 y)
{
    sint32 enabled = (sint16)race_session.countdown_ticks;
    sint32 count = (sint16)race_session.countdown_seconds;
    uint32 sequence;
    if (!enabled)
        return enabled;
    if (count >= 4)
        return 0;
    text_font(3);
    sequence = race_captions.countdown_color++;
    race_text_color_set(((sequence & 1) ? 0x8080 : 0x80));
    if (count)
    {
        uint32 words[1] = {(uint32)count};
        FORMAT_ARGUMENTS arguments = {words, 0, 1, 0};
        return text_format(ordering, 151, (sint16)y, "%d", &arguments);
    }
    return font_string_draw(ordering, race_captions.headings[0].x, y, race_captions.headings[0].text);
}

/* GTMAIN.EXE 8002D8F8 */
void race_current_time_draw(uint8 *ordering, sint32 x, sint32 y)
{
    text_font(1);
    race_text_color_set(0x4080);
    font_string_draw(ordering, x, y, race_messages.total_time);
    race_text_draw(ordering, (sint16)x, (sint16)(y + 10u), race_captions.total);
}

/* GTMAIN.EXE 8002DA30 */
sint32 race_lap_times_draw(uint8 *ordering, sint32 x, sint32 y)
{
    sint32 count, lap, first, result, index;
    char text[40];
    text_font(1);
    race_text_color_set(0x4080);
    font_string_draw(ordering, x, y, race_messages.lap_time);
    count = (sint16)race_session.laps;
    lap = (sint8)race_session.timing.lap_count;
    if (!count)
        count = 100;
    first = lap < count ? lap - 2 : count - 3;
    result = count < 3;
    if (first < 0)
        first = 0;
    if (count >= 3)
        count = 3;
    for (index = 0; index < count;)
    {
        if (first + index >= 100)
        {
            game_failure("lap display index", (uint32)(first + index));
        }
        uint32 time = race_session.timing.lap_times[first + index];
        y += 10u;
        ++index;
        time_string_format(text, time);
        race_text_draw(ordering, x, y, text);
        result = index < count;
    }
    return result;
}

/* GTMAIN.EXE 8002DBE4 */
uint32 race_best_time_draw(uint8 *ordering, sint32 x, sint32 y)
{
    text_font(1);
    race_text_color_set(0x4080);
    font_string_draw(ordering, x, y, race_messages.total_record);
    return race_text_draw(ordering, (sint16)x, (sint16)(y + 10u), race_captions.split);
}

/* GTMAIN.EXE 8002DCF8 */
void race_record_time_draw(uint8 *ordering, sint32 x, sint32 y)
{
    text_font(1);
    race_text_color_set(0x4080);
    font_string_draw(ordering, x, y, race_messages.fastest_lap);
    race_text_draw(ordering, (sint16)x, (sint16)(y + 10u), race_captions.best);
}

/* GTMAIN.EXE 8002C264 */
uint32 race_gear_draw(uint8 *ordering, sint32 x, sint32 y, const sint16 *bounds, RACE_VEHICLE *car)
{
    uint32 gear = car->dynamics.gear, mode = car->dynamics.shift_mode;
    char text[8];
    text[0] = gear ? (char)(gear + 48) : 'R';
    text[1] = 0;
    text_font(2);
    race_text_color_set(mode == 1 ? 0x4080 : 0x2040);
    race_text_draw(ordering, x, y, text);
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering, bounds, 0));
}

/* GTMAIN.EXE 8002FCD4 */
sint32 race_lap_counter_draw(uint8 *ordering, sint32 x, sint32 y, RACE_VEHICLE *car)
{
    sint32 lap = (sint16)car->dynamics.lap, total, configured;
    char text[32];
    if (lap <= 0)
        lap = 1;
    configured = (sint16)race_session.laps;
    total = lap;
    if (configured > 0)
        total = configured;
    if (total < lap)
        lap = total;
    if (lap >= 100)
        lap = 99;
    if (total >= 100)
        total = 99;
    race_text_color_set(0x4080);
    text_font(1);
    font_string_draw(ordering, x, y, race_messages.lap);
    snprintf(text, sizeof(text), "%d/%d", lap, total);
    text_font(2);
    return font_string_draw(ordering, x, y + 9u, text);
}

/* GTMAIN.EXE 8002FBA8 */
uint32 race_position_draw(uint8 *ordering, sint32 x, sint32 y, const sint16 corners[4], RACE_VEHICLE *car)
{
    sint32 position = (sint8)car->dynamics.rank;
    const char *suffix;
    char text[8];
    if (position)
        --position;
    suffix = race_ordinal(position);
    text[0] = (char)(position + 49u);
    text[1] = 0;
    race_text_color_set(0x4080);
    text_font(3);
    font_string_draw(ordering, x + 3u, y, text);
    text_font(2);
    font_string_draw(ordering, x + 16u, y + 7u, suffix + 1);
    return gpu_packet_link((uintptr)packet_rectangle_draw(ordering, corners, 0));
}

/* GTMAIN.EXE 8002FC74 */
uint32 race_position_hud_draw(uint8 *ordering, RACE_VEHICLE *car)
{
    static const sint16 rank_box[4] = {64, 16, 98, 40};
    if ((uint32)race_status.launch.run_mode == 1)
        return 1;
    if ((uint32)race_status.launch.run_mode == 3 && race_status.launch.variant == 2)
        return 2;
    return race_position_draw(ordering, 64, 16, rank_box, car);
}

/* GTMAIN.EXE 800301F4 */
uint32 race_minimap_draw(uint8 *ordering, sint32 x, sint32 y)
{
    uint32 disabled = race_status.profile.options.hide_minimap;
    sint32 initial, index, active = 0;
    uint32 left;

    struct
    {
        sint16 outline[4], center[4];
    } boxes[ROSTER_CAPACITY];

    uint8 visible[ROSTER_CAPACITY] = {0};
    if (disabled)
        return disabled;

    left = x - 16u;
    initial = race_roster.active_count;
    if ((uint32)initial > ROSTER_CAPACITY)
        game_failure("minimap slots", (uint32)initial);
    if (initial > 0)
    {
        index = 0;
        do
        {
            RACE_VEHICLE *car = &race_session.vehicles[index];
            if (car->flags & 1)
            {
                ++active;
                const MODEL_POSE *pose = &race_session.visibility[index].pose;
                sint32 px = (sint16)(pose->position[0] >> 16), pz = (sint16)(pose->position[2] >> 16);
                uint32 mx = left + ((px * 163) >> 12) + 48;
                uint32 my = y - (((pz * 163) >> 12) - 48u);
                visible[index] = 1;
                sint16 *outline = boxes[index].outline;
                sint16 *center = boxes[index].center;
                outline[0] = (sint16)(mx - 2);
                outline[1] = (sint16)(my - 2);
                outline[2] = (sint16)(mx + 1);
                outline[3] = (sint16)(my + 1);
                center[0] = (sint16)(mx - 1);
                center[1] = (sint16)(my - 1);
                center[2] = (sint16)mx;
                center[3] = (sint16)my;
            }
            ++index;
        } while (index < initial);
    }
    XASSERT(visible[0]);
    if (visible[0])
    {
        packet_rectangle_draw(ordering, boxes[0].center, 255);
        packet_rectangle_draw(ordering, boxes[0].outline, 0);
    }
    for (index = 1; index < active; ++index)
    {
        XASSERT(visible[index]);
        if (visible[index])
            packet_rectangle_draw(ordering, boxes[index].center, 65280);
    }
    for (index = 1; index < active; ++index)
    {
        if (visible[index])
            packet_rectangle_draw(ordering, boxes[index].outline, 0);
    }
    packet_sprite_draw(ordering, left & 65535 | (y + 16u) << 16, 0x181A1080, 0x00500060, 0x00808080);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 518));
}
