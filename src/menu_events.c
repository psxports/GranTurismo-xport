#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "car_catalog.h"
#include "game_state.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "menu_sound.h"
#include "menu_versus.h"
#include "game_runtime.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 special_model_action(const char *action)
{
    static const char *const actions[] = {"TOYOTA-SPECIAL.HTM", "NISSAN-SPECIAL.HTM", "HONDA-SPECIAL.HTM", "SUBARU-SPECIAL.HTM", "MAZDA-SPECIAL.HTM", "MITSUBISHI-SPECIAL.HTM"};
    static const char *const models[] = {"tsplr", "nl33r", "hnslr", "sipxr", "afn7r", "mgtlr"};
    uint32 index, id;
    FUNCTION_MARKER(0x80020E58, "GTMENU.EXE");
    for (index = 0; index < 6; ++index)
    {
        if (!menu_compare_folded(action ? action : "", actions[index]))
        {
            if (menu_car_lookup(models[index]) < 0)
                sound_effect(6);
            else
            {
                sound_effect(5);
                id = model_index_find_by_name(models[index]);
                model_info_open_id(id, menu_page.category);
            }
            return 1;
        }
    }
    return 0;
}

uint32 model_code_action(const char *action)
{
    FUNCTION_MARKER(0x80020F24, "GTMENU.EXE");
    if (action[0] != 'C' || action[1] != 'C')
        return 0;
    char name[6];
    if (strlen(action + 2) != 5)
    {
        sound_effect(6);
        return 1;
    }
    for (uint32 i = 0; i < 5; ++i)
    {
        name[i] = action[i + 2] | 0x20;
    }
    name[5] = 0;
    if (menu_car_lookup(name) < 0)
        sound_effect(6);
    else
    {
        sound_effect(5);
        uint32 id = model_index_find_by_name(name);
        model_info_open_id(id, menu_page.category);
    }
    return 1;
}

uint32 progress_three_complete(void)
{
    FUNCTION_MARKER(0x80020FD4, "GTMENU.EXE");
    if (progress_byte(0) != 1 || progress_byte(1) != 1)
        return 0;
    return progress_byte(2) == 1;
}

uint32 event_license_check(sint32 kind)
{
    uint32 prompt;
    FUNCTION_MARKER(0x80021038, "GTMENU.EXE");
    if (current_record_index() < 0)
        return 0;
    record_address(current_record_index());
    switch (kind)
    {
        case 0:
            if (license_grade(1))
                return 1;
            prompt = 5;
            break;
        case 1:
        case 2:
            if (license_grade(2))
                return 1;
            prompt = 6;
            break;
        case 3:
            if (!progress_three_complete())
                prompt = 16;
            else
            {
                if (license_grade(3))
                    return 1;
                prompt = 7;
            }
            break;
        default:
            return 0;
    }
    sound_effect(6);
    confirmation_open(prompt, 0, menu_page.category, 2);
    return 0;
}

uint32 special_event_check(uint32 kind)
{
    sint32 index;
    CAR_SETUP *record;
    uint32 prompt;
    FUNCTION_MARKER(0x80021188, "GTMENU.EXE");
    if (current_record_index() < 0)
        return 0;
    index = current_record_index();
    record = record_address(index);
    switch (kind)
    {
        case 0:
            if (!license_grade(2))
                prompt = 6;
            else
            {
                if (!record_has_parts(record) && !record_matches_filter(record, 2, 0))
                    return 1;
                prompt = 20;
            }
            break;
        case 1:
            if (!license_grade(3))
                prompt = 7;
            else
            {
                if (!record_matches_filter(record, 2, 0) && !record_matches_filter(record, 4, 0))
                    return 1;
                prompt = 25;
            }
            break;
        case 2:
            if (!license_grade(1))
                prompt = 5;
            else
            {
                if (record_matches_filter(record, 3, 0))
                    return 1;
                prompt = 24;
            }
            break;
        case 3:
            if (!license_grade(1))
                prompt = 5;
            else
            {
                if (record_matches_filter(record, 1, 1))
                    return 1;
                prompt = 21;
            }
            break;
        case 4:
            if (!license_grade(1))
                prompt = 5;
            else
            {
                if (record_matches_filter(record, 1, 0))
                    return 1;
                prompt = 22;
            }
            break;
        case 5:
            if (!license_grade(1))
                prompt = 5;
            else
            {
                if (record_matches_filter(record, 1, 2))
                    return 1;
                prompt = 23;
            }
            break;
        default:
            return 0;
    }
    sound_effect(6);
    confirmation_open(prompt, 0, menu_page.category, 2);
    return 0;
}

uint32 entry_unavailable_prompt(void)
{
    FUNCTION_MARKER(0x80021484, "GTMENU.EXE");
    sound_effect(6);
    return confirmation_open(4, 0, menu_page.category, 2);
}

uint32 championship_entry_check(uint32 kind)
{
    sint32 index;
    CAR_SETUP *record;
    uint32 prompt;
    FUNCTION_MARKER(0x800214BC, "GTMENU.EXE");
    if (current_record_index() < 0)
        return 0;
    index = current_record_index();
    record = record_address(index);
    switch (kind)
    {
        case 3:
            if (license_grade(2))
                return 1;
            prompt = 6;
            break;
        case 4:
            if (!license_grade(2))
                prompt = 6;
            else
            {
                if (record_matches_filter(record, 0, 0) || record_matches_filter(record, 0, 1))
                    return 1;
                prompt = 17;
            }
            break;
        case 5:
            if (!license_grade(2))
                prompt = 6;
            else
            {
                if (record_matches_filter(record, 0, 0) || record_matches_filter(record, 0, 2))
                    return 1;
                prompt = 18;
            }
            break;
        case 6:
            if (!license_grade(2))
                prompt = 6;
            else
            {
                if (record_matches_filter(record, 0, 1) || record_matches_filter(record, 0, 2))
                    return 1;
                prompt = 19;
            }
            break;
        case 7:
        case 8:
            if (license_grade(3))
                return 1;
            prompt = 7;
            break;
        case 9:
            if (!license_grade(3))
                prompt = 7;
            else
            {
                if (!record_matches_filter(record, 2, 0) && !record_matches_filter(record, 4, 0))
                    return 1;
                prompt = 25;
            }
            break;
        default:
            return 1;
    }
    sound_effect(6);
    confirmation_open(prompt, 0, menu_page.category, 2);
    return 0;
}

sint32 menu_race_action(const char *action)
{
    static const char *const licenses[] = {"LICENSE_B1", "LICENSE_B2", "LICENSE_B3", "LICENSE_B4", "LICENSE_B5", "LICENSE_B6", "LICENSE_B7", "LICENSE_B8", "LICENSE_A1", "LICENSE_A2", "LICENSE_A3", "LICENSE_A4", "LICENSE_A5", "LICENSE_A6", "LICENSE_A7", "LICENSE_A8", "LICENSE_IA1", "LICENSE_IA2", "LICENSE_IA3", "LICENSE_IA4", "LICENSE_IA5", "LICENSE_IA6", "LICENSE_IA7", "LICENSE_IA8"};
    static const char *const events[] = {"CHAMP_CS", "CHAMP_CC", "CHAMP_CG", "CHAMP_CW"};
    static const char *const special[] = {"CHAMP_SN", "CHAMP_ST", "CHAMP_SL", "CHAMP_SFF", "CHAMP_SFR", "CHAMP_S4"};
    static const char *const championships[] = {"SPECIAL_400", "SPECIAL_1000", "SPECIAL_MAX", "SPECIAL_MEGA", "SPECIAL_JA", "SPECIAL_JB", "SPECIAL_BA", "SPECIAL_300K", "SPECIAL_11", "SPECIAL_112", "SPECIAL_HIFI", "SPECIAL_DS"};
    static const char *const tracks[] = {"COURSE1", "COURSE2", "COURSE3", "COURSE4", "COURSE5", "COURSE6", "COURSE7", "COURSE9", "COURSEA", "COURSEB", "COURSE1R", "COURSE2R", "COURSE3R", "COURSE4R", "COURSE5R", "COURSE6R", "COURSE7R", "COURSE9R", "COURSEAR", "COURSEBR", "COURSE8"};
    static const char *const trials[] = {"SPOT_HIGH", "SPOT_GRAND", "SPOT_AUTUM", "SPOT_TRIAL", "SPOT_DEEP"};
    static const char *const endurance[] = {"COURSEH1", "COURSEH2", "COURSEH3"};
    static const sint8 championship_types[] = {3, 3, 3, 1, 0, 0, 0, 1, 1, 1, 2, -1};
    uint32 group, index, failure, selection;
    sint32 current, category;
    FUNCTION_MARKER(0x80021778, "GTMENU.EXE");
    menu_pad_get(0);
    current = current_record_index();
    for (group = 0; group < 3; ++group)
    {
        for (index = 0; index < 8; ++index)
        {
            if (strcmp(action ? action : "", licenses[group * 8 + index]))
                continue;
            if (!group)
                failure = index == 7 && !license_tests_complete(1);
            else if (index == 7)
                failure = 2 * !license_tests_complete(group + 1);
            else
                failure = !license_entry_unlocked(group + 1);
            if (failure)
            {
                sound_effect(6);
                confirmation_open((!group || failure == 2 ? 8 : group + 4), 0, group + 9, 2);
                return -1;
            }
            sound_effect(5);
            race_request(4, group, 0, 0, index);
            progress_selection_set(group + 8);
            menu_page.exit_flags |= 0x80000002;
            return 1;
        }
    }
    for (index = 0; index < 4; ++index)
    {
        if (strcmp(action ? action : "", events[index]))
            continue;
        if (current < 0)
        {
            entry_unavailable_prompt();
            return -1;
        }
        if (!event_license_check(index))
            return -1;
        sound_effect(5);
        race_request(3, index, 0, 0, index);
        progress_selection_set(7);
        menu_page.exit_flags |= 0x80000002;
        return 1;
    }
    for (index = 0; index < 6; ++index)
    {
        if (strcmp(action ? action : "", special[index]))
            continue;
        if (current < 0)
        {
            entry_unavailable_prompt();
            return -1;
        }
        if (!special_event_check(index))
            return -1;
        sound_effect(5);
        race_request(3, index + 4, 0, 0, index);
        progress_selection_set(13);
        menu_page.exit_flags |= 0x80000002;
        return 1;
    }
    for (index = 0; index < 12; ++index)
    {
        if (strcmp(action ? action : "", championships[index]))
            continue;
        if (current < 0)
        {
            entry_unavailable_prompt();
            return -1;
        }
        if (!championship_entry_check(index))
            return -1;
        sound_effect(5);
        race_request(5, 0, 0, 0, index);
        category = championship_types[index];
        if (category == 2)
            selection = 18;
        else if (category == 1)
            selection = 17;
        else if (category == 3)
            selection = 16;
        else
            selection = 13;
        progress_selection_set(selection);
        menu_page.exit_flags |= 0x80000002;
        return 1;
    }
    for (index = 0; index < 21; ++index)
    {
        if (strcmp(action ? action : "", tracks[index]))
            continue;
        if (current < 0)
        {
            entry_unavailable_prompt();
            return -1;
        }
        sound_effect(5);
        race_request(1, 0, 0, 0, index);
        progress_selection_set(12);
        menu_page.exit_flags |= 0x80000002;
        return 1;
    }
    for (index = 0; index < 5; ++index)
    {
        if (strcmp(action ? action : "", trials[index]))
            continue;
        if (current < 0)
        {
            entry_unavailable_prompt();
            return -1;
        }
        sound_effect(5);
        race_request(3, index + 10, 0, 0, 0);
        progress_selection_set(14);
        menu_page.exit_flags |= 0x80000002;
        return 1;
    }
    for (index = 0; index < 3; ++index)
    {
        if (menu_compare_folded(action ? action : "", endurance[index]))
            continue;
        if (current < 0)
        {
            entry_unavailable_prompt();
            return -1;
        }
        sound_effect(5);
        race_request(6, 0, 0, 0, index);
        progress_selection_set(13);
        menu_page.exit_flags |= 0x80000002;
        return 1;
    }
    return 0;
}

uint32 page_transition_prepare(const char *page)
{
    sint32 category;
    uint32 progress;
    FUNCTION_MARKER(0x80021ED8, "GTMENU.EXE");
    category = page_category_set(page);
    hifi_filter_set(1);
    if ((uint32)category - 165 < 490)
    {
        available_parts_initialize();
        current_car_preview_initialize();
        return category;
    }
    switch (category)
    {
        case 1:
            menu_page_music_select(1);
            break;
        case 2:
        case 3:
            menu_page_music_select(0);
            break;
        case 8:
        case 12:
        case 40:
            menu_page_music_select(3);
            break;
        case 19:
            progress = progress_byte(3);
            debug_integer("CHECK result GT_I_CUP = %d\n", progress);
            if (progress_byte(3) == 1)
                hifi_filter_set(0);
            break;
        case 49:
            menu_page_music_select(2);
            car_wash_begin();
            break;
        case 50:
            menu_page_music_select(11);
            break;
        case 54:
            menu_page_music_select(13);
            break;
        case 58:
            menu_page_music_select(9);
            break;
        case 62:
            menu_page_music_select(8);
            break;
        case 66:
            menu_page_music_select(10);
            break;
        case 70:
            menu_page_music_select(6);
            break;
        case 74:
            menu_page_music_select(4);
            break;
        case 78:
            menu_page_music_select(7);
            break;
        case 82:
            menu_page_music_select(5);
            break;
        case 86:
            menu_page_music_select(12);
            break;
        case 100:
        case 101:
        case 102:
        case 103:
        case 104:
        case 105:
        case 106:
        case 107:
        case 108:
        case 109:
            used_sell_begin(menu_page.category);
            break;
        case 656:
            music_stop();
            break;
    }
    return category;
}

uint32 save_payload_valid(const PROFILE_FILE *data)
{
    FUNCTION_MARKER(0x8001BC6C, "GTMENU.EXE");
    return data->checksum == data_checksum((const uint8 *)data, 27556);
}

uint32 loaded_payload_apply(const PROFILE_FILE *data)
{
    uint32 result;
    save_payload_import(data);
    sound_settings_apply();
    result = days_get();
    if (!result)
    {
        player_state_initialize();
        result = menu_status.menu_flags | 0x10C40037;
        menu_status.menu_flags = result;
    }
    return result;
}

uint32 loaded_game_apply(const PROFILE_FILE *data)
{
    FUNCTION_MARKER(0x80027958, "GTMENU.EXE");
    return loaded_payload_apply(data);
}

uint32 ui_default_activate(void)
{
    const char *action;
    uint32 category;
    sint32 race;
    FUNCTION_MARKER(0x8002219C, "GTMENU.EXE");
    action = menu_handlers.hovered;
    category = menu_page.kind;
    if (!action)
    {
        sound_effect(6);
        return 0;
    }
    race = menu_race_action(action);
    if (race)
        return ~(uint32)race >> 31;
    if (!strcmp(action ? action : "", "LIST_MODE1"))
    {
        if (ui_list_has_entries(0))
        {
            sound_effect(5);
            ui_selection_mode_set(2);
        }
        else
            sound_effect(6);
        return 0;
    }
    if (!strcmp(action ? action : "", "LIST_MODE2"))
    {
        if (record_count_get())
        {
            sound_effect(5);
            ui_selection_mode_set(2);
        }
        else
            sound_effect(6);
        return 0;
    }
    if (model_code_action(action) || special_model_action(action))
        return 0;
    if (!strcmp(action ? action : "", "BUY"))
    {
        parts_purchase_open();
        return 0;
    }
    if (!strcmp(action ? action : "", "CARINFO_COLOR_NEXT") && category == 25)
    {
        sound_effect(5);
        car_info_color_toggle();
        return 0;
    }
    if (!strcmp(action ? action : "", "VS"))
    {
        sound_effect(5);
        versus_enter();
        return 0;
    }
    if (!strcmp(action ? action : "", "LOAD"))
    {
        sound_effect(5);
        if (menu_save_execute(0) < 0)
            sound_effect(6);
        return 0;
    }
    if (!strcmp(action ? action : "", "SAVE"))
    {
        sound_effect(5);
        if (menu_save_execute(1) < 0)
            sound_effect(6);
        return 0;
    }
    if (!strcmp(action ? action : "", "TRADE.HTM"))
    {
        sound_effect(5);
        trade_open();
        return 0;
    }
    if (!strcmp(action ? action : "", "RACE_INFO"))
    {
        sound_effect(5);
        race_info_open(menu_page.category);
        return 0;
    }
    if (!menu_compare_folded(action ? action : "", "title.htm"))
    {
        sound_effect(5);
        progress_selection_set(4);
        music_stop();
        menu_page.exit_flags |= 0x80000001;
    }
    else
    {
        sound_effect(5);
        page_transition_prepare(action);
        menu_page_open(action);
    }
    debug_message("done    ");
    return 1;
}

uint32 page_timed_action(void)
{
    uint32 counter, previous;
    FUNCTION_MARKER(0x80026538, "GTMENU.EXE");
    if (menu_page.category != 655)
        return 0;
    counter = menu_page.timer + 1;
    menu_page.timer = (uint16)counter;
    if ((sint16)counter < 900)
        return 0;
    previous = menu_page.category;
    menu_page.category = 656;
    menu_page.previous = (uint16)previous;
    menu_page_open("GAMEMODE.htm");
    return 1;
}

void rectangle_pulse_reset(void)
{
    FUNCTION_MARKER(0x8001B7E4, "GTMENU.EXE");
    menu_preview.pulse = (MENU_PULSE){0};
}

void progress_badge_draw(uint8 *ordering, sint16 x, sint16 y, sint32 progress)
{
    char text[16];
    FUNCTION_MARKER(0x800224A8, "GTMENU.EXE");
    if (progress <= 0)
        return;
    if (progress <= 3)
    {
        logo_caption_draw(ordering, x, y, progress + 18);
        return;
    }
    snprintf(text, sizeof(text), "%d", progress);
    text_color_set(0x185880);
    text_font_set(1);
    menu_text_draw(ordering, x + 6, y + 5, text);
}

void progress_panel_draw(uint8 *ordering)
{
    uint32 page, counter;
    FUNCTION_MARKER(0x800225C8, "GTMENU.EXE");
    page = menu_page.category;
    if (menu_cursor.progress_age >= 60)
        menu_cursor.progress_age = 0;
    counter = (uint16)menu_cursor.progress_age + 1;
    menu_cursor.progress_age = (sint16)counter;
    if (page == 18)
    {
        if ((sint16)counter < 30)
        {
            if (license_grade(1))
            {
                logo_caption_draw(ordering, 183, 142, 23);
                logo_caption_draw(ordering, 317, 142, 23);
                logo_caption_draw(ordering, 452, 142, 23);
                logo_caption_draw(ordering, 587, 142, 23);
            }
            if (license_grade(2))
            {
                logo_caption_draw(ordering, 240, 300, 23);
                logo_caption_draw(ordering, 370, 300, 23);
                logo_caption_draw(ordering, 505, 300, 23);
            }
        }
        progress_badge_draw(ordering, 127, 104, progress_byte(7));
        progress_badge_draw(ordering, 260, 104, progress_byte(8));
        progress_badge_draw(ordering, 395, 104, progress_byte(9));
        progress_badge_draw(ordering, 529, 104, progress_byte(6));
        progress_badge_draw(ordering, 193, 262, progress_byte(16));
        progress_badge_draw(ordering, 328, 262, progress_byte(17));
        progress_badge_draw(ordering, 461, 262, progress_byte(18));
    }
    else if (page == 19)
    {
        if (menu_cursor.progress_age < 30)
        {
            if (license_grade(2))
                logo_caption_draw(ordering, 218, 138, 23);
            if (license_grade(3))
            {
                logo_caption_draw(ordering, 374, 138, 23);
                logo_caption_draw(ordering, 530, 138, 23);
            }
            if (license_grade(2))
                logo_caption_draw(ordering, 220, 293, 23);
            if (license_grade(3))
            {
                logo_caption_draw(ordering, 376, 293, 23);
                logo_caption_draw(ordering, 532, 293, 23);
            }
        }
        progress_badge_draw(ordering, 162, 96, progress_byte(15));
        progress_badge_draw(ordering, 319, 96, progress_byte(19));
        progress_badge_draw(ordering, 473, 96, progress_byte(20));
        progress_badge_draw(ordering, 162, 252, progress_byte(4));
        progress_badge_draw(ordering, 318, 252, progress_byte(5));
        progress_badge_draw(ordering, 474, 252, progress_byte(21));
    }
    else if (page == 13)
    {
        if (menu_cursor.progress_age < 30)
        {
            if (license_grade(1))
                logo_caption_draw(ordering, 402, 111, 23);
            if (license_grade(2))
                logo_caption_draw(ordering, 563, 111, 23);
            if (license_grade(2))
                logo_caption_draw(ordering, 402, 281, 23);
            if (license_grade(3))
                logo_caption_draw(ordering, 563, 281, 23);
        }
        progress_badge_draw(ordering, 350, 63, progress_byte(0));
        progress_badge_draw(ordering, 508, 63, progress_byte(1));
        progress_badge_draw(ordering, 349, 237, progress_byte(2));
        progress_badge_draw(ordering, 508, 237, progress_byte(3));
    }
}

void page_cursor_draw(uint8 *ordering)
{
    char time[16];
    uint32 group = 0, count = 0, complete = 0;
    const uint8 *results = NULL;
    uint32 index, entry, total = 0;
    sint32 grade, rank, y = 58;
    FUNCTION_MARKER(0x80022C40, "GTMENU.EXE");
    if ((uint32)menu_page.category == 9 || (uint32)menu_page.category == 10 || (uint32)menu_page.category == 11)
    {
        group = menu_page.category - 9;
        complete = license_grade(group + 1);
        results = license_results(group + 1);
        count = 8;
    }
    for (index = 0; index < count; ++index)
    {
        grade = (sint8)results[index];
        rank = 3 - grade;
        if (grade)
        {
            logo_caption_draw(ordering, 138, y, rank + 19);
            if ((uint32)rank >= 8)
                game_failure("invalid license rank", rank);
            entry = menu_status.profile.results.license[group][index][rank].time;
            time_format(time, entry);
            total += entry;
        }
        else
            time_format(time, 0);
        text_color_set(0x808080);
        text_font_set(0);
        menu_text_draw(ordering, 500, y + 6, time);
        if (results[index])
            logo_caption_draw(ordering, 138, y, rank + 19);
        y += 38;
    }
    if (count)
    {
        text_color_set(0x808080);
        text_font_set(0);
        time_format(time, complete ? total : 0);
        menu_text_draw(ordering, 500, y + 6, time);
    }
    if (menu_page.category != 663)
    {
        if ((uint32)menu_page.kind == 54)
            logo_caption_draw(ordering, 110, 412, 0);
        else if ((uint32)menu_page.kind == 55)
            logo_caption_draw(ordering, 110, 412, 1);
        else if ((uint32)menu_page.kind == 56)
            logo_caption_draw(ordering, 110, 412, 2);
    }
    progress_panel_draw(ordering);
}

uint32 time_format(char *destination, uint32 milliseconds)
{
    FUNCTION_MARKER(0x800347D0, "GTMENU.EXE");
    return time_string_format(destination, milliseconds);
}

uint32 render_reset(void)
{
    PSX_RECT area = {0, 0, 640, 480};
    FUNCTION_MARKER(0x800231AC, "GTMENU.EXE");
    SetDispMask(0);
    render_mode_set(14);
    menu_frame.canvases[1].dfe = 0;
    menu_frame.canvases[0].dfe = 0;
    renderer_reset();
    DrawSync(0);
    ClearImage(&area, 0, 0, 0);
    DrawSync(0);
    render_lists_initialize(menu_defaults.ordering_count, menu_defaults.primitive_count);
    text_surface_reset();
    fonts_initialize(14);
    rectangle_pulse_reset();
    return 0;
}

uint32 text_surface_reset(void)
{
    FUNCTION_MARKER(0x8001BCA4, "GTMENU.EXE");
    return text_surface_initialize(&menu_defaults.text_area, &menu_defaults.text_clut);
}

uint32 text_surface_initialize(const PSX_RECT *rectangle, PSX_RECT *clut)
{
    FUNCTION_MARKER(0x80023828, "GTMENU.EXE");
    uint32 palette[8] = {0x08420000, 0x1CE714A5, 0x2D6B2529, 0x3DEF35AD, 0x4E734631, 0x5EF756B5, 0x6F7B6739, 0x7FFF77BD};
    TEXT_SURFACE *state = text_surface_address_get();
    text_surface_state_clear(state);
    state->page = (uint16)(clut->x >> 4 | (uint32)(uint16)clut->y << 6);
    text_surface_bind(state, rectangle);
    LoadImagePSX(clut, palette);
    return DrawSync(0);
}
