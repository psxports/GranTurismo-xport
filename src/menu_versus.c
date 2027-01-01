#include <string.h>

#include "menu_versus.h"
#include "game_state.h"
#include "menu_catalog.h"
#include "menu_session.h"
#include "save.h"

void versus_confirm_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering)
{
    sint32 selected, phase;
    FUNCTION_MARKER(0x80018BC4, "GTMENU.EXE");
    if (column)
        return;
    selected = state->players[0].choice;
    phase = (sint16)state->pulse;
    two_choices_draw(selected, ordering, (MENU_BOX){257, 77, 353, 93}, (MENU_BOX){353, 77, 449, 93}, shop.start, shop.exit, phase);
}

void versus_transmission_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering, uint32 steady)
{
    sint32 selected;
    uint32 phase = 0;
    FUNCTION_MARKER(0x80018C18, "GTMENU.EXE");
    static const MENU_BOX automatic[] = {
        {273, 237, 353, 253},
        {273, 422, 353, 438},
    };
    static const MENU_BOX manual[] = {
        {353, 237, 433, 253},
        {353, 422, 433, 438},
    };
    selected = state->players[column].transmission;
    if (!steady)
        phase = (sint16)state->pulse;
    two_choices_draw(selected, ordering, automatic[column], manual[column], shop.automatic, shop.manual, phase);
}

void versus_cars_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering, MENU_BOX rectangle)
{
    char title[64];
    sint32 first, end, x, y, row;
    const CAR_SETUP *record;
    const char *text;
    FUNCTION_MARKER(0x80018C90, "GTMENU.EXE");
    first = state->players[column].first;
    end = state->players[column].profile.career.count;
    if (first + 9 < end)
        end = first + 9;
    text_color_set(0x808080);
    text_font_set(0);
    x = rectangle.left + 2;
    if (end <= first)
        return;
    for (row = 0; row < end - first; ++row)
    {
        y = rectangle.top + row * 16;
        record = &state->players[column].profile.career.cars[row + first];
        text = record_display_name_get(record, title, sizeof(title));
        menu_text_draw(ordering, x, y, text);
    }
}

uint32 versus_highlight_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering, MENU_BOX rectangle, sint32 phase)
{
    FUNCTION_MARKER(0x80018DE4, "GTMENU.EXE");
    sint32 y = rectangle.top + (state->players[column].selected - state->players[column].first) * 16;
    rectangle.top = (sint16)y;
    rectangle.bottom = (sint16)(y + 16);
    return rectangle_draw(ordering, rectangle, phase < 256 ? (uint32)phase & 255 : 255);
}

void versus_column_draw(VERSUS_MENU *state, uint32 column, uint8 *ordering)
{
    static const MENU_BOX columns[] = {
        {118, 93,  589, 237},
        {118, 278, 589, 422},
    };
    MENU_BOX rectangle;
    uint32 wave;
    const char *text;
    const char *const cards[] = {shop.card_one, shop.card_two};
    const char *const phases[] = {shop.complete, shop.incomplete, shop.select_gear, shop.selected, shop.wait, shop.select_course, shop.wait, shop.checking, shop.loading};
    sint32 y, kind;
    FUNCTION_MARKER(0x80018E5C, "GTMENU.EXE");
    rectangle = columns[column];
    y = rectangle.top;
    wave = triangle_wave(((sint16)state->pulse) * 8);
    kind = state->players[column].phase;
    switch (kind)
    {
        case 0:
            versus_cars_draw(state, column, ordering, rectangle);
            versus_highlight_draw(state, column, ordering, rectangle, wave);
            return;
        case 1:
            versus_cancel_retry(state, column, ordering, rectangle);
            return;
        case 5:
            versus_confirm_draw(state, column, ordering);
            /* continue through the steady choice and list paths */
        case 3:
            versus_transmission_draw(state, column, ordering, 1);
            break;
        case 2:
            versus_transmission_draw(state, column, ordering, 0);
            break;
        case 4:
        case 6:
        case 7:
        case 8:
            if ((uint32)state->player != column)
                wave = 128;
            text = cards[column];
            text_centered_at_y(ordering, rectangle, y + 16, (wave & 255) << 8 | 0x800000, text);
            text = phases[kind];
            text_centered_at_y(ordering, rectangle, y + 64, 0x808080, text);
            return;
        default:
            return;
    }
    versus_cars_draw(state, column, ordering, rectangle);
    versus_highlight_draw(state, column, ordering, rectangle, 256);
}

uint32 versus_panels_draw(VERSUS_MENU *state, uint8 *ordering)
{
    uint32 phase;
    FUNCTION_MARKER(0x80018FF8, "GTMENU.EXE");
    text_color_set(0x808080);
    text_font_set(0);
    versus_column_draw(state, 0, ordering);
    versus_column_draw(state, 1, ordering);
    phase = state->pulse + 1;
    state->pulse = phase;
    return phase;
}

uint32 menu_column_draw(VERSUS_MENU *state, const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x80019068, "GTMENU.EXE");
    if (event->kind != 3)
        return 3;
    if (state->countdown)
        state->countdown -= 1;
    versus_panels_draw(state, event->ordering);
    return scene_draw(event->ordering);
}

void menu_column_input(VERSUS_MENU *state, const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x80019808, "GTMENU.EXE");
    if (event->kind != 24 && event->kind != 26)
        return;
    if (state->countdown)
        return;
    menu_column_adjust(state, event, event->port);
}

void versus_select_track(void)
{
    const char *name;
    static const char *const courses[] = {"VS_C1", "VS_C2", "VS_C3", "VS_C4", "VS_C5", "VS_C6", "VS_C7", "VS_C8", "VS_C9", "VS_CA"};
    uint32 index;
    FUNCTION_MARKER(0x80019854, "GTMENU.EXE");
    name = menu_handlers.hovered;
    if (!name)
        return;
    for (index = 0; index < 10; ++index)
    {
        if (!menu_compare_folded(name, courses[index]))
            break;
    }
    versus_menu.course = (sint16)index;
}

void menu_choice_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x80019924, "GTMENU.EXE");
    if (event->kind == 3)
    {
        VERSUS_MENU *state = &versus_menu;
        if (state->countdown)
            state->countdown -= 1;
        {
            scene_draw(event->ordering);
            return;
        }
    }
    if (event->kind != 24)
        return;
    if (event->buttons & 0x9000)
    {
        sound_effect(3);
        {
            versus_cancel();
            return;
        }
    }
    if (!(event->buttons & 0x6000))
        return;
    sound_effect(5);
    versus_select_track();
    {
        versus_launch();
        return;
    }
}

uint32 versus_choose_track(void)
{
    uint32 previous;
    FUNCTION_MARKER(0x80019AC4, "GTMENU.EXE");
    menu_selection_set_active(0);
    secondary_input_enable(0);
    previous = menu_page.category;
    menu_handlers.active = menu_choice_event;
    menu_page.category = 662;
    menu_page.previous = (uint16)previous;
    menu_page_open("vs-course.htm");
    versus_menu.countdown = 4;
    return 4;
}

uint32 versus_launch(void)
{
    FUNCTION_MARKER(0x80019B34, "GTMENU.EXE");
    CAR_SETUP *cars[2];
    for (uint32 i = 0; i < 2; ++i)
    {
        VERSUS_PLAYER *player = &versus_menu.players[i];
        CAREER *career = &player->profile.career;
        if ((uint32)player->selected >= career->count || career->count > 100)
            game_failure("versus car selection", player->selected);
        cars[i] = &career->cars[player->selected];
        cars[i]->variant = (uint8)player->transmission;
    }
    race_request(2, 0, cars[0], cars[1], versus_menu.course);
    progress_selection_set(5);
    menu_page.exit_flags |= 0x80000002;
    return versus_close();
}

uint32 versus_cancel(void)
{
    MENU_EVENT_HANDLER callback;
    uint32 previous;
    FUNCTION_MARKER(0x80019C18, "GTMENU.EXE");
    versus_close();
    menu_selection_set_active(0);
    secondary_input_enable(0);
    callback = menu_handlers.catalog;
    previous = menu_page.category;
    menu_page.category = 12;
    menu_handlers.active = callback;
    menu_page.previous = (uint16)previous;
    return menu_page_open("GTF.HTM");
}

sint32 menu_compare_folded(const char *first, const char *second)
{
    uint32 left, right;
    sint32 signed_left, signed_right;
    FUNCTION_MARKER(0x80045754, "GTMENU.EXE");
    for (;;)
    {
        left = (uint8)*first++;
        right = (uint8)*second++;
        if (left - 97 < 26)
            left -= 32;
        if (right - 97 < 26)
            right -= 32;
        signed_left = (sint8)left;
        signed_right = (sint8)right;
        if (signed_left != signed_right)
            return signed_left - signed_right;
        if (!signed_left)
            return 0;
    }
}

void menu_column_adjust(VERSUS_MENU *state, const MENU_EVENT *event, uint32 column)
{
    VERSUS_PLAYER *field;
    uint32 buttons, event_kind;
    sint32 kind, choice, selected, first, direction;
    FUNCTION_MARKER(0x80019464, "GTMENU.EXE");
    if (column >= 2)
        game_failure("versus player", column);
    field = &state->players[column];
    kind = field->phase;
    choice = field->choice;
    event_kind = event->kind;
    switch (kind)
    {
        case 0:
            selected = field->selected;
            direction = 0;
            if (event->buttons & 0x10)
                direction = -1;
            else if (event->buttons & 0x40)
                direction = 1;
            if (direction)
            {
                selected += direction;
                first = field->first;
                if (selected < 0 || selected >= state->players[column].profile.career.count)
                {
                    sound_effect(6);
                    return;
                }
                sound_effect(0);
                field->selected = selected;
                if (selected < first)
                    first = selected;
                else if (selected >= first + 8)
                    first = selected - 8;
                field->first = first;
                return;
            }
            buttons = event->buttons;
            if (buttons & 0x9000)
            {
                sound_effect(3);
                field->phase = 4;
            }
            else if (buttons & 0x6000)
            {
                sound_effect(5);
                field->phase = 2;
            }
            return;
        case 1:
        case 5:
            if (kind == 5 && column)
                return;
            buttons = event->buttons;
            direction = (buttons & 0x80) ? -1 : 0;
            if (buttons & 0x20)
                direction = 1;
            choice += direction;
            if (direction)
            {
                if ((uint32)choice >= 2)
                {
                    sound_effect(6);
                    return;
                }
                sound_effect(0);
                field->choice = choice;
                return;
            }
            if (event_kind != 24)
                return;
            buttons = event->buttons;
            if (buttons & 0x9000)
            {
                sound_effect(3);
                field->phase = 4;
                return;
            }
            if (kind == 1)
                buttons = event->buttons;
            if (!(buttons & 0x6000))
                return;
            sound_effect(5);
            if (kind == 1)
            {
                field->phase = choice ? 4 : 6;
            }
            else if (field->choice)
            {
                sound_effect(3);
                field->phase = 4;
            }
            else
            {
                versus_choose_track();
            }
            return;
        case 2:
            buttons = event->buttons;
            choice = field->transmission;
            direction = (buttons & 0x80) ? -1 : 0;
            if (buttons & 0x20)
                direction = 1;
            choice += direction;
            if (direction)
            {
                if ((uint32)choice >= 2)
                {
                    sound_effect(6);
                    return;
                }
                sound_effect(0);
                field->transmission = choice;
                return;
            }
            if (event_kind != 24)
                return;
            if (event->buttons & 0x9000)
            {
                field->phase = 0;
            }
            else if (event->buttons & 0x6000)
            {
                sound_effect(5);
                field->phase = 3;
                field->choice = 0;
            }
            return;
        default:
            return;
    }
}

void menu_column_event(const MENU_EVENT *event)
{
    VERSUS_MENU *state = &versus_menu;
    FUNCTION_MARKER(0x800198D4, "GTMENU.EXE");
    if (!state->active)
        game_failure("inactive versus menu", event->kind);
    menu_column_input(state, event);
    versus_update(state);
    {
        menu_column_draw(state, event);
        return;
    }
}

uint32 versus_load(VERSUS_MENU *state)
{
    sint32 player, phase, error, bytes;
    uint32 result;
    VERSUS_PLAYER *slot;
    PROFILE_FILE *payload;
    FUNCTION_MARKER(0x800190C8, "GTMENU.EXE");
    player = state->player;
    if ((uint32)player >= 2)
        game_failure("versus load player", player);
    slot = &state->players[player];
    payload = &slot->profile;
    phase = slot->phase;
    error = slot->error;
    if (phase == 6)
    {
        slot->choice = 0;
        slot->first = 0;
        slot->selected = 0;
        phase = 7;
        error = 0;
    }
    else if (phase == 7)
    {
        bytes = save_section_load(SAVE_CAREER, payload, sizeof(*payload));
        if (bytes == 27560)
        {
            phase = 8;
            error = 0;
        }
        else
        {
            phase = 1;
            error = bytes == 0 ? 4 : 6;
        }
    }
    else if (phase == 8)
    {
        if (save_payload_valid(payload) && payload->career.count <= 100)
        {
            save_record_ids_decode(payload);
            phase = 0;
            if (!payload->career.count)
            {
                phase = 1;
                error = 7;
            }
        }
        else
        {
            phase = 1;
            error = 5;
        }
    }
    slot->phase = phase;
    slot->error = error;
    result = 0;
    if (phase < 4)
    {
        result = player ^ 1;
        if (phase >= 0)
            state->player = result;
    }
    return result;
}

void versus_update(VERSUS_MENU *state)
{
    uint32 exit_requested = 0;
    FUNCTION_MARKER(0x80019330, "GTMENU.EXE");
    /* the native load finishes synchronously without BIOS card event polling */
    versus_load(state);
    if (state->players[0].phase == 4)
        exit_requested = 1;
    else if (state->players[0].phase < 0 || state->players[0].phase > 5)
        return;
    if (state->players[1].phase == 4)
        exit_requested = 1;
    else if (state->players[1].phase < 0 || state->players[1].phase > 5)
        return;
    if (exit_requested)
        versus_cancel();
    if (state->players[0].phase == 3 && state->players[1].phase == 3)
    {
        state->players[0].phase = 5;
        state->players[1].phase = 5;
        state->players[0].choice = 0;
    }
}

VERSUS_MENU versus_menu;

uint32 versus_open(void)
{
    FUNCTION_MARKER(0x800199EC, "GTMENU.EXE");
    memset(&versus_menu, 0, sizeof(versus_menu));
    versus_menu.active = 1;
    versus_menu.players[0].phase = 6;
    versus_menu.players[1].phase = 6;
    menu_page.previous = menu_page.category;
    menu_page.category = 46;
    menu_page_open("VS.HTM");
    return 1;
}

uint32 versus_close(void)
{
    FUNCTION_MARKER(0x80019A7C, "GTMENU.EXE");
    versus_menu.active = 0;
    return 0;
}

/* GTMENU.EXE 80019C84 */
uint32 versus_enter(void)
{
    FUNCTION_MARKER(0x80019C84, "GTMENU.EXE");
    secondary_input_enable(1);
    menu_handlers.catalog = menu_handlers.active;
    menu_selection_set_active(1);
    menu_handlers.active = menu_column_event;
    return versus_open();
}
