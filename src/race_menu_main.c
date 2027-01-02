#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "game_services.h"
#include "pit_menu.h"
#include "replay.h"
#include "xport_trace.h"

/* GTMAIN.EXE 8003A438 */
static sint32 menu_frame_buffers_initialize(void)
{
    static uint32 tables[2 * 5120], packets[2 * 16384];
    frame_tables_bind(tables, 5120);
    packet_buffers(packets, 65536);
    printf("otag 1 : %x\n", 0x801A8FDC);
    printf("otag 2 : %x\n", 0x801ADFDC);
    printf("otag size : %x\n", 0x1400u);
    printf("packet 1 : %x\n", 0x801B2FDC);
    printf("packet 2 : %x\n", 0x801C2FDC);
    printf("packet size : %x\n", 0x10000u);
    printf("save data area : %x (size=%x)\n", 0x801D2FDC, 0x1F000u);
    return printf("kanji cache area : %x (size=%x)\n", 0x801F3FDC, 0x801F480C);
}

static sint32 race_menu_step(void)
{
    menu_tick();
    sint32 result = menu_exit_requested();
    if (!result)
        menu_draw();
    return result;
}

/* GTMAIN.EXE 8003A540 */
void menu_frame_context_initialize(FRAME_SCENE *context)
{
    menu_frame_buffers_initialize();
    race_display_mode_init(1);
    frame_enabled(1);
    race_background_draw(1, 0, 0, 0);
    race_frame_reset(5);
    *context = (FRAME_SCENE){.step = race_menu_step, .after_swap = menu_overlay_tick};
}

/* GTMAIN.EXE 8003A5E8 */
uint32 menu_input_context_initialize(void)
{
    uint32 result;
    render_layers.race_menu = (ORDERING_LAYER){.count = 4097};
    race_ordering_node_insert(&render_layers.race_menu);
    race_input_reset(&race_menu_pads[0], 30, 10);
    result = race_input_reset(&race_menu_pads[1], 30, 10);
    race_navigation.exit_requested = 0;
    race_navigation.motion = 0;
    return result;
}

/* GTMAIN.EXE 8003A720 */
sint32 menu_frame_run(void)
{
    FRAME_SCENE scene;
    menu_effects.asset_active = 0;
    menu_frame_context_initialize(&scene);
    menu_input_context_initialize();
    /* The frame loop consumes the initialized native context */
    return frame_run(&scene) == 2 ? -1 : 0;
}

/* GTMAIN.EXE 8003CC24 */
void machine_request_bind(MACHINE_REQUEST *request, uint8 release_asset, RACE_PAGE *target, uint8 style, uint8 mode)
{
    menu_effects.machine_request = request;
    request->release_asset = release_asset;
    request->target = target;
    request->mode = mode;
    race_pages.machine.palette = style;
}

/* Observed dependency GTMAIN.EXE 8001F900 */
static void menu_bootstrap_finish(void)
{
    race_settings_reset();
}

/* GTMAIN.EXE 800272A8 */
uint32 menu_status_reset(void)
{
    uint32 status = race_status.profile.options.camera_scale;
    race_session.reference = identity_rotation;
    if (!status)
        race_status.profile.options.camera_scale = 214;
#if 0
    // legacy 30 Hz race simulation and input, two fields per tick
    race_session.frame_interval = 2;
#else
    // use one field in both renderers, saved replays restore their recorded interval
    race_session.frame_interval = 1;
#endif
    race_session.solo_trial = 0;
    race_session.music_track = 0;
    return 6;
}

/* GTMAIN.EXE 80027330 */
void menu_bootstrap(void)
{
    race_display_mode_init(1);
    race_display_mask_set(0);
    frame_wait(1);
    race_frame_reset(5);
    race_loading_screen();
    race_music_init();
    race_sound_volume_apply();
    roster_reset();
    menu_bootstrap_finish();
}

MENU_NAVIGATION race_navigation, arcade_navigation;
RACE_PAGES race_pages;
ARCADE_MESSAGES arcade_strings;
_Static_assert(sizeof(ARCADE_MESSAGES) == 2400, "arcade messages");

uint32 race_action_run(PAGE_ACTION action)
{
    if (action.run)
        return action.run();
    return action.run_signed();
}

void race_pages_reset(void)
{
    static const RACE_PAGES initial = {
        .laps = {race_strings.results, 2, 12, {NULL, menu_result_list_tick}, {menu_lap_results_prepare, NULL}, {NULL, menu_default_callback}, .draw_page = menu_lap_results_draw},
        .duel = {race_strings.results, 2, 14, {menu_result_plateau_tick, NULL}, {menu_replay_caption_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_result_plateau_draw},
        .results = {race_strings.results, 2, 22, {menu_result_reveal_tick, NULL}, {menu_result_prepare, NULL}, {NULL, menu_default_callback}, .draw = menu_result_draw},
        .entry = {race_strings.enter_name, 2, 12, {NULL, menu_name_commit_tick}, {menu_result_name_request_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_result_name_draw},
        .reward = {race_strings.bonus_credits, 2, 18, {NULL, menu_reward_tick}, {menu_reward_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_reward_draw},
        .prize = {race_strings.congratulations, 2, 23, {menu_reveal_input_tick, NULL}, {menu_prize_initialize, NULL}, {NULL, menu_default_callback}, .draw_page = menu_prize_draw},
        .single = {race_strings.single_race, 2, 12, {NULL, menu_race_selection_tick}, {menu_quick_end_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .grid = {race_strings.grid, 2, 12, {NULL, menu_angle_selector_tick}, {menu_option_selector_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_roster_draw},
        .practice = {race_strings.time_trial, 2, 13, {NULL, menu_race_selection_tick}, {menu_selector_1c20_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .practice_license = {race_strings.trial, 2, 4, {NULL, menu_race_selection_tick}, {menu_selector_1c20_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .trial = {race_strings.time_trial, 2, 13, {NULL, menu_race_selection_tick}, {menu_selector_1ca8_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .trial_license = {race_strings.trial, 2, 4, {NULL, menu_race_selection_tick}, {menu_selector_1ca8_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .records = {race_strings.records, 2, 14, {NULL, menu_parameter_page_tick}, {menu_option_columns_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = menu_option_columns_draw},
        .details = {race_strings.records, 2, 14, {menu_option_detail_tick, NULL}, {menu_option_detail_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = menu_option_detail_draw},
        .battle = {race_strings.battle, 2, 14, {NULL, menu_race_selection_tick}, {menu_selector_1d4c_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .challenge = {race_strings.challenge_quarter, 2, 22, {NULL, menu_race_selection_tick}, {menu_selector_1da8_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .challenge_records = {race_strings.records, 2, 14, {menu_option_list_tick, NULL}, {menu_option_list_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = menu_option_list_draw},
        .championship = {race_strings.championship, 2, 23, {NULL, menu_race_selection_tick}, {menu_selector_1e28_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .hi_res_arcade = {race_strings.hi_res_arcade, 2, 24, {NULL, menu_race_selection_tick}, {menu_quick_options_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .hi_res_gt = {race_strings.hi_res_gt, 2, 24, {NULL, menu_race_selection_tick}, {menu_quick_options_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_race_list_draw},
        .event = {race_captions.route, 0, 18, {menu_event_options_tick, NULL}, {menu_event_options_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_roster_panel_draw},
        .license_result = {race_captions.route, 0, 18, {menu_end_panel_tick, NULL}, {menu_end_panel_initialize, NULL}, {NULL, menu_default_callback}, .draw = menu_end_panel_draw},
        .license_award = {race_strings.congratulations, 2, 18, {menu_license_award_tick, NULL}, {menu_model_reveal_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = menu_license_award_draw},
        .license_entry = {race_strings.enter_name, 2, 18, {menu_license_name_tick, NULL}, {menu_license_name_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = menu_license_name_draw},
        .event_results = {race_strings.records, 2, 14, {menu_event_results_tick, NULL}, {menu_event_results_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = menu_event_results_draw},
        .begin = {NULL, 2, 0, {menu_effect_begin, NULL}, {NULL, menu_effect_reset}, {menu_effect_fade_begin, NULL}},
        .exit_delay = {NULL, 2, 0, {NULL, menu_effect_tick}, {NULL, menu_effect_restart}, {NULL, menu_default_callback}},
        .machine = {race_strings.congratulations, 2, 18, {menu_status_input, NULL}, {menu_machine_get_init, NULL}, {NULL, menu_default_callback}, .draw = menu_status_text_draw},
        .pit = {pit_strings.qualify, 2, 23, {pit_actions_input, NULL}, {parts_menu_initialize, NULL}, {NULL, menu_default_callback}, .draw = pit_actions_draw},
        .settings = {pit_strings.settings, 2, 11, {NULL, pit_settings_input}, {menu_settings_initialize, NULL}, {NULL, menu_default_callback}, .draw = pit_settings_draw},
        .adjustments = {pit_strings.adjust, 0, 9, {NULL, parts_menu_input}, {menu_machine_status_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = pit_adjustments_draw},
        .adjustment = {pit_strings.adjust, 2, 9, {menu_device_selection_input, NULL}, {parts_preview_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = parts_preview_draw},
        .parts = {pit_strings.change, 0, 10, {parts_group_input, NULL}, {parts_change_initialize, NULL}, {NULL, menu_default_callback}, .draw_style = parts_group_draw},
        .part = {pit_strings.change, 2, 10, {parts_list_input, NULL}, {menu_selection_snapshot_initialize, NULL}, {NULL, menu_default_callback}, .draw_page = parts_list_draw},
        .entrants = {pit_strings.entries, 2, 23, {menu_any_button_accept, NULL}, {NULL, menu_default_callback}, {NULL, menu_default_callback}, .draw_style = menu_settings_rows_draw},
        .record_delay = {NULL, 2, 0, {record_delay_tick, NULL}, {record_delay_begin, NULL}, {NULL, menu_default_callback}},
        .demos = {arcade_strings.demonstration, 2, 19, {NULL, race_replay_choice_tick}, {NULL, race_replay_list_initialize}, {NULL, race_replay_list_initialize}, .draw_page = replay_browser_draw},
    };
    race_pages = initial;
}

const uint8 menu_pulse_colors[17][3] = {
    {255, 255, 255},
    {245, 245, 245},
    {238, 238, 238},
    {220, 220, 220},
    {212, 212, 212},
    {204, 204, 204},
    {196, 196, 196},
    {188, 188, 188},
    {180, 180, 180},
    {172, 172, 172},
    {154, 154, 154},
    {140, 140, 140},
    {154, 154, 154},
    {180, 180, 180},
    {204, 204, 204},
    {224, 224, 224},
    {2,   2,   3  },
};

static uint32 menu_scale(uint32 product)
{
    return ((sint32)(((uint32)((uint64)(((sint32)product) * (sint64)-2139062143) >> 32)) + product) >> 7) - ((sint32)product >> 31);
}

static uint32 part_action_dispatch(PART_ACTION action)
{
    if (action.with_category)
        return action.with_category((sint16)parts_menu.category);
    return action.run();
}

/* GTMAIN.EXE 8003527C */
/* GTMAIN.EXE 8004178C */
uint32 part_action_run(PART_ACTION action)
{
    return part_action_dispatch(action);
}

/* GTMAIN.EXE 8003529C */
const char *menu_name_strip_prefix(const char *name)
{
    return strncmp(name, "ARCADE ", 7) ? name : name + 7;
}

/* GTMAIN.EXE 800352FC */
/* GTOS.EXE 80013C20 */
sint32 menu_push_tail(MENU_PAGE_REF descriptor, MENU_NAVIGATION *navigation, sint32 previous_index)
{
    navigation->depth = (uint8)(previous_index + 1);
    navigation->pages[navigation->depth] = descriptor;
    return 0;
}

/* GTMAIN.EXE 800352DC */
sint32 menu_push(RACE_PAGE *descriptor)
{
    sint32 previous = (sint8)race_navigation.depth;
    if (previous >= 15)
        return -1;
    return menu_push_tail((MENU_PAGE_REF){.race = descriptor}, &race_navigation, previous);
}

/* GTMAIN.EXE 80035388 */
void race_menu_flags_set(uint8 flags)
{
    race_navigation.flags = flags;
}

/* GTMAIN.EXE 8003553C */
uint32 menu_pulse_color_calculate(sint32 intensity)
{
    const uint8 *color = menu_pulse_colors[race_navigation.pulse];
    uint32 first = (uint32)intensity * color[0];
    uint32 second = (uint32)intensity * color[1];
    uint32 third = (uint32)intensity * color[2];
    return menu_scale(first) & 255 | (menu_scale(second) & 255) << 8 | (menu_scale(third) & 255) << 16;
}

/* GTMAIN.EXE 80035608 */
sint32 menu_pulse_component(sint32 channel, sint32 intensity)
{
    return menu_scale((uint32)intensity * menu_pulse_colors[((uint32)(sint8)race_navigation.pulse)][(channel == 0 ? 0 : channel == 1 ? 1 : 2)]);
}

/* GTMAIN.EXE 80035778 */
uint32 menu_sound(sint32 effect)
{
    return race_sound_effect(effect, 0x4000, 0x40, 0);
}

/* GTMAIN.EXE 800356A8 */
sint32 race_menu_selection(uint16 buttons, sint32 selection, sint32 count, uint32 decrement_mask, uint32 increment_mask, sint32 sound, uint32 wrap)
{
    if (buttons & decrement_mask)
    {
        if (sound >= 0)
            menu_sound(sound);
        selection -= 1u;
        if (selection < 0)
        {
            selection = 0;
            if (wrap)
                selection = count - 1u;
        }
    }
    if (buttons & increment_mask)
    {
        if (sound >= 0)
            menu_sound(sound);
        selection += 1u;
        if (selection >= count)
        {
            selection = 0;
            if (!wrap)
                selection = count - 1u;
        }
    }
    return selection;
}

/* GTMAIN.EXE 800357A0 */
uint32 menu_input(void)
{
    const uint8 *packet;
    pad_poll_ports();
    packet = pad_packet(0);
    input_decode(&race_menu_pads[0], packet);
    race_navigation.packets[0] = pad_packet(0);
    packet = pad_packet(4);
    input_decode(&race_menu_pads[1], packet);
    race_navigation.packets[1] = pad_packet(4);
    return 1;
}

/* GTMAIN.EXE 80035810 */
uint32 menu_draw(void)
{
    sint32 mode;
    if (race_navigation.caption)
        menu_font_prepare();
    mode = (sint8)race_navigation.motion;
    switch (mode)
    {
        case 0:
            return menu_panel_draw(0, 0, 0);
        case 1:
            menu_panel_draw(-((sint16)race_navigation.horizontal), 0, 0);
            return menu_panel_draw(((sint16)race_navigation.width) - ((sint16)race_navigation.horizontal), 0, 1);
        case 2:
            menu_panel_draw(((sint16)race_navigation.horizontal) - ((sint16)race_navigation.width), 0, 1);
            return menu_panel_draw(((sint16)race_navigation.horizontal), 0, 0);
        case 3:
            menu_panel_draw(0, -((sint16)race_navigation.vertical), 0);
            return menu_panel_draw(0, ((sint16)race_navigation.height) - ((sint16)race_navigation.vertical), 1);
        case 4:
            menu_panel_draw(0, ((sint16)race_navigation.vertical) - ((sint16)race_navigation.height), 1);
            return menu_panel_draw(0, ((sint16)race_navigation.vertical), 0);
        default:
            return 0;
    }
}

/* GTMAIN.EXE 80035978 */
uint32 menu_exit_requested(void)
{
    return (race_navigation.exit_requested != 0) * 2;
}

/* GTMAIN.EXE 800359A8 */
uint32 menu_transition(sint8 mode)
{
    uint32 result = 4;
    sint32 previous = (sint8)race_navigation.motion;
    if (previous == 0 || previous == 1 && mode == 1 || previous == 2 && mode == 2)
        race_navigation.horizontal = race_navigation.width;
    else if (previous == 1 && mode == 2 || previous == 2 && mode == 1)
        race_navigation.horizontal = 320 - race_navigation.horizontal;
    if (mode == 3 || mode == 4)
    {
        result = race_navigation.height;
        race_navigation.vertical = result;
    }
    race_navigation.motion = mode;
    return result;
}

/* GTMAIN.EXE 80035A80 */
uint32 menu_transition_tick(void)
{
    uint32 result, value;
    sint32 mode = (sint8)race_navigation.motion;
    result = mode < 3;
    if (mode > 0)
    {
        result = mode < 5;
        if (mode >= 5)
            return result;
        if (mode < 3)
        {
            value = race_navigation.horizontal;
            value -= race_navigation.horizontal_step;
            race_navigation.horizontal = value;
        }
        else
        {
            value = race_navigation.vertical;
            value -= race_navigation.vertical_step;
            race_navigation.vertical = value;
        }
        result = value << 16;
        if ((sint32)result < 0)
            race_navigation.motion = 0;
    }
    return result;
}

static RACE_PAGE *race_current_page(void)
{
    return race_navigation.pages[race_navigation.depth].race;
}

/* GTMAIN.EXE 80035AF0 */
uint32 menu_tick(void)
{
    uint32 old, command, enabled;
    RACE_PAGE *descriptor;
    FUNCTION_MARKER(0x80035AF0, "GTMAIN.EXE");
    race_menu_frame_begin();
    race_menu_flags_set(4);
    old = race_navigation.pulse;
    race_navigation.pulse = old + 1;
    if ((sint8)old >= 16)
        race_navigation.pulse = 0;
    old = race_navigation.blink_frame;
    race_navigation.blink_frame = old + 1;
    if ((sint8)old >= 32)
        race_navigation.blink_frame = 0;
    race_navigation.visible = 0x00FFFFFFu >> (((uint32)(sint8)race_navigation.blink_frame) & 31) & 1u;
    if (race_navigation.motion)
        menu_transition_tick();
    if (!menu_input())
        return 0;
    enabled = race_navigation.motion - 3u >= 2;
    race_navigation.enabled = enabled;
    descriptor = race_current_page();
    command = race_action_run(descriptor->tick);
    if (!enabled)
        return 1;
    switch (command)
    {
        case 0:
            return 1;
        case 1:
            if (menu_stack_pop() < 0)
                race_navigation.exit_requested = 1;
            else
                race_action_run(race_current_page()->resume);
            race_navigation.previous.race = descriptor;
            menu_transition(3);
            return 1;
        case 2:
            if (menu_stack_pop() < 0)
                race_navigation.exit_requested = 1;
            if (menu_stack_pop() < 0)
                race_navigation.exit_requested = 1;
            else
                race_action_run(race_current_page()->resume);
            race_navigation.previous.race = descriptor;
            menu_transition(3);
            return 1;
        case 3:
            race_navigation.previous.race = descriptor;
            race_action_run(race_current_page()->enter);
            menu_transition(4);
            return 1;
        case 5:
            race_navigation.previous.race = descriptor;
            menu_transition(1);
            return 1;
        case 6:
            race_navigation.previous.race = descriptor;
            menu_transition(2);
            return 1;
        case 7:
            race_navigation.exit_requested = 1;
            printf("menu escape com.\n");
            return 1;
        default:
            return 1;
    }
}

void catalog_title_fit(char output[32], const char *name, sint32 limit)
{
    uint32 length = (uint32)strlen(name);
    if (length > 28)
        game_failure("catalog title length", length);
    memcpy(output, name, length + 1);
    uint32 remaining = length;
    while (remaining && font_string_width_measure(1, output) - (sint32)remaining >= limit)
    {
        output[--remaining] = 0;
    }
    if (remaining < length)
        memcpy(output + remaining, "...", 4);
}

/* GTMAIN.EXE 80036B34 */
sint32 menu_parameter_page_tick(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x80036B34, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    menu_parameter_selector_input(&race_list, &race_menu_pads[0]);
    selected = menu_selector_input(&race_selectors.records, &race_menu_pads[0]);
    menu_selector_layout(&race_selectors.records);
    if (selected == -1)
        return 0;
    menu_sound(selected == -2 ? 2 : 4);
    return 1;
}

/* GTMAIN.EXE 80035D90 */
uint32 menu_overlay_tick(void)
{
    if (race_navigation.caption)
        text_surface_upload(&race_caption);
    return 0;
}

/* GTMAIN.EXE 8003B954 */
sint32 menu_selector_input(VERTICAL_MENU *selector, const PAD_STATE *input)
{
    uint8 previous = selector->selected;
    selector->previous = previous;
    if (input->pressed & 0x9000)
        return -2;
    if (input->pressed & 0x6000)
    {
        if (!selector->rows)
            return (sint8)previous;
        if ((uint32)previous >= (uint32)selector->count)
            game_failure("menu input row", previous);
        if (!(selector->rows[previous].flags & 0x40))
            return (sint8)previous;
        menu_sound(6);
    }
    selector->selected = (sint8)race_menu_selection((uint16)(input->pressed | input->repeated), (sint8)previous, selector->count, 0x10, 0x40, 0, selector->wrap);
    return -1;
}

/* GTMAIN.EXE 800367D0 */
sint32 menu_angle_selector_tick(void)
{
    sint32 selected;
    menu_stream_check();
    menu_angle_tick();
    race_menu.roster_indicator = (uint8)0;
    if (!race_navigation.enabled)
        return 0;
    race_menu.roster_indicator = (uint8)1;
    selected = menu_selector_input(&race_selectors.grid, &race_menu_pads[0]);
    if (selected == -1)
        return 0;
    race_menu.roster_indicator = (uint8)0;
    menu_sound(selected == -2 ? 2 : 4);
    return 1;
}

/* GTMAIN.EXE 80048AF8 */
void race_replay_fit(char output[32], const char *text, sint32 width)
{
    catalog_title_fit(output, text, width);
}

/* GTMAIN.EXE 8003A304 */
sint32 menu_stream_check(void)
{
    sint32 result = 1;
    if ((sint8)menu_effects.asset_active == 1)
    {
        result = gt_xa_active(&race_stream);
        if (!result)
            return stream_pause_if_loaded();
    }
    return result;
}

/* GTMAIN.EXE 80044678 */
uint32 menu_any_button_accept(void)
{
    menu_stream_check();
    if (!race_navigation.enabled || !(race_menu_pads[0].pressed & 0xFF0F))
        return 0;
    menu_sound(2);
    return 1;
}

static sint32 menu_high_divide(sint32 value, uint32 multiplier, uint32 shift)
{
    return (sint32)((uint32)(((sint32)((uint64)((sint64)value * (sint64)(sint32)multiplier) >> 32)) >> shift) - (uint32)(value >> 31));
}

/* GTMAIN.EXE 8003AA10 */
char *menu_number_scale(char *destination, sint32 value, const char *suffix)
{
    sint32 scaled = menu_high_divide(value * 1000u, 0x2050C9F9, 7);
    sint32 thousands = menu_high_divide(scaled, 0x10624DD3, 6);
    return menu_number_tail(destination, scaled, suffix, thousands);
}

/* GTMAIN.EXE 8003AA50 */
char *menu_number_tail(char *destination, sint32 value, const char *suffix, sint32 thousands)
{
    char *cursor = destination;
    uint32 leading = 0;
    sint32 digit;
    if (thousands > 0)
    {
        *cursor++ = (char)(thousands + 48u);
        value -= thousands * 1000u;
        leading = 1;
    }
    digit = value / 100;
    if (digit >= 1 || leading)
    {
        *cursor++ = (char)(digit + 48u);
        value -= digit * 100u;
        leading = 1;
    }
    digit = value / 10;
    if (digit >= 1 || leading)
    {
        *cursor++ = (char)(digit + 48u);
        value -= digit * 10u;
    }
    *cursor = (char)(value + 48u);
    return strcpy(cursor + 1, suffix);
}

/* GTMAIN.EXE 8003AB80 */
uint32 menu_text_digits(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    return time_digits_draw(ordering, x, y, text, 0, 0);
}

/* GTMAIN.EXE 8003AD48 */
uint32 menu_sprite_draw(const MENU_SPRITE *descriptor, uint8 *ordering, uint16 x, sint32 y, uint8 intensity)
{
    uint32 uv = descriptor->uv, dimensions = descriptor->width | (uint32)descriptor->height << 16;
    packet_sprite_draw(ordering, x | (uint32)y << 16, uv, dimensions, intensity | (uint32)intensity << 8 | (uint32)intensity << 16 | 0x01000000);
    return gpu_packet_link((uintptr)packet_page_set(ordering, (uint16)(descriptor->page | 0x220)));
}

static uint32 menu_panel_callback_dispatch(const RACE_PAGE *page, uint8 *ordering, sint32 x, sint32 y, uint32 display_y, uint32 fade)
{
    if (page->draw)
        return page->draw(ordering, x, y, (sint32)fade);
    if (page->draw_page)
        return page->draw_page(ordering, x, y, display_y, (sint32)fade);
    if (page->draw_style)
        return page->draw_style(ordering, x, y, (sint32)display_y, (sint32)fade);
    return menu_default_callback();
}

/* GTMAIN.EXE 8003AEE8 */
uint32 menu_panel_callback(const RACE_PAGE *page, uint8 *ordering, sint32 x, sint32 y, uint32 display_y, uint32 fade)
{
    return menu_panel_callback_dispatch(page, ordering, x, y, display_y, fade);
}

/* GTMAIN.EXE 80035FB4 */
void race_menu_frame_begin(void)
{
    race_navigation.caption = 0;
}

static uint32 panel_xy(uint32 x, uint32 y)
{
    return x & 65535 | y << 16;
}

static void panel_rectangle_draw(uint8 *ordering, uint32 first, uint32 second, uint32 color)
{
    sint16 corners[4] = {(sint16)first, (sint16)(first >> 16), (sint16)second, (sint16)(second >> 16)};
    packet_rectangle_draw(ordering, corners, color);
}

/* GTMAIN.EXE 8003AF24 */

/* GTMAIN.EXE 8003AF24 */
uint32 menu_panel_draw(sint32 x, sint32 y, uint32 previous)
{
    uint8 *ordering = render_layers.race_menu.current + 4;
    uint32 display_y = race_frame.draw == 0 ? 240 : 0;
    uint32 special = race_navigation.full_screen, magnitude = y, fade;
    const RACE_PAGE *descriptor;
    const char *title;
    uint32 title_x = 0, title_y = 0, centered = 0, width, first, color;
    if (y < 0)
        magnitude = 0 - magnitude;
    if ((sint32)magnitude >= 181)
        magnitude = 180;
    descriptor = race_navigation.pages[race_navigation.depth].race;
    {
        uint32 numerator = (180 - magnitude) * 255;
        fade = ((sint32)((uint32)((uint64)(((sint32)numerator) * (sint64)-1240768329) >> 32) + numerator) >> 7) - ((sint32)numerator >> 31);
    }
    if (previous == 1)
        descriptor = race_navigation.previous.race;
    title = descriptor->title;
    if (title)
    {
        if (!special)
        {
            width = font_string_width_measure(3, title) - (sint32)strlen(title);
            if (!descriptor->alignment)
                title_x = x + 16u;
            else if (descriptor->alignment == 2)
                title_x = x - (((sint32)width >> 1) - 160u);
            else
                title_x = x - (width - 304);
            title_y = y + 19u;
            first = panel_xy(title_x, title_y + 19);
            panel_rectangle_draw(ordering + 16, first, panel_xy(title_x + width - 1, title_y + 19), fade & 255);
            text_font(3);
            text_flags_set(2);
            race_text_color_set(menu_gray((uint8)((sint32)fade >> 1)));
            font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering + 16), title_x, title_y - 5, title, 0, 0);
        }
        else
        {
            text_font(3);
            text_flags_set(2);
            race_text_color_set(menu_gray((uint8)((sint32)fade >> 1)));
            width = font_string_width_measure(3, title);
            title_x = x + (uint32)((sint32)(320 - width) >> 1);
            title_y = y + 17u;
            if (!descriptor->alignment)
                title_x = x + 16u;
            else if (descriptor->alignment == 3)
            {
                title_y = y + 109u;
                centered = 1;
            }
            font_string_draw(ordering + 16, title_x, title_y, title);
            first = panel_xy(title_x, title_y + 24);
            panel_rectangle_draw(ordering + 16, first, panel_xy(title_x + width - 1, title_y + 24), fade & 255);
        }
        color = menu_palette_color_get(descriptor->palette, fade);
        if (centered)
        {
            uint32 left, right;
            panel_rectangle_draw(ordering + 16, panel_xy(x, title_y + 13), panel_xy(title_x - 3, title_y + 14), color);
            left = x - (title_x - x - 322);
            right = left + (title_x - x) - 3;
            panel_rectangle_draw(ordering + 16, panel_xy(left, title_y + 13), panel_xy(right, title_y + 14), color);
        }
        else
            panel_rectangle_draw(ordering + 16, panel_xy(x, y), panel_xy(x + 319u, y + 27u), color);
        menu_panel_callback(descriptor, ordering + 32, x, y, display_y, fade);
        if (!special)
        {
            packet_draw_area_set(ordering + 64, display_y << 11, display_y << 10, (display_y + 207) << 10 | 319);
            if (!previous)
            {
                uint32 flags = race_navigation.flags & 15;
                if (flags == 2 || flags == 3)
                {
                    uint32 uv = parts_menu.symbols[4].uv, dimensions = parts_menu.symbols[4].dimensions;
                    packet_sprite_draw(ordering, flags == 2 ? 0xD00070 : 0xD00078, uv, dimensions, 0x808080);
                }
                {
                    const uint8 *packet = race_navigation.packets[0];
                    uint32 device = packet[1], flags = race_navigation.flags;
                    uint32 row = (device & 0xF0) == 0x20, position = 192;
                    if (flags & 16)
                    {
                        position = 160;
                        row += 2;
                    }
                    packet_sprite_draw(ordering, position | 0xD00000, parts_menu.symbols[row].uv, parts_menu.symbols[row].dimensions, 0x808080);
                }
            }
            panel_rectangle_draw(ordering, 0xD00000, 0xD0013F, 0x333333);
            packet_page_set(ordering, (uint16)(((sint8)(parts_menu.symbols[0].page | 32)) | 512));
        }
        packet_draw_area_set(ordering + 16, display_y << 11, display_y << 10, (display_y + 239) << 10 | 319);
    }
    return packet_draw_area_set(ordering + 16360, display_y << 11, display_y << 10, (display_y + 239) << 10 | 319);
}

/* GTMAIN.EXE 8003CEE4 */
uint32 menu_machine_get_init(void)
{
    menu_effects.machine_request->phase = 0;
    /* The original literal contains no format conversions */
    puts("machine get init.");
    return 0;
}

/* GTMAIN.EXE 800380B4 */
uint32 menu_countdown_toggle_tail(sint32 countdown)
{
    uint32 toggle;
    if (countdown > 0)
        license_panel.flash = (uint16)(countdown - 1u);
    toggle = license_panel.toggle + 1 & 1;
    license_panel.toggle = (uint8)toggle;
    return toggle;
}
