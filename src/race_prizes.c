#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "game_services.h"
#include "game_state.h"
#include "xport_trace.h"

/* GTMAIN.EXE 80038C48 */
uint32 menu_model_reveal_initialize(void)
{
    license_panel.award_phase = (uint16)0;
    license_panel.award = (uint8)1;
    menu_pose_initialize(&reveal_pose);
    reveal_pose.angle_y += 1024u;
    menu_asset_release();
    menu_asset_activate(15);
    return 0;
}

/* GTMAIN.EXE 8001EE20 */
uint32 garage_award_car(const char *name)
{
    uint32 seed = timer_random_next();
    sint32 index = car_find(name);
    uint32 variants = resource_pairs_count_get(index);
    uint32 random = random_step(&seed);
    uint32 slot = race_status.profile.career.count;
    uint32 variant, model;
    if (!variants)
        game_failure("GTMAIN garage original BREAK7", 0x8001EE84);
    variant = random % variants;
    if (slot >= 100)
        return 0;
    car_archive_records_load();
    race_track_invalidate();
    index = race_car_record_find_variant(name, 0);
    if (index < 0)
    {
        printf("Garage add: %s not found\n", name);
        index = 0;
    }
    CAR_SETUP *car = &race_status.profile.career.cars[slot];
    memcpy(car, part_record(&car_info.sections[0], index + 1), sizeof(*car));
    model = car->equipment[0] & 0xFFF;
    car->equipment[0] |= (uint16)(variant << 12);
    memcpy(&race_status.profile.career.metadata[slot], part_record(&car_info.sections[13], model) + 388, 4);
    ++race_status.profile.career.count;
    return 1;
}

/* GTMAIN.EXE 80032EE4 */
uint32 menu_result_plateau_tick(void)
{
    uint32 result = 0;
    sint32 phase;
    FUNCTION_MARKER(0x80032EE4, "GTMAIN.EXE");
    menu_phase_tick();
    menu_stream_check();
    phase = (sint16)result_panel.phase;
    if (phase == 112)
    {
        uint16 next;
        menu_sound(1);
        next = result_panel.phase;
        result_panel.total_timer = 6;
        result_panel.phase = (uint16)(next + 1);
    }
    else if (phase == 118)
    {
        menu_selector_layout(&race_selectors.laps);
        if (race_menu_pads[0].pressed & 0xFF0F)
        {
            menu_sound(4);
            result = 3;
            menu_push(&race_pages.exit_delay);
        }
    }
    else
    {
        if (phase == 100)
            menu_sound(1);
        result_panel.phase = (uint16)(result_panel.phase + 1);
    }
    menu_counters_tick();
    return result;
}

/* GTMAIN.EXE 80032FF8 */
uint32 menu_result_plateau_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    sint32 center = x + 160u;
    text_font(1);
    text_flags_set(0);
    menu_footer_draw(ordering, center, y + 48u, intensity);
    text_font(2);
    race_text_color_set(menu_gray((uint8)(intensity >> 1)));
    if ((sint16)result_panel.phase >= 100)
    {
        menu_row_transition(ordering, x + 32u, y + 80u, race_strings.total_time, intensity, (sint16)result_panel.phase - 100, 3);
    }
    if ((sint16)result_panel.total_timer >= 0)
    {
        menu_row_draw(ordering, x + 148u, y + 96u, result_panel.total, intensity, ((sint16)result_panel.total_timer), 0, -1, 0);
    }
    {
        menu_indicator_draw(ordering + 8, center, y + 136u, ((sint16)result_panel.angle), 0x276, result_panel.flags, 3, 2);
    }
    return 0;
}

/* GTMAIN.EXE 800331FC */
uint32 menu_result_reveal_tick(void)
{
    uint32 result = 0, phase;
    menu_phase_tick();
    menu_stream_check();
    phase = result_panel.phase;
    switch (phase)
    {
        case 54u:
        case 78u:
            menu_sound(1);
            result_panel.phase = (uint16)(result_panel.phase + 1);
            break;
        case 66u:
            menu_sound(1);
            phase = result_panel.phase;
            result_panel.total_timer = 6;
            result_panel.phase = (uint16)(phase + 1);
            break;
        case 90u:
        {
            uint32 second;
            menu_sound(1);
            result_panel.lap_timer = 6;
            second = result_panel.phase;
            result_panel.revealed = (uint16)(result_panel.revealed + 1);
            result_panel.phase = (uint16)(second + 1);
            break;
        }
        case 103u:
            if (race_menu_pads[0].pressed & 0xFF0F)
            {
                RACE_PAGE *descriptor;
                menu_sound(4);
                descriptor = (sint16)result_panel.index < 0 ? &race_pages.exit_delay : &race_pages.entry;
                result = 3;
                menu_push(descriptor);
            }
            break;
        default:
            result_panel.phase = (uint16)(result_panel.phase + 1);
            break;
    }
    menu_counters_tick();
    return result;
}

RACE_MENU race_menu;
LICENSE_PANEL license_panel;
const RACE_ACTIONS single_actions = {
    5,
    {2, 3, 6, 5, 0}
};
const RACE_ACTIONS practice_actions = {
    3,
    {3, 8, 0}
};
const RACE_ACTIONS time_trial_actions = {
    7,
    {2, 3, 4, 7, 5, 8, 0}
};
const RACE_ACTIONS duel_actions = {
    4,
    {2, 3, 5, 0}
};
const RACE_ACTIONS event_actions = {
    5,
    {2, 3, 9, 5, 0}
};
const RACE_ACTIONS alternate_actions = {
    5,
    {2, 3, 7, 5, 0}
};
const RACE_ACTIONS final_actions = {
    3,
    {2, 5, 3}
};
const RACE_ACTIONS next_actions = {
    3,
    {2, 3, 5}
};

/* GTMAIN.EXE 80033A1C */
uint32 menu_result_name_request_initialize(void)
{
    sint32 mode = (sint8)result_panel.mode;
    if (mode >= 3 && mode < 6 || mode >= 7 && mode < 9)
    {
        menu_resource_request_initialize(&result_editor, 11, 128);
        menu_name_text_set(&result_editor, race_status.driver_name);
    }
    else
    {
        menu_resource_request_initialize(&result_editor, 3, 0);
    }
    return 0;
}

/* GTMAIN.EXE 80038660 */
uint32 menu_end_panel_initialize(void)
{
    sint32 mode;
    const char *title;
    uint32 asset;
    FUNCTION_MARKER(0x80038660, "GTMAIN.EXE");
    license_panel.result_phase = (uint16)0;
    license_panel.award = (uint8)0;
    menu_pose_initialize(&reveal_pose);
    mode = (sint8)license_panel.medal;
    switch (mode)
    {
        case 1:
            title = race_strings.bronze_prize;
            asset = 19;
            break;
        case 2:
            title = race_strings.silver_prize;
            asset = 19;
            break;
        case 3:
            title = race_strings.gold_prize;
            asset = 19;
            break;
        default:
            title = race_strings.failed;
            asset = 16;
            break;
    }
    license_panel.title = title;
    menu_asset_activate(asset);
    return 0;
}

/* GTMAIN.EXE 80037CC8 */
sint32 menu_quick_end_run(RACE_PAGE *selector, uint8 enabled, VERTICAL_MENU *selector_data, const RACE_ACTIONS *actions, uint8 style)
{
    uint8 course = race_session.event_index;
    sint32 status;
    race_menu.selector = selector_data;
    race_menu.actions = actions;
    race_menu.enabled = enabled;
    race_menu.angle = (uint16)3584;
    race_menu.indicator = (uint8)0;
    race_menu.style = style;
    race_menu.course = course;
    race_effect_target(selector);
    menu_panel_special_bind(&race_pages.begin);
    music_sector_init();
    stream_stop_wait(1);
    menu_frame_run();
    stream_stop_wait(1);
    status = (sint8)race_menu.result;
    printf("---- quick end ( ret = %d ) -----\n", status);
    return (sint8)race_menu.result;
}

/* GTMAIN.EXE 80037E00 */
sint32 menu_quick_end_mode3(uint8 disabled)
{
    return menu_quick_end_run(&race_pages.single, disabled, &race_selectors.single, &single_actions, 3);
}

/* GTMAIN.EXE 800379C0 */
uint32 menu_quick_end_initialize(void)
{
    uint32 first, second, disabled;
    menu_asset_activate(22);
    first = race_selectors.single.rows[0].flags & 0x3F;
    race_selectors.single.rows[0].flags = first;
    second = race_selectors.single.rows[3].flags & 0x3F;
    disabled = race_menu.enabled;
    race_selectors.single.rows[3].flags = second;
    if (!disabled)
    {
        race_selectors.single.rows[0].flags = first | 0x40;
        race_selectors.single.rows[3].flags = second | 0x40;
    }
    menu_selector_reset(&race_selectors.single);
    return 0;
}

/* GTMAIN.EXE 80034B98 */
uint32 menu_reveal_input_tick(void)
{
    uint32 result = 0;
    menu_stream_check();
    menu_model_pose_tick(&prize_pose, 1);
    if (race_navigation.enabled)
    {
        sint32 phase = (sint16)reward_panel.prize_phase;
        if (phase == 90)
        {
            if (race_menu_pads[0].pressed & 0xFF0F)
            {
                RACE_PAGE *descriptor = &race_pages.exit_delay;
                if (reward_panel.flags & 2)
                {
                    machine_request_bind(&menu_effects.reward_request, 0, &race_pages.exit_delay, 17, 0);
                    descriptor = &race_pages.machine;
                }
                result = 3;
                menu_push(descriptor);
                menu_sound(4);
            }
        }
        else
        {
            if (phase == 30 || phase == 42)
                menu_sound(1);
            ++reward_panel.prize_phase;
        }
    }
    reward_panel.prize_frame = reward_panel.prize_frame + 1 & 3;
    return result;
}

/* GTMAIN.EXE 80038304 */
uint32 menu_end_panel_tick(void)
{
    menu_stream_check();
    menu_model_pose_tick(&reveal_pose, 1);
    if (!race_navigation.enabled)
        return 0;
    license_flash_tick();
    if ((uint32)license_panel.result_phase == 60)
    {
        license_panel.result_phase = (uint16)(license_panel.result_phase + 1);
    }
    else if ((uint32)license_panel.result_phase == 30)
    {
        uint32 next;
        menu_sound(1);
        next = license_panel.result_phase;
        license_panel.flash = (uint16)8;
        license_panel.result_phase = (uint16)(next + 1);
    }
    else if ((uint32)license_panel.result_phase == 90)
    {
        RACE_PAGE *descriptor = &race_pages.event;
        if (!(race_menu_pads[0].pressed & 0xFF0F))
            return 0;
        if ((sint8)license_panel.rank >= 0)
        {
            descriptor = &race_pages.license_entry;
        }
        else
        {
            if (license_panel.flags & 1)
                descriptor = &race_pages.license_award;
            else if (license_panel.flags & 4)
                descriptor = &race_pages.machine;
        }
        menu_push(descriptor);
        menu_sound(4);
        return 3;
    }
    else
    {
        license_panel.result_phase = (uint16)(license_panel.result_phase + 1);
    }
    return 0;
}

/* GTMAIN.EXE 80038484 */
uint32 menu_end_panel_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    FUNCTION_MARKER(0x80038484, "GTMAIN.EXE");
    menu_machine_caption_draw(ordering, x, y, intensity);
    if (license_panel.result_phase >= 31)
    {
        sint32 centered;
        static const sint8 styles[4][2] = {
            {4,  1},
            {21, 1},
            {20, 1},
            {19, 1},
        };
        const char *text;
        text_flags_set(3);
        text_font(0);
        centered = x - ((font_string_width_measure(3, license_panel.title) >> 1) - 160u);
        text = license_panel.title;
        menu_end_title_transition_draw(ordering, centered, y + 64u, text, styles[(uint32)license_panel.medal & 3][license_panel.toggle], intensity);
    }
    if (license_panel.result_phase >= 90)
    {
        sint32 centered;
        text_flags_set(2);
        race_text_color_set(menu_pulse_color_calculate(intensity >> 1));
        centered = x - ((font_string_width_measure(2, race_strings.press_button) >> 1) - 160u);
        font_string_draw(ordering, centered, y + 204u, race_strings.press_button);
    }
    if (!(sint8)license_panel.award)
    {
        sint32 mode = (sint8)license_panel.medal;
        if (mode > 0)
        {
            uint32 row = (uint32)mode << 6;
            menu_pose_model_draw(&reveal_pose, ordering, x + 160u, y + 105u, 0x8000, &car_models[1], 8, ((row + 256) << 6 | 20) & 0xFFFF, 8, ((row + 257) << 6 | 21) & 0xFFFF, 740, 192, 96);
        }
    }
    return 0;
}

REWARD_PANEL reward_panel;
const sint8 reward_colors[4] = {2, 3, 2, 2};

ARCHIVE_TABLE panel_archive_open(const char *path, uint8 *directory, uint32 capacity)
{
    ARCHIVE_TABLE table = archive_open(path, directory, capacity);
    /* the directory previously overlapped both animation counters */
    ARCHIVE_SECTION entry = archive_section(&table, 4);
    reward_panel.prize_frame = (uint16)entry.compressed_size;
    reward_panel.animation = (uint8)entry.size;
    return table;
}

/* GTMAIN.EXE 80034470 */
sint32 menu_reward_tick(void)
{
    uint32 animation;
    sint32 result = 0;
    menu_stream_check();
    if (race_navigation.enabled)
    {
        sint32 phase = (sint16)reward_panel.phase;
        if (phase == 130)
        {
            uint32 amount = reward_panel.amount;
            uint32 step;
            amount -= reward_panel.step;
            reward_panel.amount = amount;
            if ((sint32)amount < 0)
            {
                reward_panel.amount = 0;
                reward_panel.phase = (uint16)(phase + 1);
                menu_sound(33);
            }
            else
            {
                uint32 ticks, increment = 1;
                menu_sound((reward_panel.animation & 1) + 31);
                ticks = reward_panel.ticks + 1;
                reward_panel.ticks = (uint16)ticks;
                if (race_menu_pads[0].held & 0x6000)
                    increment = 50;
                if ((sint16)ticks >= 11)
                {
                    step = reward_panel.step;
                    reward_panel.ticks = 0;
                    reward_panel.step = step + increment;
                }
                if (race_menu_pads[0].pressed & 0x9000)
                {
                    reward_panel.amount = reward_panel.step - 1;
                }
            }
        }
        else if (phase == 170)
        {
            if (race_menu_pads[0].pressed & 0xFF0F)
            {
                RACE_PAGE *descriptor;
                if (reward_panel.flags & 1)
                    descriptor = &race_pages.prize;
                else if (reward_panel.flags & 2)
                {
                    machine_request_bind(&menu_effects.reward_request, 0, &race_pages.exit_delay, 17, 0);
                    descriptor = &race_pages.machine;
                }
                else
                    descriptor = &race_pages.exit_delay;
                menu_push(descriptor);
                menu_sound(4);
                result = 3;
            }
        }
        else
        {
            if (phase == 54 || phase == 66 || phase == 78 || phase == 90)
                menu_sound(1);
            reward_panel.phase = (uint16)(reward_panel.phase + 1);
        }
    }
    animation = reward_panel.animation + 1;
    reward_panel.animation = (uint8)animation;
    if ((uint8)animation >= 4)
        reward_panel.animation = 0;
    return result;
}

static sint32 reward_center(sint32 x, sint32 width)
{
    return x - ((width >> 1) - 160u);
}

/* GTMAIN.EXE 8003480C */
uint32 menu_reward_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    sint32 place, palette, style = 3, phase, elapsed, width;
    static const char *const titles[] = {race_strings.first, race_strings.second, race_strings.third, race_strings.fourth, race_strings.fifth, race_strings.sixth, race_strings.seventh};
    const char *title;
    uint32 animation;
    FUNCTION_MARKER(0x8003480C, "GTMAIN.EXE");
    text_flags_set(0);
    place = (sint8)reward_panel.rank;
    animation = reward_panel.animation & 3;
    palette = reward_colors[animation];
    if (place >= 0 && place < 3)
        style = place_colors[place][animation];
    phase = (sint16)reward_panel.phase;
    elapsed = phase - 66;
    if (elapsed >= 0)
    {
        menu_reward_amount_draw(ordering, x, y, palette, intensity, reward_panel.amount, ((sint16)reward_panel.amount_width), 92, elapsed);
        phase = (sint16)reward_panel.phase;
    }
    elapsed = phase - 90;
    if (elapsed >= 0)
    {
        menu_reward_amount_draw(ordering, x, y, palette, intensity, reward_panel.balance - reward_panel.amount, ((sint16)reward_panel.balance_width), 158, elapsed);
    }
    elapsed = ((sint16)reward_panel.phase) - 54;
    if (elapsed >= 0)
    {
        place = (sint8)reward_panel.rank;
        if ((uint32)place >= 7)
            game_failure("reward place", place);
        title = titles[place];
        if (!reward_panel.mode && !reward_panel.rank)
            title = race_strings.pole_position;
        width = font_string_width_measure(3, title);
        menu_reward_title_draw(ordering, reward_center(x, width), y + 64u, title, style, intensity, elapsed);
    }
    text_font(2);
    phase = (sint16)reward_panel.phase;
    elapsed = phase - 78;
    if (elapsed >= 0)
    {
        width = font_string_width_measure(2, race_strings.total_credits);
        menu_reward_title_draw(ordering, reward_center(x, width), y + 136u, race_strings.total_credits, 3, intensity, elapsed);
        phase = (sint16)reward_panel.phase;
    }
    if (phase >= 170)
    {
        race_text_color_set(menu_pulse_color_calculate(intensity >> 1));
        width = font_string_width_measure(2, race_strings.press_button);
        font_string_draw(ordering, reward_center(x, width), y + 204u, race_strings.press_button);
    }
    return 0;
}

PIT_MESSAGES pit_strings;
_Static_assert(sizeof(PIT_MESSAGES) == 3054, "pit messages");

uint32 menu_grouped_decimal(sint32 value, char *destination)
{
    uint8 reverse[32];
    uint32 count = 0, group = 0, iteration, result;
    sint32 negative;
    FUNCTION_MARKER(0x8003434C, "GTMAIN.EXE");
    negative = value < 0;
    if (negative)
        value = 0 - (uint32)value;
    if (!value)
    {
        destination[0] = '0';
        destination[1] = 0;
        return 48;
    }
    for (iteration = 0; iteration < 16; ++iteration)
    {
        sint32 quotient = value / 10;
        uint32 digit = (uint32)value + 48 - quotient * 10;
        reverse[count++] = digit;
        value = quotient;
        if (!value)
            break;
        if (++group >= 3)
        {
            group = 0;
            reverse[count++] = 44;
        }
    }
    if (negative)
        *destination++ = '-';
    result = 45;
    while (count)
    {
        result = reverse[--count];
        *destination++ = (char)result;
    }
    *destination = 0;
    return result;
}

sint32 menu_fixed_text_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 font)
{
    uint32 digit_step, separator_step, sign_step, character, position = x;
    sint32 result, width;
    char glyph[2] = {0};
    FUNCTION_MARKER(0x80036068, "GTMAIN.EXE");
    if (font == 2)
    {
        digit_step = 8;
        separator_step = 4;
        sign_step = 8;
        result = 2;
    }
    else if (font == 1)
    {
        digit_step = 7;
        separator_step = 3;
        sign_step = 7;
        result = 1;
    }
    else
    {
        digit_step = 13;
        separator_step = 5;
        sign_step = 9;
        result = 1;
    }
    while ((character = (uint8)*text++) != 0)
    {
        uint32 draw_x;
        glyph[0] = (char)character;
        width = font_string_width_measure(font, glyph);
        draw_x = position;
        if (character - 48 < 10 || character == 45)
        {
            position += character == 45 ? sign_step : digit_step;
            draw_x = position - ((sint32)(digit_step + width) >> 1);
        }
        else
        {
            position += separator_step;
        }
        result = font_string_draw(ordering, draw_x, y, glyph);
    }
    return result;
}

/* GTMAIN.EXE 80035FC0 */
/* GTOS.EXE 800148E4 */
uint32 menu_fixed_text_width_measure(sint32 font, const char *text)
{
    uint32 digit_step, separator_step, sign_step, character, width = 0;
    if (font == 2)
    {
        digit_step = 8;
        separator_step = 4;
        sign_step = 8;
    }
    else if (font == 1)
    {
        digit_step = 7;
        separator_step = 3;
        sign_step = 7;
    }
    else
    {
        digit_step = 13;
        separator_step = 5;
        sign_step = 9;
    }
    while ((character = (uint8)*text++) != 0)
    {
        if (character - 48 < 10)
            width += digit_step;
        else if (character == 45)
            width += sign_step;
        else
            width += separator_step;
    }
    return width;
}

uint32 menu_reward_amount_draw(uint8 *ordering, sint32 x, sint32 y, sint32 palette, sint32 intensity, uint32 amount, sint32 span, sint32 row_y, sint32 elapsed)
{
    uint32 width;
    sint32 half;
    uint32 baseline;
    char amount_text[32];
    FUNCTION_MARKER(0x800346F0, "GTMAIN.EXE");
    text_font(3);
    menu_grouped_decimal(amount, amount_text);
    width = menu_fixed_text_width_measure(3, amount_text);
    half = (sint32)(span + (uint32)font_string_width_measure(3, race_strings.credits) + 8) >> 1;
    baseline = y + (uint32)row_y;
    menu_reward_title_draw(ordering, x + (uint32)half + 160 - width, baseline, amount_text, -1, intensity, elapsed);
    return menu_reward_title_draw(ordering, x - ((uint32)half - 160), baseline, race_strings.credits, palette, intensity, elapsed);
}

uint32 menu_reward_initialize(void)
{
    uint32 asset, total, amount;
    sint32 width;
    char amount_text[32];
    FUNCTION_MARKER(0x80034A7C, "GTMAIN.EXE");
    reward_panel.phase = 0;
    race_pages.reward.title = race_strings.bonus_credits;
    asset = (sint8)reward_panel.rank ? 21 : 20;
    if (reward_panel.flags & 1)
    {
        race_pages.reward.title = race_strings.championship_bonus;
        asset = 19;
    }
    menu_asset_activate(asset);
    menu_grouped_decimal(reward_panel.amount, amount_text);
    width = menu_fixed_text_width_measure(3, amount_text);
    reward_panel.amount_width = (uint16)width;
    menu_grouped_decimal(reward_panel.balance, amount_text);
    width = menu_fixed_text_width_measure(3, amount_text);
    total = reward_panel.balance;
    amount = reward_panel.amount;
    reward_panel.balance_width = (uint16)width;
    reward_panel.previous_balance = total - amount;
    menu_grouped_decimal(reward_panel.previous_balance, amount_text);
    width = menu_fixed_text_width_measure(3, amount_text);
    if ((sint16)reward_panel.balance_width < width)
        reward_panel.balance_width = (uint16)width;
    reward_panel.step = 1;
    reward_panel.ticks = 0;
    return 0;
}

uint32 menu_prize_draw(uint8 *ordering, sint32 x, sint32 y, uint32 unused, sint32 intensity)
{
    sint32 phase, elapsed, palette;
    uint32 center;
    FUNCTION_MARKER(0x80034CD0, "GTMAIN.EXE");
    text_font(3);
    text_flags_set(2);
    elapsed = (sint16)reward_panel.prize_phase - 30;
    palette = place_colors[0][(reward_panel.prize_frame & 3)];
    if (elapsed >= 0)
    {
        center = x - ((uint32)(font_string_width_measure(3, race_strings.you_are_the) >> 1) - 160);
        menu_reward_title_draw(ordering, center, (uint32)y + 112, race_strings.you_are_the, palette, intensity, elapsed);
    }
    phase = (sint16)reward_panel.prize_phase;
    elapsed = phase - 42;
    if (elapsed >= 0)
    {
        center = x - ((uint32)(font_string_width_measure(3, race_strings.series_champion) >> 1) - 160);
        menu_reward_title_draw(ordering, center, (uint32)y + 136, race_strings.series_champion, palette, intensity, elapsed);
        phase = (sint16)reward_panel.prize_phase;
    }
    if (phase >= 90)
    {
        text_font(2);
        race_text_color_set(menu_pulse_color_calculate(intensity >> 1));
        center = x - ((uint32)(font_string_width_measure(2, race_strings.press_button) >> 1) - 160);
        font_string_draw(ordering, center, (uint32)y + 204, race_strings.press_button);
    }
    menu_pose_model_draw(&prize_pose, ordering, (uint32)x + 160, (uint32)y + 106, 0x15F90, &car_models[0], 8, 36, 8, 101, 0x21C, 192, 96);
    menu_gradient_draw(ordering + 16000, x, y, 320, 240, intensity, 0, 64, 128, 64, 32, 32);
    return 0;
}

MENU_MODEL_POSE prize_pose, reveal_pose;

uint32 menu_prize_initialize(void)
{
    FUNCTION_MARKER(0x80034F08, "GTMAIN.EXE");
    reward_panel.prize_phase = 0;
    menu_pose_initialize(&prize_pose);
    prize_pose.angle_z += 128;
    return 0;
}

uint32 menu_pose_initialize(MENU_MODEL_POSE *pose)
{
    FUNCTION_MARKER(0x8003D1A8, "GTMAIN.EXE");
    *pose = (MENU_MODEL_POSE){.angle_y = 0x4C0, .angle_x = 0x6A0, .y = 0x2EE0, .z = 0xFFF2D100, .remaining = 120};
    return 120;
}

uint32 menu_gradient_draw(uint8 *ordering, sint32 x, sint32 y, sint32 width, sint32 height, sint32 intensity, uint8 r0, uint8 g0, uint8 b0, uint8 r1, uint8 g1, uint8 b1)
{
    FUNCTION_MARKER(0x8003B784, "GTMAIN.EXE");
    uint32 right = x + (uint32)width;
    uint32 top = (uint32)y << 16, bottom = (y + (uint32)height) << 16;
    uint32 coordinates[4] = {(uint16)x | top, (uint16)right | top, (uint16)x | bottom, (uint16)right | bottom};
    uint32 first = 0x38000000, second = 0;
    uint8 rgb[6] = {r0, g0, b0, r1, g1, b1};
    for (uint32 i = 0; i < 3; ++i)
    {
        first |= ((rgb[i] * (uint32)intensity) >> 8 & 255) << (8 * i);
        second |= ((rgb[i + 3] * (uint32)intensity) >> 8 & 255) << (8 * i);
    }
    uint32 colors[4] = {first, first, second, second};
    return packet_gouraud_quad(ordering, coordinates, colors);
}

uint32 packet_gouraud_quad(uint8 *ordering, const uint32 coordinates[4], const uint32 colors[4])
{
    uint8 *packet;
    uint32 value;
    FUNCTION_MARKER(0x8003B6D8, "GTMAIN.EXE");
    packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x08000000;
    value = coordinates[0];
    ((uint32 *)packet)[2] = value;
    value = colors[0];
    ((uint32 *)packet)[1] = value;
    value = coordinates[1];
    ((uint32 *)packet)[4] = value;
    value = colors[1];
    ((uint32 *)packet)[3] = value;
    value = coordinates[2];
    ((uint32 *)packet)[6] = value;
    value = colors[2];
    ((uint32 *)packet)[5] = value;
    value = coordinates[3];
    ((uint32 *)packet)[8] = value;
    value = colors[3];
    ((uint32 *)packet)[7] = value;
    AddPrim(ordering, packet);
    race_frame.cursor = packet + 36;
    return gpu_packet_link((uintptr)packet) + 36;
}

uint32 reward_panel_run(uint32 mode, sint32 rank, uint32 amount, uint32 balance, uint32 flags)
{
    const char *path;
    sint32 palettes, index;
    FUNCTION_MARKER(0x80034F5C, "GTMAIN.EXE");
    printf("prize result menu\n");
    if (!mode && !amount)
        return 1;
    if (flags & 1)
    {
        stream_mode_set(128);
        path = environment_value_get("arcade2.file");
        uint8 directory[4096];
        ARCHIVE_TABLE table = panel_archive_open(path, directory, sizeof(directory));
        path = environment_value_get("arcade2.file");
        uint32 size = car_section_load(path, &table, 6, &car_models[0]);
        path = environment_value_get("arcade2.file");
        uint8 *data = archive_read_section(path, &table, 7);
        CAR_TEXTURE image = car_texture_view(data, archive_section(&table, 7).size);
        texture_page_upload(&image, 8);
        palettes = image.colors;
        for (index = 0; index < palettes; ++index)
        {
            texture_palette_upload(&image, (uint32)index << 8 | 0x24, index);
        }
        free(data);
        menu_model_bundle_relocate(&car_models[0], size, 8);
    }
    reward_panel.mode = (uint8)mode;
    reward_panel.rank = (uint8)rank;
    reward_panel.amount = amount;
    reward_panel.balance = balance;
    reward_panel.flags = (uint8)flags;
    race_effect_target(&race_pages.reward);
    menu_panel_special_bind(&race_pages.begin);
    music_sector_init();
    stream_stop_wait(1);
    menu_frame_run();
    return stream_stop_wait(1);
}

uint32 event_competitor_complete(sint32 competitor)
{
    FUNCTION_MARKER(0x80035138, "GTMAIN.EXE");
    if (competitor < 4)
        return 1;
    if (competitor >= 12)
        game_failure("arcade competitor", competitor);
    const uint8 *row = race_status.profile.options.medals[competitor - 4];
    return row[0] && row[1] && row[2];
}

uint32 event_special_complete_count_get(void)
{
    uint32 index, total = 0;
    FUNCTION_MARKER(0x8003518C, "GTMAIN.EXE");
    for (index = 0; index < 4; ++index)
    {
        total += event_competitor_complete(index + 8);
    }
    return total;
}

uint32 event_all_medals_two(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x800351D4, "GTMAIN.EXE");
    for (row = 0; row < 8; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            if (race_status.profile.options.medals[row][column] < 2)
                return 0;
        }
    }
    return 1;
}

sint32 menu_stack_pop(void)
{
    FUNCTION_MARKER(0x8003532C, "GTMAIN.EXE");
    if (race_navigation.depth <= 0)
        return -1;
    race_navigation.depth -= 1;
    return 0;
}
