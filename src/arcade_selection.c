#include <stdio.h>
#include <string.h>

#include "arcade_selection.h"
#include "arcade_display.h"
#include "arcade_interface.h"
#include "arcade_program.h"
#include "arcade_scenes.h"
#include "arcade_video.h"
#include "disc_files.h"
#include "game_services.h"
#include "game_state.h"
#include "race_transitions.h"

ARCADE_SELECTION arcade_selection;

const ARCADE_CAR_INFO arcade_catalog[10][4] = {
    {
     {0, 48, {205, 255, 255}, 15, 280},
     {0, 16, {205, 205, 155}, 14, 280},
     {0, 80, {155, 155, 155}, 12, 205},
     {0, 128, {105, 55, 155}, 13, 150},
     },
    {
     {1, 32, {205, 255, 255}, 6, 280},
     {1, 64, {155, 155, 155}, 7, 200},
     {1, 64, {155, 105, 255}, 5, 200},
     {1, 128, {105, 105, 155}, 4, 170},
     },
    {
     {2, 18, {205, 255, 255}, 0, 265},
     {2, 80, {105, 155, 205}, 1, 215},
     {2, 144, {55, 55, 205}, 2, 130},
     {2, 144, {105, 105, 205}, 3, 130},
     },
    {
     {3, 50, {205, 255, 205}, 9, 280},
     {3, 64, {155, 255, 255}, 10, 230},
     {3, 64, {155, 155, 255}, 8, 200},
     {3, 128, {105, 105, 205}, 11, 175},
     },
    {
     {4, 16, {205, 255, 105}, 24, 340},
     {4, 16, {205, 255, 105}, 25, 340},
     {4, 16, {255, 255, 255}, 24, 280},
     {4, 16, {255, 255, 255}, 24, 280},
     },
    {
     {5, 16, {205, 205, 105}, 31, 289},
     {5, 16, {255, 255, 155}, 30, 335},
     {5, 16, {255, 255, 155}, 29, 335},
     {5, 16, {255, 255, 55}, 32, 441},
     },
    {
     {6, 18, {205, 205, 255}, 22, 280},
     {6, 48, {155, 205, 205}, 20, 255},
     {6, 32, {205, 205, 255}, 21, 245},
     {6, 80, {105, 155, 155}, 23, 240},
     },
    {
     {7, 50, {155, 255, 255}, 18, 280},
     {7, 50, {155, 155, 205}, 16, 280},
     {7, 50, {155, 255, 255}, 19, 280},
     {7, 50, {155, 155, 255}, 17, 280},
     },
    {
     {10, 16, {255, 255, 205}, 28, 223},
     {10, 16, {255, 255, 205}, 27, 456},
     {10, 16, {255, 255, 205}, 26, 400},
     {10, 16, {255, 255, 255}, 27, 455},
     },
    {
     {9, 16, {255, 255, 155}, 33, 355},
     {9, 16, {255, 255, 205}, 34, 345},
     {9, 16, {255, 255, 205}, 35, 340},
     {9, 16, {255, 255, 255}, 35, 280},
     },
};

const uint8 arcade_category_count[10] = {4, 4, 4, 4, 2, 4, 4, 4, 3, 3};
const uint8 arcade_category_base[10] = {48, 24, 0, 40, 32, 8, 64, 56, 16, 72};

uint32 arcade_load_begin(void)
{
    FUNCTION_MARKER(0x800186E8, "GTOS.EXE");
    if ((sint8)arcade_selection.busy == 1)
        return 0;
    arcade_selection.pair = 0;
    arcade_selection.part = 0;
    arcade_selection.read_state = 0;
    arcade_selection.busy = 1;
    return 1;
}

uint32 arcade_car_buffers(sint32 category, uint32 player)
{
    static uint32 packed[2][4][2][4097];
    uint32 index, pair;
    FUNCTION_MARKER(0x8001872C, "GTOS.EXE");
    if ((uint32)category >= 10 || player >= 2)
        game_failure("arcade category", (uint32)category);
    index = arcade_category_base[category];
    for (pair = 0; pair < 4; ++pair)
    {
        ARCADE_CAR_PAIR *row = &arcade_selection.players[player].pairs[pair];
        row->texture = (uint8 *)packed[player][pair][0];
        ARCHIVE_SECTION texture = archive_section(&arcade_selection.directory, index);
        ARCHIVE_SECTION model = archive_section(&arcade_selection.directory, index + 1);
        row->texture_bytes = texture.size;
        if (texture.compressed_size > 16384 || model.compressed_size > 16384 || texture.size > 41056 || model.size > 24576)
            game_failure("arcade car sections", index);
        row->model = (uint8 *)packed[player][pair][1];
        row->model_bytes = model.size;
        index += 2;
        row->loaded = 0;
    }
    arcade_selection.players[player].previous_car = 0;
    arcade_selection.players[player].unpack_stage = 0;
    return 0;
}

void arcade_car_logo_bind(MENU_LIST *entries, ARCADE_RATING *progress, uint32 index, uint32 style)
{
    FUNCTION_MARKER(0x80018DBC, "GTOS.EXE");
    if (index >= 4)
        game_failure("arcade rating index", index);
    if (style >= 4)
        game_failure("car logo slot", style);
    entries->items[index].sprite = &arcade_icons.cars[style];
    progress[index].ticks = 0;
}

uint32 arcade_ratings_init(ARCADE_RATING *destination, uint32 category)
{
    FUNCTION_MARKER(0x80018DF0, "GTOS.EXE");
    if (category >= 10)
        game_failure("arcade ratings category", category);
    for (uint32 index = 0; index < 4; ++index)
    {
        destination[index].ticks = 0;
        for (uint32 bar = 0; bar < 3; ++bar)
        {
            destination[index].values[bar] = arcade_catalog[category][index].ratings[bar];
        }
    }
    return 0;
}

sint32 arcade_default_variant(sint32 count, sint32 index, uint32 forward)
{
    FUNCTION_MARKER(0x80019720, "GTOS.EXE");
    if (forward)
    {
        if (index >= count)
            return (uint32)count - 1;
        return index;
    }
    index = count - ((uint32)index + 1);
    return index < 0 ? 0 : index;
}

void arcade_player_cancel(uint32 player)
{
    FUNCTION_MARKER(0x800198CC, "GTOS.EXE");
    if ((uint32)(sint8)arcade_selection.owner == player + 1)
    {
        arcade_load_cancel();
        arcade_selection.owner = 0;
    }
    arcade_selection.players[player].load_stage = 0;
    return;
}

uint32 arcade_palette_select(uint32 index)
{
    FUNCTION_MARKER(0x8001994C, "GTOS.EXE");
    if (index >= 7)
        game_failure("arcade palette", index);
    uint8 value = arcade_palettes[index];
    arcade_pages.manufacturer.palette = value;
    arcade_pages.car.palette = value;
    arcade_pages.course.palette = value;
    return value;
}

sint32 preview_delayed_slot(void)
{
    sint32 delay;
    FUNCTION_MARKER(0x80018AFC, "GTOS.EXE");
    delay = (sint8)arcade_selection.preview_warmup;
    if (delay <= 0)
        return arcade_selection.preview_phase;
    arcade_selection.preview_warmup = (uint8)(delay - 1);
    return -1;
}

sint32 arcade_car_change(sint32 selected, uint32 player)
{
    sint32 previous;
    FUNCTION_MARKER(0x80018240, "GTOS.EXE");
    previous = (sint8)arcade_selection.players[player].previous_car;
    if (previous != selected)
    {
        arcade_selection.players[player].previous_car = (uint8)selected;
        arcade_selection.players[player].unpack_stage = 0;
    }
    return previous;
}

uint32 arcade_single_car_open(void)
{
    FUNCTION_MARKER(0x8001AA2C, "GTOS.EXE");
    return arcade_single_car_initialize(arcade_status.language);
}

uint32 arcade_single_car_reload(void)
{
    FUNCTION_MARKER(0x8001AB3C, "GTOS.EXE");
    arcade_load_reset();
    arcade_request_cars(0);
    arcade_car_change(((sint8)arcade_lists.cars.selected), 0);
    return 0;
}

uint32 choice_resume(MENU_CHOICE *descriptor)
{
    FUNCTION_MARKER(0x8001F240, "GTOS.EXE");
    descriptor->step = 12;
    return 12;
}

uint32 arcade_duel_initialize(uint32 unlocked)
{
    uint32 count;
    FUNCTION_MARKER(0x8001C204, "GTOS.EXE");
    if (!unlocked)
    {
        arcade_selectors.first.rows[1].flags = 8;
    }
    count = arcade_bonus_unlock_count_get() + 6;
    if (count > 10)
        game_failure("duel manufacturer count", count);
    arcade_selectors.first.count = count;
    arcade_selectors.second.count = count;
    arcade_mode_music_stop();
    arcade_sequence_play(1);
    arcade_load_reset();
    arcade_player_cancel(0);
    arcade_player_cancel(1);
    arcade_car_change(0, 0);
    arcade_car_change(0, 1);
    arcade_selection.players[0].phase = 0;
    arcade_selection.players[1].phase = 0;
    menu_selector_reset(&arcade_selectors.first);
    menu_selector_reset(&arcade_selectors.second);
    return 0;
}

uint32 arcade_duel_open(void)
{
    FUNCTION_MARKER(0x8001C1FC, "GTOS.EXE");
    return arcade_duel_initialize(arcade_status.language);
}

uint32 arcade_duel_reload(void)
{
    FUNCTION_MARKER(0x8001C2C0, "GTOS.EXE");
    printf("2p ret ok\n");
    arcade_load_reset();
    arcade_request_cars(0);
    arcade_request_cars(1);
    arcade_car_change(((sint8)arcade_lists.first_cars.selected), 0);
    arcade_car_change(((sint8)arcade_lists.second_cars.selected), 1);
    return 0;
}

sint32 arcade_player_select(uint32 player)
{
    sint32 category, selected, count, result;
    FUNCTION_MARKER(0x8001B414, "GTOS.EXE");
    if (player == 0)
    {
        menu_parameter_selector_reset(&arcade_lists.first_cars);
        arcade_ratings_init(arcade_selection.players[0].ratings, ((sint8)arcade_selection.players[0].category));
        category = (sint8)arcade_selection.players[0].category;
        selected = (sint8)arcade_lists.first_cars.selected;
        arcade_selection.players[0].logo_slot = 0;
        arcade_car_logo_load(category, selected, 0);
        arcade_car_logo_bind(&arcade_lists.first_cars, arcade_selection.players[0].ratings, ((sint8)arcade_lists.first_cars.selected), (sint8)arcade_selection.players[0].logo_slot);
    }
    else if (player == 1)
    {
        menu_parameter_selector_reset(&arcade_lists.second_cars);
        arcade_ratings_init(arcade_selection.players[1].ratings, ((sint8)arcade_selection.players[1].category));
        category = (sint8)arcade_selection.players[1].category;
        selected = (sint8)arcade_lists.second_cars.selected;
        arcade_selection.players[1].logo_slot = 2;
        arcade_car_logo_load(category, selected, 2);
        arcade_car_logo_bind(&arcade_lists.second_cars, arcade_selection.players[1].ratings, ((sint8)arcade_lists.second_cars.selected), (sint8)arcade_selection.players[1].logo_slot);
    }
    arcade_request_cars(player);
    arcade_selection.players[player].rotation = 3584;
    count = arcade_variant_count_get(((sint8)arcade_selection.players[player].category), 0);
    arcade_selection.players[player].variant_count = (uint8)count;
    result = arcade_default_variant(count, 0, player);
    arcade_selection.players[player].variant_cursor = (uint8)result;
    return result;
}

sint32 arcade_player_input(uint32 player, const PAD_STATE *input, VERTICAL_MENU *category_selector, MENU_LIST *selector, ARCADE_RATING *progress, MENU_CHOICE *first_transition, MENU_CHOICE *second_transition)
{
    sint32 selected, choice, count;
    uint32 pressed, style, car;
    FUNCTION_MARKER(0x8001B584, "GTOS.EXE");
    arcade_player_load(player);
    arcade_car_unpack(((sint8)arcade_selection.players[player].category), ((sint8)selector->selected), player);
    switch ((sint8)arcade_selection.players[player].phase)
    {
        case 0:
            selected = arcade_selector_input(category_selector, input);
            if (selected == -2)
                return -1;
            if (selected == -1)
                return 0;
            arcade_ui_effect_play(5);
            arcade_selection.players[player].category = (uint8)selected;
            if ((uint32)selected >= 10)
                game_failure("arcade category", (uint32)selected);
            selector->count = arcade_category_count[selected];
            arcade_selection.players[player].phase = 1;
            arcade_player_select(player);
            return 0;
        case 1:
            selected = arcade_list_input(selector, input);
            if (selected == -2)
            {
                arcade_ui_effect_play(3);
                arcade_selection.players[player].phase = 0;
                arcade_player_cancel(player);
                return 0;
            }
            if (selected == -1)
            {
                pressed = input->pressed;
                choice = (sint8)arcade_selection.players[player].variant_cursor;
                if (pressed & 16)
                {
                    --choice;
                    if (choice < 0)
                        choice = (sint8)arcade_selection.players[player].variant_count - 1;
                }
                if (pressed & 64)
                {
                    count = (sint8)arcade_selection.players[player].variant_count;
                    ++choice;
                    if (choice >= count)
                        choice = 0;
                }
                if (choice != (sint8)arcade_selection.players[player].variant_cursor)
                    arcade_ui_effect_play(0);
                arcade_selection.players[player].variant_cursor = (uint8)choice;
                return 0;
            }
            if (selected == -3)
            {
                style = arcade_selection.players[player].logo_slot ^ 1;
                arcade_selection.players[player].logo_slot = (uint8)style;
                arcade_car_logo_load(((sint8)arcade_selection.players[player].category), ((sint8)selector->selected), (sint8)style);
                arcade_car_logo_bind(selector, progress, ((sint8)selector->selected), ((sint8)arcade_selection.players[player].logo_slot));
                arcade_car_change(((sint8)selector->selected), player);
                count = arcade_variant_count_get(((sint8)arcade_selection.players[player].category), ((sint8)selector->selected));
                arcade_selection.players[player].variant_count = (uint8)count;
                selected = arcade_default_variant(count, ((sint8)selector->selected), player);
                arcade_selection.players[player].variant_cursor = (uint8)selected;
                arcade_selection.players[player].rotation = 3584;
                return 0;
            }
            arcade_ui_effect_play(5);
            car = arcade_selection.players[player].variant_cursor;
            arcade_selection.players[player].car = (uint8)selected;
            arcade_selection.players[player].phase = 2;
            arcade_selection.players[player].model_variant = (uint8)car;
            choice_enter_left(first_transition);
            return 0;
        case 2:
            selected = arcade_choice_input(first_transition, input);
            if (selected == -2)
            {
                arcade_ui_effect_play(3);
                arcade_selection.players[player].phase = 1;
            }
            else if (selected != -1)
            {
                arcade_ui_effect_play(5);
                arcade_selection.players[player].transmission = (uint8)selected;
                arcade_selection.players[player].phase = 24;
                choice_enter_left(second_transition);
            }
            return 0;
        case 4:
            arcade_selection.players[player].phase = 24;
            choice_enter_left(second_transition);
            return 0;
        case 24:
            selected = arcade_choice_input(second_transition, input);
            if (selected == -2)
            {
                arcade_ui_effect_play(3);
                arcade_selection.players[player].phase = 2;
                choice_resume(first_transition);
                return 0;
            }
            if (selected == -1)
                return 0;
            arcade_ui_effect_play(5);
            arcade_selection.players[player].phase = 25;
            arcade_selection.players[player].color = (uint8)selected;
            return 1;
        case 25:
            if (!(input->pressed & 0x9000))
                return 1;
            arcade_ui_effect_play(3);
            arcade_selection.players[player].phase = 24;
            choice_resume(second_transition);
            return 0;
        default:
            arcade_selection.players[player].phase = (uint8)(arcade_selection.players[player].phase + 1);
            return 0;
    }
}

sint32 arcade_duel_input(void)
{
    sint32 first, second, result = 0;
    FUNCTION_MARKER(0x8001BA1C, "GTOS.EXE");
    arcade_spinner_next();
    if (!arcade_navigation.enabled)
        return 0;
    first = arcade_player_input(0, &arcade_pads[0], &arcade_selectors.first, &arcade_lists.first_cars, arcade_selection.players[0].ratings, &arcade_choices.style[0], &arcade_choices.transmission[0]);
    second = arcade_player_input(1, &arcade_pads[1], &arcade_selectors.second, &arcade_lists.second_cars, arcade_selection.players[1].ratings, &arcade_choices.style[1], &arcade_choices.transmission[1]);
    if (first < 0 || second < 0)
    {
        arcade_ui_effect_play(2);
        result = 1;
        arcade_load_reset();
        arcade_player_cancel(0);
        arcade_player_cancel(1);
        arcade_sequence_stop();
    }
    if (first > 0 && second > 0)
    {
        arcade_ui_effect_play(4);
        result = 3;
        arcade_menu_push(&arcade_pages.course);
        arcade_selection.players[0].phase = 3;
        arcade_selection.players[1].phase = 3;
    }
    return result;
}

uint32 arcade_duel_makers_draw(VERTICAL_MENU *selector, uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    MENU_LAYOUT_ROWS layout;
    uint32 index = 0, result, level;
    sint32 item, first_width, second_width;
    FUNCTION_MARKER(0x8001BB84, "GTOS.EXE");
    arcade_selector_draw(ordering, selector, x, y, framebuffer, intensity, &layout);
    result = arcade_status.language;
    if (!result)
    {
        item = layout.selected[0];
        while (item >= 0)
        {
            if (item == 1)
            {
                first_width = (arcade_icons.makers[1].width * (uint32)selector->rows[1].style) >> 7;
                second_width = (arcade_icons.makers[12].width * (uint32)selector->rows[1].style) >> 7;
                level = layout.brightness[index];
                if (selector->selected == 1)
                    level = arcade_pulse_component(0, level);
                arcade_scaled_sprite(&arcade_icons.makers[1], ordering + 4, layout.x[index] - ((first_width + second_width) >> 1), layout.y[index], level, selector->rows[1].style);
                arcade_scaled_sprite(&arcade_icons.makers[12], ordering + 4, layout.x[index] - ((second_width - first_width) >> 1), layout.y[index], level, selector->rows[1].style);
            }
            ++index;
            item = layout.selected[index];
            result = 1;
        }
    }
    return result;
}

sint32 arcade_duel_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    sint16 corners[4];
    LIST_TRANSITION output;
    uint32 width;
    sint32 phase;
    sint16 next_rotation;
    FUNCTION_MARKER(0x8001BD20, "GTOS.EXE");
    width = font_string_width_measure(2, arcade_strings.second_player);
    arcade_text_color_set(menu_gray(intensity >> 2));
    arcade_font_select(2);
    arcade_text_flags_set(0);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x + 16, y + 16, arcade_strings.first_player, 0, 1);
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering), x - (width - 303), y + 208, arcade_strings.second_player, 0, 1);
    phase = (sint8)arcade_selection.players[0].phase;
    if (phase == 0)
    {
        arcade_duel_makers_draw(&arcade_selectors.first, ordering, x + 198, y + 34, framebuffer, intensity);
    }
    else
    {
        if (phase == 2)
        {
            arcade_list_draw(&output, ordering, &arcade_lists.first_cars, x + 96, y + 52, intensity, 0);
            arcade_choice_draw(ordering, &arcade_choices.style[0], x + 204, y + 86, intensity, 1, 1, 0);
        }
        else
        {
            if (phase == 24)
                arcade_choice_draw(ordering, &arcade_choices.transmission[0], x + 204, y + 86, intensity, 0, 1, 0);
            arcade_list_draw(&output, ordering, &arcade_lists.first_cars, x + 96, y + 52, intensity, phase == 1);
        }
        arcade_car_info_draw(ordering, &output, arcade_selection.players[0].ratings, 0, 0, 0, 0, 150, y + 86, 1, 54, y + 93, -76, y + 76);
        arcade_car_model(ordering, output.x + 134, y + 48, 0, ((sint8)arcade_selection.players[0].variant_cursor), ((sint16)arcade_selection.players[0].rotation), 470, 6);
        next_rotation = arcade_selection.players[0].rotation + 10;
        arcade_selection.players[0].rotation = next_rotation;
        if (next_rotation >= 4096)
            arcade_selection.players[0].rotation = 0;
    }
    phase = (sint8)arcade_selection.players[1].phase;
    if (phase == 0)
    {
        arcade_duel_makers_draw(&arcade_selectors.second, ordering, x + 122, y + 152, framebuffer, intensity);
    }
    else
    {
        if (phase == 2)
            arcade_choice_draw(ordering, &arcade_choices.style[1], x + 116, y + 143, intensity, 1, 0, 1);
        else if (phase == 24)
            arcade_choice_draw(ordering, &arcade_choices.transmission[1], x + 116, y + 143, intensity, 0, 0, 1);
        arcade_list_draw(&output, ordering, &arcade_lists.second_cars, x + 224, y + 188, intensity, phase == 1);
        arcade_car_info_draw(ordering, &output, arcade_selection.players[1].ratings, 1, 0, 0, 0, -102, y + 143, 1, -198, y + 150, -39, y + 144);
        arcade_car_model(ordering, output.x - 134, y + 186, 1, ((sint8)arcade_selection.players[1].variant_cursor), ((sint16)arcade_selection.players[1].rotation), 470, 6);
        next_rotation = arcade_selection.players[1].rotation + 10;
        arcade_selection.players[1].rotation = next_rotation;
        if (next_rotation >= 4096)
            arcade_selection.players[1].rotation = 0;
    }
    corners[0] = (sint16)x;
    corners[1] = (sint16)y;
    corners[2] = (sint16)(x + 319);
    corners[3] = (sint16)(y + 239);
    arcade_fill_rect(ordering + 4096, corners, 0x02000000);
    arcade_texture_page(ordering + 4096, 512);
    return 0;
}

void preview_frame_ready(void)
{
    uint32 index, count;
    FUNCTION_MARKER(0x80018A20, "GTOS.EXE");
    index = arcade_selection.preview_phase + 1;
    arcade_selection.preview_phase = index;
    if (index == 2)
        arcade_selection.preview_phase = 0;
    count = arcade_selection.preview_frames;
    arcade_selection.preview_ready = 1;
    arcade_selection.preview_frames = count + 1;
}

/* GTOS.EXE 8001B338 */
uint32 arcade_track_init(void)
{
    sint32 competitor;
    FUNCTION_MARKER(0x8001B338, "GTOS.EXE");
    for (competitor = 4; competitor < 8; ++competitor)
    {
        if (arcade_track_unlocked(competitor))
            arcade_lists.tracks.items[competitor].flags &= 63;
        else
            arcade_lists.tracks.items[competitor].flags |= 64;
    }
    arcade_track_preview_initialize();
    if ((sint8)arcade_selection.mode == 6)
    {
        menu_parameter_selector_reset(&arcade_lists.short_tracks);
        arcade_track_logo_load(44);
        arcade_track_preview_request(arcade_track(6, 0)->preview);
    }
    else
    {
        menu_parameter_selector_reset(&arcade_lists.tracks);
        arcade_track_logo_load(36);
        arcade_track_preview_request(arcade_track(arcade_selection.mode, 0)->preview);
    }
    return 0;
}

uint32 arcade_track_unlocked(sint32 competitor)
{
    FUNCTION_MARKER(0x80023C00, "GTOS.EXE");
    if (competitor < 4)
        return 1;
    if (competitor >= 12)
        return 0;
    const uint8 *medals = arcade_status.profile.options.medals[competitor - 4];
    return medals[0] && medals[1] && medals[2];
}

uint32 arcade_bonus_unlock_count_get(void)
{
    uint32 index, total = 0;
    FUNCTION_MARKER(0x80023C54, "GTOS.EXE");
    for (index = 0; index < 4; ++index)
    {
        total += arcade_track_unlocked(index + 8);
    }
    return total;
}

ARCADE_OPTIONS arcade_options;

uint32 arcade_all_medals_level_two(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x80023C9C, "GTOS.EXE");
    for (row = 0; row < 8; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            if (arcade_status.profile.options.medals[row][column] < 2)
                return 0;
        }
    }
    return 1;
}

uint32 arcade_all_medals_level_four(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x80023CF0, "GTOS.EXE");
    for (row = 0; row < 8; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            if (arcade_status.profile.options.medals[row][column] < 4)
                return 0;
        }
    }
    return 1;
}

sint32 arcade_bonus_open(void)
{
    FUNCTION_MARKER(0x80023B5C, "GTOS.EXE");
    arcade_options.bonus = -1;
    arcade_options.bonus_count = 0;
    if (arcade_all_medals_level_two() == 1)
    {
        arcade_options.bonus = 0;
        arcade_options.bonus_count = 1;
    }
    if (arcade_all_medals_level_four() == 1)
    {
        arcade_options.bonus = 1;
        arcade_options.bonus_count = 2;
    }
    return 0;
}

sint32 arcade_bonus_close(void)
{
    FUNCTION_MARKER(0x80023BE0, "GTOS.EXE");
    arcade_mode_music_start();
    return -1;
}

uint32 arcade_bonus_event_draw(uint8 *ordering, uint32 x, uint32 y, sint32 intensity, sint32 competitor)
{
    sint16 corners[4];
    uint32 row, color;
    sint32 bit;
    FUNCTION_MARKER(0x8002341C, "GTOS.EXE");
    corners[0] = (sint16)x;
    corners[1] = (sint16)y;
    corners[2] = (sint16)(x + 63);
    corners[3] = (sint16)(y + 47);
    if (!arcade_track_unlocked(competitor))
    {
        arcade_sprite_draw(&arcade_icons.frames[1], ordering, x + 20, y + 8, intensity >> 1);
        color = ((uint32)(intensity >> 2) & 255) << 16;
    }
    else
    {
        const uint8 *flags = arcade_status.profile.options.medals[competitor];
        for (row = 0; row < 3; ++row)
        {
            for (bit = 2; bit >= 0; --bit)
            {
                if (flags[row] >> bit & 1)
                    arcade_sprite_draw(&arcade_icons.medals[bit], ordering, x + 8 + 16 * row, y + 4, intensity >> 1);
            }
        }
        arcade_sprite_draw(&arcade_icons.frames[0], ordering, x + 8, y + 6, intensity >> 1);
        arcade_sprite_draw(&arcade_icons.events[competitor], ordering, x + 4, y + 20, intensity >> 1);
        color = ((uint32)intensity & 255) << 16;
    }
    return arcade_outline_draw(ordering, corners, color);
}

sint32 arcade_bonus_input(void)
{
    uint32 buttons;
    uint8 changed;
    sint32 result = 0;
    FUNCTION_MARKER(0x800235E8, "GTOS.EXE");
    arcade_mode_music_poll();
    if (!arcade_navigation.enabled)
        return 0;
    buttons = arcade_pads[0].pressed;
    buttons |= arcade_pads[0].repeated;
    if (arcade_options.bonus_count > 0)
    {
        if (buttons & 0x40)
        {
            arcade_ui_effect_play(0);
            changed = arcade_options.bonus + 1;
            arcade_options.bonus = changed;
            if ((sint8)changed >= arcade_options.bonus_count)
                arcade_options.bonus = 0;
        }
        if (buttons & 0x10)
        {
            arcade_ui_effect_play(0);
            changed = arcade_options.bonus - 1;
            arcade_options.bonus = changed;
            if ((sint8)changed < 0)
                arcade_options.bonus = arcade_options.bonus_count - 1;
        }
        buttons = arcade_pads[0].pressed;
        if (buttons & 0x6000)
        {
            if (arcade_options.bonus == 1)
            {
                arcade_ui_effect_play(4);
                arcade_menu_push(&arcade_pages.manufacturer);
                arcade_palette_select(6);
                return 3;
            }
            if (!arcade_options.bonus)
            {
                arcade_ui_effect_play(4);
                arcade_selection.command = 2;
                arcade_menu_push(&arcade_pages.exit_delay);
                result = 3;
            }
        }
    }
    if (buttons & 0x9000)
    {
        arcade_ui_effect_play(2);
        result = 1;
    }
    return result;
}

sint32 arcade_bonus_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity)
{
    sint16 corners[4];
    uint32 index;
    uint32 color;
    sint32 width;
    const MENU_SPRITE *sprite;
    const char *text;
    sint32 completed, level, text_x;
    FUNCTION_MARKER(0x80023784, "GTOS.EXE");
    sprite = &arcade_icons.headings[arcade_status.language];
    arcade_sprite_draw(sprite, ordering, x + 96, y + 49, intensity >> 1);
    for (index = 0; index < 8; ++index)
    {
        arcade_bonus_event_draw(ordering, x + 72 * (index & 3) + 20, y + (index < 4 ? 62 : 112), intensity, index);
    }
    arcade_font_select(2);
    arcade_text_flags_set(0);
    completed = arcade_bonus_unlock_count_get();
    level = intensity;
    if (!completed)
    {
        arcade_text_color_set(menu_gray(intensity >> 2));
        width = font_string_width_measure(2, arcade_strings.unknown) - (uint32)strlen(arcade_strings.unknown);
        text_x = x - (width >> 1) + 160;
        font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering + 4), text_x, y + 162, arcade_strings.unknown, 0, 0);
        level = intensity >> 1;
    }
    else if (completed > 0)
    {
        sprite = &arcade_icons.rewards[0];
        for (index = 0; (sint32)index < completed; ++index)
        {
            arcade_sprite_draw(sprite, ordering + 4, x + 72 * (index & 3) + 24, y + 159, intensity >> 1);
            ++sprite;
        }
    }
    corners[0] = (sint16)(x + 20);
    corners[1] = (sint16)(y + 162);
    corners[2] = (sint16)(x + 299);
    corners[3] = (sint16)(y + 179);
    arcade_outline_draw(ordering, corners, ((uint32)level & 255) << 16);
    level = intensity;
    if (arcade_all_medals_level_two() == 1)
    {
        color = !arcade_options.bonus ? arcade_pulse_color_calculate(intensity >> 1) : menu_gray(intensity >> 1);
        text = arcade_strings.ending;
    }
    else
    {
        color = menu_gray(intensity >> 2);
        text = arcade_strings.unknown;
        level = intensity >> 1;
    }
    arcade_text_color_set(color);
    width = font_string_width_measure(2, text) - (uint32)strlen(text);
    text_x = x - (width >> 1) + 160;
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering + 4), text_x, y + 182, text, 0, 0);
    corners[0] = (sint16)(x + 20);
    corners[1] = (sint16)(y + 182);
    corners[2] = (sint16)(x + 299);
    corners[3] = (sint16)(y + 199);
    color = arcade_palette_color_get(14, level >> 1);
    arcade_outline_draw(ordering, corners, color);
    level = intensity;
    if (arcade_all_medals_level_four() == 1)
    {
        color = arcade_options.bonus == 1 ? arcade_pulse_color_calculate(intensity >> 1) : menu_gray(intensity >> 1);
        text = arcade_strings.hi_res;
    }
    else
    {
        color = menu_gray(intensity >> 2);
        text = arcade_strings.unknown;
        level = intensity >> 1;
    }
    arcade_text_color_set(color);
    width = font_string_width_measure(2, text) - (uint32)strlen(text);
    text_x = x - (width >> 1) + 160;
    font_render(&arcade_text, &arcade_frame.cursor, arcade_text_page(ordering + 4), text_x, y + 202, text, 0, 0);
    corners[0] = (sint16)(x + 20);
    corners[1] = (sint16)(y + 202);
    corners[2] = (sint16)(x + 299);
    corners[3] = (sint16)(y + 219);
    color = arcade_palette_color_get(4, level >> 1);
    arcade_outline_draw(ordering, corners, color);
    return 0;
}
