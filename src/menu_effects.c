#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

/* GTMAIN.EXE 8003A6A4 */
sint32 menu_effect_context_bind(RACE_PAGE *descriptor)
{
    race_action_run(descriptor->enter);
    race_navigation.depth = 0;
    race_navigation.pages[0].race = descriptor;
    race_navigation.width = 320;
    race_navigation.height = 208;
    race_navigation.horizontal_step = 20;
    race_navigation.full_screen = 0;
    race_navigation.vertical_step = 13;
    return 13;
}

MENU_EFFECTS menu_effects;

/* GTMAIN.EXE 8001C678 */
sint32 camera_resource_reset(void)
{
    race_resources.camera = 0xFFFFFFFF;
    return -1;
}

/* GTMAIN.EXE 8003A3F0 */
sint32 menu_effect_tick(void)
{
    uint32 next = menu_effects.effect_ticks - 1;
    menu_effects.effect_ticks = (uint8)next;
    return (sint32)(next << 24) < 1 ? 7 : 0;
}

/* GTMAIN.EXE 8003A63C */
uint32 menu_panel_special_bind(RACE_PAGE *descriptor)
{
    race_action_run(descriptor->enter);
    race_navigation.full_screen = 1;
    race_navigation.width = 320;
    race_navigation.height = 240;
    race_navigation.horizontal_step = 27;
    race_navigation.depth = 0;
    race_navigation.pages[0].race = descriptor;
    race_navigation.vertical_step = 12;
    return 12;
}

/* GTMAIN.EXE 8003A344 */
uint32 menu_effect_begin(void)
{
    uint32 next;
    if (!(sint8)menu_effects.effect_wait)
    {
        menu_push(menu_effects.effect_page);
        return 3;
    }
    next = menu_effects.effect_ticks - 1;
    menu_effects.effect_ticks = (uint8)next;
    return (sint32)(next << 24) > 0 ? 0 : 7;
}

static uint32 progress_outline_draw(uint8 *ordering, const sint16 *corners, uint32 color)
{
    return packet_outline_draw(ordering, corners, color);
}

static sint32 progress_span(uint32 value, uint32 total)
{
    return (sint32)(value * 288) / (sint32)total;
}

/* GTMAIN.EXE 80048660 */
uint32 menu_progress_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, uint32 show_pending)
{
    const REPLAY_DIRECTORY *state = replay_menu.directory;
    uint32 current = state->used, total = state->capacity;
    uint32 color;
    sint32 full_span, count, width;
    sint16 corners[4];
    char formatted[256];
    if (!total)
        game_failure("GTMAIN original progress division break7", 0x800486B8);
    full_span = progress_span(current, total);
    count = state->count;
    text_flags_set(0);
    race_text_color_set(menu_palette_color_get(6, (intensity >> 1) - (intensity >> 3)));
    text_font(1);
    if (show_pending)
    {
        snprintf(formatted, sizeof(formatted), race_strings.need_sector, (sint16)replay_menu.required_blocks);
        width = font_string_width_measure(1, formatted);
        font_string_draw(ordering, x - (width - 136u), y, formatted);
    }
    snprintf(formatted, sizeof(formatted), race_strings.free_sector, count, (sint32)(total - current), (sint32)total);
    width = font_string_width_measure(1, formatted);
    font_string_draw(ordering, x - (uint32)(width >> 1), y + 9u, formatted);
    if (show_pending)
    {
        uint32 delta = current;
        uint32 pending;
        if ((uint32)selection < (uint32)count)
            delta -= state->entries[selection].blocks;
        pending = delta + ((sint16)replay_menu.required_blocks);
        if ((sint32)total >= (sint32)pending)
        {
            uint32 start = progress_span(delta, total);
            uint32 end = progress_span(pending, total);
            if (count >= selection)
            {
                corners[0] = (sint16)(x + start - 144);
                corners[1] = (sint16)(y + 19u);
                corners[2] = (sint16)(x + end - 145);
                corners[3] = (sint16)(y + 20u);
                packet_rectangle_draw(ordering, corners, (uint32)intensity << 7 & 0xFF00 | (uint32)(uint8)intensity << 16 | 0x02000000);
            }
        }
    }
    packet_page_set(ordering, 0x220);
    if ((uint32)selection < (uint32)count)
    {
        uint32 end = progress_span(current, total);
        uint32 start = progress_span(current - state->entries[selection].blocks, total);
        if (count >= selection)
        {
            corners[0] = (sint16)(x + start - 144);
            corners[1] = (sint16)(y + 19u);
            corners[2] = (sint16)(x + end - 145);
            corners[3] = (sint16)(y + 20u);
            packet_rectangle_draw(ordering, corners, 0x02000000);
            packet_page_set(ordering, 0x200);
        }
    }
    if (full_span > 0)
    {
        corners[0] = (sint16)(x - 144u);
        corners[1] = (sint16)(y + 19u);
        corners[2] = (sint16)(x + (uint32)full_span - 145);
        corners[3] = (sint16)(y + 20u);
        color = menu_palette_color_get(4, intensity);
        packet_rectangle_draw(ordering, corners, color);
    }
    corners[0] = (sint16)(x - 145u);
    corners[1] = (sint16)(y + 18u);
    corners[2] = (sint16)(x + 144u);
    corners[3] = (sint16)(y + 21u);
    color = menu_gray((uint8)(intensity >> 2));
    progress_outline_draw(ordering, corners, color);
    color = menu_gray(1);
    packet_rectangle_draw(ordering, corners, color);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 0x220));
}

/* Shared zero-result callbacks */
/* GTMAIN.EXE 80035D88 */
/* GTMAIN.EXE 8003A3AC */
/* GTMAIN.EXE 8003A41C */
/* GTMAIN.EXE 80044B20 */
/* GTMAIN.EXE 8004A990 */
/* GTMENU.EXE 800185F0 */
/* GTMENU.EXE 800185F8 */
/* GTOS.EXE 80010590 */
/* GTOS.EXE 80010598 */
/* GTOS.EXE 800146AC */
/* GTOS.EXE 80017CC4 */
/* GTOS.EXE 80017D34 */
/* GTOS.EXE 800229E4 */
sint32 menu_default_callback(void)
{
    return 0;
}

/* GTMAIN.EXE 80048558 */
char *menu_archive_buffer(void)
{
    return replay_editor.text;
}

/* GTMAIN.EXE 8003A258 */
void race_effect_target(RACE_PAGE *page)
{
    menu_effects.effect_page = page;
}

/* GTMAIN.EXE 8003A424 */
sint32 menu_effect_restart(void)
{
    menu_effects.effect_ticks = 24;
    return 0;
}

/* GTMAIN.EXE 8003A3B4 */
sint32 menu_effect_reset(void)
{
    menu_effects.effect_ticks = 24;
    menu_effects.effect_wait = 0;
    return 0;
}

/* GTMAIN.EXE 80032164 */
uint32 menu_phase_tick(void)
{
    uint32 next = result_panel.angle + 10, result = result_panel.angle - 4086;
    result_panel.angle = (uint16)next;
    if ((sint16)next >= 4096)
        result_panel.angle = (uint16)result;
    return result;
}

/* GTMAIN.EXE 80032460 */
uint32 menu_counters_tick(void)
{
    sint32 value = (sint16)result_panel.lap_timer;
    uint32 phase;
    if (value > 0)
        result_panel.lap_timer = (uint16)(value - 1u);
    value = (sint16)result_panel.total_timer;
    if (value > 0)
        result_panel.total_timer = (uint16)(value - 1u);
    phase = result_panel.palette_frame + 1 & 3;
    result_panel.palette_frame = (uint8)phase;
    return phase;
}

/* GTMAIN.EXE 800324C4 */
sint32 menu_descriptor_lookup(const MENU_LAYOUT_ROWS *descriptor, sint32 selector, uint32 *brightness)
{
    for (uint32 i = 0; i < 24; ++i)
    {
        sint32 key = descriptor->selected[i];
        if (key < 0)
            break;
        if (selector == key)
        {
            *brightness = descriptor->brightness[i];
            return descriptor->y[i];
        }
    }
    return -256;
}

uint32 menu_effect_fade_begin(void)
{
    FUNCTION_MARKER(0x8003A3D0, "GTMAIN.EXE");
    menu_effects.effect_wait = 1;
    menu_effects.effect_ticks = 24;
    return 0;
}

uint32 menu_text_cells_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 cell_width, sint32 font)
{
    char glyph[2] = {0};
    sint32 character, gap;
    FUNCTION_MARKER(0x8003A95C, "GTMAIN.EXE");
    character = (sint8)*text;
    while (character)
    {
        glyph[0] = (char)character;
        ++text;
        gap = cell_width - (uint32)font_string_width_measure(font, glyph);
        font_string_draw(ordering, x + (uint32)(gap >> 1), y, glyph);
        x += (uint32)cell_width;
        character = (sint8)*text;
    }
    return 0;
}

uint32 packet_flat_triangle_draw(uint8 *ordering, const uint32 coordinates[3], uint32 color)
{
    uint8 *packet;
    uint32 value;
    FUNCTION_MARKER(0x8003B54C, "GTMAIN.EXE");
    packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x04000000;
    ((uint32 *)packet)[1] = color & 0x00FFFFFF | 0x20000000;
    value = coordinates[0];
    ((uint32 *)packet)[2] = value;
    value = coordinates[1];
    ((uint32 *)packet)[3] = value;
    value = coordinates[2];
    ((uint32 *)packet)[4] = value;
    uint32 previous = ((uint32)getaddr(ordering) << 8) | gpu_packet_link((uintptr)ordering) + 2 & 255;
    AddPrim(ordering, packet);
    race_frame.cursor = packet + 20;
    return previous;
}

uint32 race_specification_summary(CAR_SPECIFICATION *specification, GEAR_SUMMARY *values, ENGINE_SUMMARY *detail)
{
    ENGINE_PARAMETERS engine = {0};
    GEARBOX gearbox = {0};
    FUNCTION_MARKER(0x80058BB0, "GTMAIN.EXE");
    race_engine_curve_initialize(specification, &engine, 0);
    race_transmission_initialize(specification, &gearbox, &engine);
    race_engine_curve_summary(&engine, detail);
    race_transmission_summary(&gearbox, &engine, values);
    return detail->peak_power;
}

uint32 race_transmission_summary(const GEARBOX *transmission, const ENGINE_PARAMETERS *curve, GEAR_SUMMARY *values)
{
    uint32 count, gear, rpm;
    sint32 scaled;
    FUNCTION_MARKER(0x80058948, "GTMAIN.EXE");
    count = transmission->count;
    if (!count || count > 7)
        game_failure("gear summary", count);
    values->count = count;
    for (gear = 1; gear <= count; ++gear)
    {
        rpm = gear == 1 ? 1000 : transmission->shift_rpm[gear + 5];
        values->start_rpm[gear - 1] = (uint16)rpm;
        scaled = (uint32)((sint64)(sint32)int64_divide((sint64)((rpm << 12) / 60) * 4096, ((sint32)transmission->speed_ratio[gear]), 0x80058A14) * 9164 / 4096);
        values->start_speed[gear - 1] = (uint16)(scaled >> 12);
        rpm = gear == count ? curve->cutoff : transmission->shift_rpm[gear];
        values->end_rpm[gear - 1] = (uint16)rpm;
        scaled = (uint32)((sint64)(sint32)int64_divide((sint64)((rpm << 12) / 60) * 4096, ((sint32)transmission->speed_ratio[gear]), 0x80058AD0) * 9164 / 4096);
        values->end_speed[gear - 1] = (uint16)(scaled >> 12);
    }
    return count != 0;
}

uint32 race_engine_curve_summary(const ENGINE_PARAMETERS *curve, ENGINE_SUMMARY *detail)
{
    sint32 count, index, rpm, value, torque_base, torque, power, quotient;
    sint32 peak_power = 0, peak_power_rpm = 0, peak_torque = 0, peak_torque_rpm = 0;
    sint32 product;
    uint32 sample = 0;
    uint32 result;
    FUNCTION_MARKER(0x8005ECF4, "GTMAIN.EXE");
    count = (sint16)curve->torque.count;
    if (count < 2 || count > 16)
        game_failure("engine summary", count);
    detail->count = (uint16)count;
    for (index = 0; index < count; ++index)
    {
        rpm = ((sint32)(curve->torque.x[index] * 60) / 4096 + 50) / 100 * 100;
        detail->rpm[index] = (uint16)rpm;
    }
    rpm = (sint16)detail->rpm[0];
    result = curve->cutoff < rpm;
    while (!result)
    {
        value = race_curve32(&curve->torque, (sint32)((uint32)rpm << 12) / 60);
        torque_base = (sint32)((uint32)value * 10) / 39;
        quotient = (uint32)int64_divide((sint64)value * 4096, 40141, 0x8005EE58);
        torque = (sint32)((uint32)torque_base * 72329) / 10000;
        product = (uint32)int64_divide((sint64)(sint32)((sint64)quotient * rpm / 4096) * 4096, 2864, 0x8005EEF4) * 1000;
        power = ((sint32)((uint64)((sint64)product * 0x2050C9F9) >> 32) >> 7) - (product >> 31);
        if (sample < (uint32)count && (sint16)detail->rpm[sample] == rpm)
        {
            detail->power[sample] = (uint16)power;
            detail->torque[sample] = (uint16)torque;
            ++sample;
        }
        if (peak_torque < torque)
        {
            peak_torque = torque;
            peak_torque_rpm = rpm;
        }
        if (peak_power < power)
        {
            peak_power = power;
            peak_power_rpm = rpm;
        }
        rpm = (uint32)rpm + 100;
        result = curve->cutoff < rpm;
    }
    if (sample != (uint32)count)
        game_failure("engine sample range", sample);
    detail->peak_power = (uint16)peak_power;
    detail->power_rpm = (uint16)peak_power_rpm;
    detail->peak_torque = (uint16)peak_torque;
    detail->torque_rpm = (uint16)peak_torque_rpm;
    return result;
}

uint32 packet_triangle_up(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8003B5B8, "GTMAIN.EXE");
    uint32 coordinates[3] = {(uint16)x | (uint32)y << 16, (uint16)((uint32)x + 6) | ((uint32)y + 6) << 16, (uint16)((uint32)x - 6) | ((uint32)y + 6) << 16};
    return packet_flat_triangle_draw(ordering, coordinates, color);
}

uint32 packet_triangle_down(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8003B600, "GTMAIN.EXE");
    uint32 coordinates[3] = {(uint16)((uint32)x - 6) | ((uint32)y - 6) << 16, (uint16)((uint32)x + 6) | ((uint32)y - 6) << 16, (uint16)x | (uint32)y << 16};
    return packet_flat_triangle_draw(ordering, coordinates, color);
}

uint32 packet_triangle_right(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8003B648, "GTMAIN.EXE");
    uint32 coordinates[3] = {(uint16)((uint32)x - 6) | ((uint32)y - 6) << 16, (uint16)x | (uint32)y << 16, (uint16)((uint32)x - 6) | ((uint32)y + 6) << 16};
    return packet_flat_triangle_draw(ordering, coordinates, color);
}
