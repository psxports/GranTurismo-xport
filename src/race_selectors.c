#include "game_services.h"
#include "game_state.h"
#include "xport_trace.h"

/* GTMAIN.EXE 8003DC04 */
sint32 race_choice_confirm(const PAD_STATE *input, MENU_CHOICE *choice)
{
    sint32 result = race_choice_input(choice, input);
    if (result == -2 && !race_choices.cancel_enabled)
        return -1;
    return result;
}

/* GTMAIN.EXE 80040F18 */
sint32 menu_parameter_selector_input(MENU_LIST *selector, const PAD_STATE *input)
{
    uint32 mode = selector->layout & 31;
    uint32 selected = selector->selected;
    uint16 buttons;
    uint32 backward, forward;
    sint8 previous;
    if (selector->motion)
    {
        uint8 timer = (uint8)(selector->tick + 1);
        selector->tick = timer;
        if ((sint8)timer >= 12)
        {
            selector->motion = 0;
            selector->tick = 0;
        }
        return -1;
    }
    selector->previous = selected;
    buttons = input->pressed;
    if (buttons & 0x6000)
        return (sint8)selected;
    if (buttons & 0x9000)
        return -2;
    buttons |= input->repeated;
    backward = buttons & (mode == 1 ? 0x10 : 0x80);
    forward = buttons & (mode == 1 ? 0x40 : 0x20);
    if (backward && forward)
        return -1;
    if (backward)
    {
        race_sound_effect(1, 0x4000, 0x40, 0);
        if (mode < 2)
            selector->motion = mode ? 3 : 1;
        do
        {
            --selected;
            if ((sint8)selected < 0)
                selected = selector->count - 1;
        } while (selector->items[selected].flags & 0x40);
    }
    else if (forward)
    {
        sint8 count;
        race_sound_effect(1, 0x4000, 0x40, 0);
        if (mode < 2)
        {
            selector->motion = mode ? 4 : 2;
            selector->tick = 0;
        }
        count = selector->count;
        do
        {
            ++selected;
            if ((sint8)selected >= count)
                selected = 0;
        } while (selector->items[selected].flags & 0x40);
    }
    previous = selector->previous;
    selector->selected = selected;
    return previous == (sint8)selected ? -1 : -3;
}

/* GTMAIN.EXE 80046AD4 */
/* GTOS.EXE 8001F22C */
uint32 choice_enter_right(MENU_CHOICE *descriptor)
{
    descriptor->selected = 1;
    descriptor->step = 12;
    return 12;
}

/* GTMAIN.EXE 80046AF4 */
sint32 race_choice_input(MENU_CHOICE *choice, const PAD_STATE *input)
{
    if (choice->step > 0)
        return -1;
    uint16 directions = input->pressed | input->repeated;
    if (directions & 0x80)
    {
        race_sound_effect(0, 0x4000, 0x40, 0);
        choice->selected = 0;
    }
    if (directions & 0x20)
    {
        race_sound_effect(0, 0x4000, 0x40, 0);
        choice->selected = 1;
    }
    uint32 pressed = input->pressed;
    if (pressed & 0x9000)
        return -2;
    return (pressed & 0x6000) ? choice->selected : -1;
}

static sint32 choice_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

static sint32 choice_sub(sint32 a, sint32 b)
{
    return a - (uint32)b;
}

/* GTMAIN.EXE 80046BBC */
uint32 menu_choice_transition_draw(uint8 *ordering, MENU_CHOICE *descriptor, sint32 x, sint32 y, sint32 intensity, uint32 publish, uint32 reverse, uint32 lower_title)
{
    sint32 offset, center, fade, width, title_y, text_y, center16, outline_intensity;
    const char *text;
    sint16 left, middle_left, right, corners[4];
    uint32 color;
    if (descriptor->step > 0)
        descriptor->step = (sint8)(descriptor->step - 1);
    offset = 160 * descriptor->step / 12;
    center = reverse ? choice_sub(x, offset) : choice_add(x, offset);
    fade = (sint32)((intensity >> 1) * (uint32)(12 - descriptor->step)) / 12;
    race_text_color_set(menu_gray((uint8)fade));
    text_font(1);
    text_flags_set(0);
    text = descriptor->title;
    width = font_string_width_measure(1, text);
    title_y = (sint16)y + (lower_title ? 20 : -12);
    center16 = (sint16)center;
    font_string_draw(ordering, choice_sub(center16, width >> 1), title_y, text);
    left = (sint16)choice_add(center, -96);
    middle_left = (sint16)choice_add(center, -1);
    text = descriptor->left;
    right = (sint16)choice_add(center, 95);
    width = font_string_width_measure(1, text);
    text_y = (sint16)y + 3;
    font_string_draw(ordering, choice_sub(center16, choice_add(width, 96) >> 1), text_y, text);
    text = descriptor->right;
    width = font_string_width_measure(1, text);
    font_string_draw(ordering, choice_add(center16, choice_sub(96, width) >> 1), text_y, text);
    outline_intensity = (sint32)(fade * 51u) >> 7;
    corners[0] = left;
    corners[1] = (sint16)y;
    corners[2] = middle_left;
    corners[3] = (sint16)choice_add(y, 15);
    color = menu_gray((uint8)outline_intensity);
    packet_outline_draw(ordering, corners, color);
    corners[0] = (sint16)center;
    corners[1] = (sint16)y;
    corners[2] = right;
    corners[3] = (sint16)choice_add(y, 15);
    color = menu_gray((uint8)outline_intensity);
    packet_outline_draw(ordering, corners, color);
    if (!descriptor->step)
    {
        if (descriptor->selected)
        {
            corners[0] = (sint16)center;
            corners[2] = right;
        }
        else
        {
            corners[0] = left;
            corners[2] = middle_left;
        }
        corners[1] = (sint16)y;
        corners[3] = (sint16)choice_add(y, 15);
        color = menu_pulse_component(2, intensity) & 255;
        if (publish == 1)
            color <<= 16;
        packet_rectangle_draw(ordering, corners, color);
    }
    corners[0] = (sint16)choice_add(center, -96);
    corners[1] = (sint16)y;
    corners[2] = (sint16)choice_add(center, 95);
    corners[3] = (sint16)choice_add(y, 15);
    packet_rectangle_draw(ordering, corners, 0x02000000);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 512));
}

MENU_LIST race_list = {8, 210, 16};

/* GTMAIN.EXE 80040EC4 */
/* GTOS.EXE 80023D44 */
void menu_parameter_selector_reset(MENU_LIST *selector)
{
    selector->selected = 0;
    selector->previous = 0;
    selector->motion = 0;
}

/* GTMAIN.EXE 80041150 */
uint32 menu_item_center_draw(uint8 *ordering, const MENU_LIST_ITEM *descriptor, sint32 x, sint32 y, sint32 intensity)
{
    uint32 kind = descriptor->flags & 63;
    const MENU_SPRITE *sprite;
    uint32 width, scale;
    const char *text;
    sint32 left, top, text_width;
    if (kind == 0)
    {
        sprite = descriptor->sprite;
        scale = descriptor->scale;
        return menu_scaled_sprite(sprite, ordering, (sint16)(x - (uint32)((sint32)(scale * ((uint32)sprite->width >> 1)) >> 7)), (sint16)(y - (uint32)((sint32)(scale * ((uint32)sprite->height >> 1)) >> 7)), (uint8)intensity, scale);
    }
    if (kind == 1)
    {
        sprite = descriptor->sprite;
        return menu_sprite_draw(sprite, ordering, (uint16)(x - ((uint32)sprite->width >> 1)), y - ((uint32)sprite->height >> 1), (uint8)intensity);
    }
    if (kind != 2)
        return 2;
    race_text_color_set(menu_gray((uint8)intensity));
    text_font(2);
    text_flags_set(2);
    text = descriptor->text;
    sprite = descriptor->sprite;
    text_width = font_string_width_measure(2, text);
    width = sprite->width;
    left = x - (uint32)((sint32)(text_width + width) >> 1);
    top = y - ((uint32)sprite->height >> 1);
    font_string_draw(ordering, left + width, top, text);
    return menu_sprite_draw(sprite, ordering, (uint16)left, top, (uint8)intensity);
}

/* GTMAIN.EXE 800412F0 */
uint32 menu_item_transition_draw(LIST_TRANSITION *output, uint8 *ordering, const MENU_LIST *selector, sint32 x, sint32 y, sint32 intensity, uint32 flags)
{
    sint16 previous_x = (sint16)x, current_x = (sint16)x;
    sint16 previous_y = (sint16)y, current_y = (sint16)y;
    sint32 previous_intensity = 0, current_intensity = intensity;
    uint32 color;
    const MENU_LIST_ITEM *descriptor;
    uint32 result, coordinate;
    sint32 mode;
    uint32 stride;
    sint32 step;
    uint32 offset;
    FUNCTION_MARKER(0x800412F0, "GTMAIN.EXE");
    color = menu_palette_color_get(0, intensity);
    output->previous = -1;
    if (selector->motion)
    {
        output->previous = selector->previous;
        mode = (sint8)selector->motion;
        if (mode >= 1 && mode <= 4)
        {
            stride = (sint16)(mode <= 2 ? selector->width : selector->height);
            step = (sint8)selector->tick;
            offset = (sint32)(stride * step) / 12;
            previous_intensity = (sint32)(intensity * (12u - step)) / 12;
            if (mode == 1)
            {
                coordinate = x + offset;
                previous_x = (sint16)coordinate;
                current_x = (sint16)(coordinate - stride);
            }
            else if (mode == 2)
            {
                coordinate = x - offset;
                previous_x = (sint16)coordinate;
                current_x = (sint16)(coordinate + stride);
            }
            else if (mode == 3)
            {
                coordinate = y + offset;
                previous_y = (sint16)coordinate;
                current_y = (sint16)(coordinate - stride);
            }
            else
            {
                coordinate = y - offset;
                previous_y = (sint16)coordinate;
                current_y = (sint16)(coordinate + stride);
            }
        }
        step = (sint8)selector->previous;
        descriptor = &selector->items[step];
        menu_item_center_draw(ordering, descriptor, previous_x, previous_y, previous_intensity >> 1);
        current_intensity = 255 * ((sint8)selector->tick) / 12;
    }
    else
    {
        uint32 orientation = selector->layout;
        if (!(orientation & 32) && (sint8)race_navigation.visible && flags & 1)
        {
            orientation &= 31;
            if (orientation == 1)
            {
                packet_triangle_up(ordering, (sint16)x, ((sint16)y) - (selector->height >> 1) - 12, color);
                packet_triangle_down(ordering, (sint16)x, ((sint16)y) + (selector->height >> 1) + 12, color);
            }
            else if (!orientation)
            {
                packet_triangle_left(ordering, ((sint16)x) - (selector->width >> 1) - 12, (sint16)y, color);
                packet_triangle_right(ordering, ((sint16)x) + (selector->width >> 1) + 12, (sint16)y, color);
            }
            packet_page_set(ordering, 544);
        }
    }
    step = (sint8)selector->selected;
    descriptor = &selector->items[step];
    menu_item_center_draw(ordering, descriptor, current_x, current_y, current_intensity >> 1);
    result = selector->selected;
    output->x = current_x;
    output->y = current_y;
    output->intensity = (uint8)current_intensity;
    output->previous_x = previous_x;
    output->previous_y = previous_y;
    output->previous_intensity = (uint8)previous_intensity;
    output->selected = (sint8)result;
    return result;
}

static sint32 descriptor_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

static sint32 descriptor_div8(uint32 value)
{
    return ((sint32)value) / 8;
}

static void descriptor_scaled_sprite(const MENU_SPRITE *descriptor, uint8 *ordering, sint16 x, sint16 y, sint32 intensity, uint8 scale)
{
    /* Preserve the original byte intensity and full scale argument */
    menu_scaled_sprite(descriptor, ordering, x, y, (uint8)intensity, scale);
}

static uint32 indicator_service(uint8 *ordering, sint32 x, sint32 y, sint32 phase, const CAR_GEOMETRY *model, uint32 size, uint32 page, uint32 vertices, uint32 angle, uint32 flags, uint32 style)
{
    return menu_model_draw(ordering, (sint16)x, (sint16)y, (sint16)phase, model, (uint16)size, (uint16)page, vertices, (uint16)angle, flags, style);
}

/* GTMAIN.EXE 800320E8 */
uint32 menu_mode_setup(sint32 mode)
{
    uint32 selection = 18;
    switch (mode)
    {
        case 0:
        case 1:
        case 5:
        case 6:
        case 7:
        case 8:
            if (!result_panel.flags)
                selection = 16;
            break;
        case 3:
        case 4:
            if ((sint16)result_panel.index < 0)
                selection = 16;
            break;
        default:
            break;
    }
    return menu_asset_activate(selection);
}

ARCADE_SELECTORS arcade_selectors;

void arcade_selectors_reset(void)
{
    static const ARCADE_SELECTORS initial = {
        .mode_rows =
            {
                        {0, 0, race_strings.single_race, 0},
                        {0, 0, race_strings.time_trial, 0},
                        {0, 0, race_strings.battle, 0},
                        {0, 0, arcade_strings.bonus, 0},
                        {0, 0, race_strings.load_game, 0},
                        {0, 0, race_strings.save_game, 0},
                        },
        .mode = {6, 0, 6, 4, 0, 22, 4, 1, 0, 0, 0, arcade_selectors.mode_rows},
        .maker_rows =
            {
                        {2, 0, NULL, &arcade_icons.makers[0]},
                        {2, 0, NULL, &arcade_icons.makers[1]},
                        {2, 0, NULL, &arcade_icons.makers[2]},
                        {2, 0, NULL, &arcade_icons.makers[3]},
                        {2, 0, NULL, &arcade_icons.makers[4]},
                        {2, 0, NULL, &arcade_icons.makers[5]},
                        {2, 0, NULL, &arcade_icons.makers[6]},
                        {2, 0, NULL, &arcade_icons.makers[7]},
                        {2, 0, NULL, &arcade_icons.makers[10]},
                        {2, 0, NULL, &arcade_icons.makers[9]},
                        },
        .maker = {10, 0, 6, 127, 0, 22, 2, 0, 0, 0, 0, arcade_selectors.maker_rows},
        .race_rows =
            {
                        {2, 0, NULL, &arcade_icons.classes[0]},
                        {2, 0, NULL, &arcade_icons.classes[1]},
                        {2, 0, NULL, &arcade_icons.classes[2]},
                        },
        .race = {3, 0, 3, 8, 0, 25, 8, 0, 0, 0, 0, arcade_selectors.race_rows},
        .first_rows =
            {
                        {3, 96, NULL, &arcade_icons.makers[0]},
                        {3, 96, NULL, &arcade_icons.makers[1]},
                        {3, 96, NULL, &arcade_icons.makers[2]},
                        {3, 96, NULL, &arcade_icons.makers[3]},
                        {3, 96, NULL, &arcade_icons.makers[4]},
                        {3, 96, NULL, &arcade_icons.makers[5]},
                        {3, 96, NULL, &arcade_icons.makers[6]},
                        {3, 96, NULL, &arcade_icons.makers[7]},
                        {3, 96, NULL, &arcade_icons.makers[10]},
                        {3, 96, NULL, &arcade_icons.makers[9]},
                        },
        .first = {10, 0, 3, 127, 0, 18, 1, 0, 0, 0, 0, arcade_selectors.first_rows},
        .second = {10, 0, 3, 127, 0, 18, 1, 0, 0, 0, 0, arcade_selectors.first_rows},
        .sound_rows =
            {
                        {1, 0, arcade_strings.laps, 0},
                        {1, 0, arcade_strings.tire_damage, 0},
                        {1, 0, arcade_strings.handicap, 0},
                        {5, 0, arcade_strings.music, 0},
                        {1, 0, arcade_strings.effects, 0},
                        {5, 0, arcade_strings.vibration, 0},
                        },
        .sound = {6, 0, 6, 16, 1, 12, 4, 1, 0, 0, 0, arcade_selectors.sound_rows},
        .view_rows =
            {
                        {1, 0, arcade_strings.view_position, 0},
                        {1, 0, arcade_strings.chase_view, 0},
                        {1, 0, arcade_strings.course_map, 0},
                        {1, 0, arcade_strings.angle, 0},
                        },
        .view = {4, 0, 4, 16, 1, 12, 4, 1, 0, 0, 0, arcade_selectors.view_rows},
        .controls_one_rows =
            {
                        {8, 0, race_strings.exit_race, 0},
                        {8, 0, arcade_strings.defaults, 0},
                        {1, 0, arcade_strings.steering, 0},
                        {5, 0, arcade_strings.acceleration, 0},
                        {1, 0, race_strings.brakes, 0},
                        {1, 0, arcade_strings.reverse, 0},
                        {1, 0, arcade_strings.emergency_brake, 0},
                        {1, 0, arcade_strings.shift_up, 0},
                        {1, 0, arcade_strings.shift_down, 0},
                        {1, 0, arcade_strings.rear_view, 0},
                        {1, 0, arcade_strings.change_views, 0},
                        },
        .controls_one = {11, 0, 11, 3, 32, 12, 4, 1, 0, 0, 0, arcade_selectors.controls_one_rows},
        .controls_two = {11, 0, 11, 16, 32, 12, 4, 1, 0, 0, 0, arcade_selectors.controls_one_rows},
        .calibration_one_rows =
            {
                        {8, 0, "", 0},
                        {8, 0, "", 0},
                        {8, 0, "", 0},
                        {8, 0, "", 0},
                        {8, 0, "", 0},
                        {8, 0, "", 0},
                        {8, 0, "", 0},
                        {0, 0, "", 0},
                        },
        .calibration_one = {8, 0, 8, 3, 0, 12, 4, 1, 0, 0, 0, arcade_selectors.calibration_one_rows},
        .calibration_two = {8, 0, 8, 3, 0, 12, 4, 1, 0, 0, 0, arcade_selectors.calibration_one_rows},
        .theater_rows =
            {
                        {12, 5, arcade_strings.loading, 0},
                        {12, 0, arcade_strings.editing, 0},
                        {12, 4, arcade_strings.deleting, 0},
                        {12, 23, arcade_strings.demo_progress, 0},
                        {12, 2, race_strings.exit_race, 0},
                        },
        .theater = {5, 0, 5, 8, 1, 14, 5, 1, 0, 0, 0, arcade_selectors.theater_rows},
        .setups = {0, 0, 0, 4, 0, 26, 4, 1, 0, 0, 0, NULL},
        .replays = {0, 0, 0, 4, 0, 36, 4, 1, 0, 0, 0, NULL},
    };
    arcade_selectors = initial;
}

RACE_SELECTORS race_selectors;

void race_selectors_reset(void)
{
    static const RACE_SELECTORS initial = {
        .single_rows =
            {
                          {1, 0, race_strings.replay, 0},
                          {1, 4, race_strings.try_again, 0},
                          {5, 23, race_strings.show_grid, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          {5, 2, race_strings.exit_race, 0},
                          },
        .single = {5, 0, 5, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.single_rows},
        .grid_rows =
            {
                          {8, 0, "", 0},
                          {8, 0, "", 0},
                          {8, 0, "", 0},
                          {8, 0, "", 0},
                          {8, 0, "", 0},
                          {8, 0, "", 0},
                          },
        .grid = {6, 0, 6, 7, 1, 16, 8, 1, 0, 0, 0, race_selectors.grid_rows},
        .practice_rows =
            {
                          {1, 3, race_strings.start, 0},
                          {1, 8, race_strings.load_ghost_action, 0},
                          {5, 0, race_strings.exit_race, 0},
                          },
        .practice = {3, 0, 3, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.practice_rows},
        .trial_rows =
            {
                          {1, 2, race_strings.replay, 0},
                          {1, 3, race_strings.try_again, 0},
                          {1, 4, race_strings.ghost, 0},
                          {5, 7, race_strings.show_records, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          {1, 8, race_strings.load_ghost_action, 0},
                          {5, 0, race_strings.exit_race, 0},
                          },
        .trial = {7, 0, 7, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.trial_rows},
        .battle_rows =
            {
                          {1, 2, race_strings.replay, 0},
                          {1, 3, race_strings.try_again, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          {5, 0, race_strings.exit_race, 0},
                          },
        .battle = {4, 0, 4, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.battle_rows},
        .challenge_rows =
            {
                          {1, 2, race_strings.replay, 0},
                          {1, 3, race_strings.try_again, 0},
                          {5, 9, race_strings.show_records, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          {5, 0, race_strings.exit_race, 0},
                          },
        .challenge = {5, 0, 5, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.challenge_rows},
        .championship_rows =
            {
                          {1, 2, race_strings.replay, 0},
                          {1, 3, race_strings.next_session, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          },
        .championship = {3, 0, 3, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.championship_rows},
        .hires_rows =
            {
                          {1, 2, race_strings.replay, 0},
                          {1, 3, race_strings.try_again, 0},
                          {5, 7, race_strings.show_records, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          {5, 0, race_strings.exit_race, 0},
                          },
        .hires = {5, 0, 5, 7, 1, 15, 2, 1, 0, 0, 0, race_selectors.hires_rows},
        .events_rows =
            {
                          {12, 0, race_strings.replay, 0},
                          {12, 4, race_strings.try_again, 0},
                          {8, 0, "", 0},
                          {13, 5, race_strings.save_replay_action, 0},
                          {12, 23, race_strings.show_records, 0},
                          {12, 22, race_strings.exit_race, 0},
                          },
        .events = {6, 0, 6, 13, 1, 13, 5, 1, 0, 0, 0, race_selectors.events_rows},
        .records = {1, 0, 4, 16, 1, 16, 18, 1, 0, 0, 0, NULL},
        .pit_rows =
            {
                          {12, 4, race_strings.start_qualify, 0},
                          {12, 0, race_strings.test_run, 0},
                          {12, 11, race_strings.car_settings, 0},
                          {12, 23, race_strings.entry_list, 0},
                          {12, 22, race_strings.exit_race, 0},
                          },
        .pit = {5, 0, 5, 6, 1, 13, 5, 1, 0, 0, 0, race_selectors.pit_rows},
        .settings_rows =
            {
                          {12, 9, race_strings.settings, 0},
                          {12, 10, race_strings.parts, 0},
                          {12, 4, race_strings.save_settings, 0},
                          {12, 5, race_strings.load_settings, 0},
                          {12, 22, race_strings.go_back, 0},
                          },
        .settings = {5, 0, 5, 6, 1, 13, 5, 1, 0, 0, 0, race_selectors.settings_rows},
        .setups = {0, 0, 0, 4, 0, 26, 4, 1, 0, 0, 0, NULL},
        .replays = {0, 0, 0, 4, 0, 36, 4, 1, 0, 0, 0, NULL},
        .parts = {9, 0, 9, 6, 2, 12, 4, 1, 0, 0, 0, NULL},
        .theater_rows =
            {
                          {12, 5, arcade_strings.loading, 0},
                          {12, 0, arcade_strings.editing, 0},
                          {12, 4, arcade_strings.deleting, 0},
                          {12, 23, arcade_strings.demo_progress, 0},
                          {12, 2, race_strings.exit_race, 0},
                          },
        .theater = {5, 0, 5, 8, 1, 14, 5, 1, 0, 0, 0, race_selectors.theater_rows},
        .final_rows =
            {
                          {1, 2, race_strings.replay, 0},
                          {5, 5, race_strings.save_replay_action, 0},
                          {5, 2, race_strings.resume, 0},
                          },
    };
    race_selectors = initial;
}

/* GTMAIN.EXE 8003B87C */
/* GTOS.EXE 80022A0C */
void menu_selector_reset(VERTICAL_MENU *selector)
{
    selector->selected = 0;
    selector->previous = 0;
    selector->motion = 0;
}

/* GTMAIN.EXE 8003C28C */
uint32 menu_indicator_draw(uint8 *ordering, sint32 x, sint32 y, sint32 phase, uint32 flags, uint32 descriptor_index, uint32 style, uint32 page)
{
    if (descriptor_index >= ROSTER_CAPACITY)
        game_failure("menu car index", descriptor_index);
    const RACE_CAR_ENTRY *car = &race_roster.cars[descriptor_index];
    return indicator_service(ordering, x, y, phase, car->geometry, car->tpage, car->clut + (page << 8) & 65535, 6, 0x7FD3, flags, style);
}

/* GTMAIN.EXE 8003BA30 */
sint32 menu_descriptor_draw(uint8 *ordering, VERTICAL_MENU *selector, sint32 x, sint32 y, sint32 intensity, MENU_LAYOUT_ROWS *output)
{
    sint32 count, selected, half, start, end, target, total, stride, spacing, align, muted;
    sint32 first = 0, last = 0, offset = 0, position = (uint16)y;
    uint32 i = 0;
    sint16 corners[4];
    FUNCTION_MARKER(0x8003BA30, "GTMAIN.EXE");
    text_flags_set(0);
    count = selector->visible;
    half = count / 2;
    selected = selector->selected;
    stride = selector->height;
    stride = descriptor_add(stride, selector->spacing);
    align = selector->layout;
    muted = align & 32;
    align &= 31;
    spacing = selector->gap;
    start = selected - half;
    if (start < 0)
        start = 0;
    total = selector->count;
    if (total < start + count)
        start = total - count;
    end = start + count;
    target = selector->previous - half;
    if (target < 0)
        target = 0;
    if (total < target + count)
        target = total - count;
    if (start != target)
    {
        selector->motion = (sint8)(target < start ? 3 : 4);
        selector->timer = (sint8)8;
    }
    if (selector->motion)
    {
        sint32 remaining = (sint8)(selector->timer - 1);
        selector->timer = (sint8)remaining;
        if (remaining > 0)
        {
            if (selector->motion == 3)
            {
                --start;
                offset = descriptor_div8(stride * (uint32)(8 - remaining));
                position = descriptor_add(position, -offset);
                first = start;
                last = end - 1;
            }
            else if (selector->motion == 4)
            {
                ++end;
                offset = descriptor_div8(stride * (uint32)remaining);
                position = descriptor_add(position, -offset);
                last = start;
                first = end - 1;
            }
            offset = descriptor_add(offset, -stride);
        }
        else
        {
            selector->motion = (sint8)0;
            selector->timer = (sint8)0;
        }
    }
    target = start;
    if (start < 0 || end > total || end - start > 23)
        game_failure("visible menu rows", end);
    static const VERTICAL_ROW blank = {8};
    while (start < end)
    {
        const VERTICAL_ROW *row = selector->rows ? selector->rows + start : &blank;
        sint32 brightness = intensity, draw_x = x;
        uint32 type;
        const MENU_SPRITE *resource;
        if (output)
            output->selected[i] = (sint8)start;
        if (row->flags & 64)
            brightness >>= 1;
        if (selector->motion)
        {
            if (start == first)
                brightness = descriptor_div8(brightness * (uint32)selector->timer);
            else if (start == last)
                brightness = descriptor_add(brightness, -descriptor_div8(brightness * (uint32)selector->timer));
        }
        type = row->flags & 63;
        if (type < 2 || type >= 4 && (type >= 12 || type < 10))
        {
            uint32 color = (start == selected && !muted) ? menu_pulse_color_calculate(brightness >> 1) : menu_gray((uint8)(brightness >> 1));
            race_text_color_set(color);
        }
        else if (start == selected && !muted)
            brightness = menu_pulse_component(0, brightness);
        type = row->flags & 63;
        if (type == 8 || type == 9 || type == 10 || type == 11)
        {
            if (type == 9 || type == 11)
                position = descriptor_add(position, spacing);
        }
        else if (type == 2 || type == 3 || type == 6 || type == 7)
        {
            if (type == 6 || type == 7)
                position = descriptor_add(position, spacing);
            resource = row->sprite;
            if (type == 3 || type == 7)
            {
                if (!align || align == 2)
                {
                    uint32 width = resource->width, scale = row->style;
                    draw_x = x - ((width * scale) >> (align ? 7 : 8));
                }
                {
                    const MENU_SPRITE *descriptor = row->sprite;
                    descriptor_scaled_sprite(descriptor, ordering + 4, (sint16)draw_x, (sint16)position, brightness >> 1, row->style);
                }
            }
            else
            {
                if (!align || align == 2)
                {
                    uint32 width = resource->width;
                    if (!align)
                        width >>= 1;
                    draw_x = x - width;
                }
                menu_sprite_draw(resource, ordering + 4, (uint16)draw_x, (sint16)position, (uint8)(brightness >> 1));
            }
        }
        else
        {
            sint32 font = 3;
            if (type == 4 || type == 5 || type == 13)
                position = descriptor_add(position, spacing);
            const char *text = row->text;
            if (type == 12 || type == 13 || type == 14)
            {
                uint32 width = type == 14 ? font_string_width_measure(2, text) : 320;
                uint32 color;
                corners[0] = (sint16)x;
                corners[1] = (sint16)((uint32)position + 17);
                corners[2] = (sint16)(x + width - 1);
                corners[3] = (sint16)((uint32)position + 17);
                color = menu_palette_color_get(row->style, brightness);
                packet_rectangle_draw(ordering + 4, corners, color | 0x02000000);
                corners[0] = (sint16)((uint32)x - 20);
                corners[1] = (sint16)((uint32)position + 3);
                corners[2] = (sint16)((uint32)x - 10);
                corners[3] = (sint16)((uint32)position + 13);
                color = menu_palette_color_get(row->style, brightness);
                packet_rectangle_draw(ordering + 4, corners, color);
                font = 2;
            }
            else if (type == 1 || type == 5)
                font = 2;
            text_font(font);
            if (!align || align == 2)
            {
                sint32 width = font_string_width_measure(font, text);
                if (!align)
                    width >>= 1;
                draw_x = x - (uint32)width;
            }
            font_string_draw(ordering + 4, (sint16)draw_x, (sint16)position, text);
        }
        if (output)
        {
            output->brightness[i] = (uint8)(brightness >> 1);
            output->x[i] = (sint16)draw_x;
            output->y[i] = (sint16)position;
        }
        ++start;
        position = descriptor_add(position, stride);
        ++i;
    }
    if (race_navigation.visible)
    {
        uint32 color = menu_palette_color_get(0, intensity);
        if (target)
            packet_triangle_up(ordering, x, descriptor_add(y, -8), color);
        if (end != selector->count)
            packet_triangle_down(ordering, x, descriptor_add((sint16)position, descriptor_add(offset, 9)), color);
        packet_page_set(ordering, 544);
    }
    if (output)
    {
        output->scroll = (sint16)offset;
        output->selected[i] = -1;
    }
    return -1;
}

/* GTMAIN.EXE 8003B8EC */
/* GTOS.EXE 80022A7C */
sint32 menu_list_select(VERTICAL_MENU *list, sint32 selection)
{
    list->previous = list->selected;
    if (selection < 0)
        selection = 0;
    sint32 in_range = selection < list->count;
    if (!in_range)
        selection = list->count - 1;
    list->selected = (sint8)selection;
    return in_range;
}

/* GTMAIN.EXE 8003B928 */
/* GTOS.EXE 80022AB8 */
sint32 menu_list_extent(VERTICAL_MENU *list)
{
    return list->visible * list->height + (list->visible - 1) * list->spacing;
}

/* GTMAIN.EXE 800461A0 */
uint32 menu_selection_snapshot_initialize(void)
{
    FUNCTION_MARKER(0x800461A0, "GTMAIN.EXE");
    if ((uint32)parts_menu.part_type == 27 || (uint32)parts_menu.part_type == 35)
    {
        sint32 count = race_selectors.parts.count, i;
        if ((uint32)count > 5)
            game_failure("parts preview count", (uint32)count);
        parts_menu.preview_count = (sint16)count;
        for (i = 0; i < count; ++i)
        {
            parts_menu.preview_enabled[i] = 0;
            if (!(race_selectors.parts.rows[i].flags & 0x40))
                parts_menu.preview_enabled[i] = 1;
        }
        parts_menu.pending = 0;
        GEAR_SUMMARY gears;
        menu_selection_peak_reset(&parts_menu.peaks);
        race_specification_summary(&race_roster.specs[0], &gears, &parts_menu.current);
        menu_selection_peak_update(&parts_menu.peaks, &gears, &parts_menu.current);
    }
    else
    {
        parts_menu.pending = -1;
    }
    menu_selector_reset(&race_selectors.parts);
    return 0;
}
