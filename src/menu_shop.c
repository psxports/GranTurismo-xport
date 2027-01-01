#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "car_catalog.h"
#include "game_state.h"
#include "menu_catalog.h"
#include "menu_resources.h"
#include "menu_sound.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 credits_get(void)
{
    FUNCTION_MARKER(0x80012524, "GTMENU.EXE");
    return menu_status.profile.career.balance;
}

const uint8 *license_results(sint32 group)
{
    FUNCTION_MARKER(0x80012544, "GTMENU.EXE");
    return group >= 1 && group <= 3 ? menu_status.profile.career.medals[group - 1] : NULL;
}

uint32 license_grade(sint32 group)
{
    FUNCTION_MARKER(0x800125A4, "GTMENU.EXE");
    const uint8 *results = license_results(group);
    return results ? results[7] : 0;
}

uint32 license_tests_complete(sint32 group)
{
    FUNCTION_MARKER(0x8001260C, "GTMENU.EXE");
    const uint8 *results = license_results(group);
    if (!results)
        game_failure("invalid license group", group);
    for (uint32 index = 0; index < 7; ++index)
    {
        if (!results[index])
            return 0;
    }
    return 1;
}

uint32 license_entry_unlocked(sint32 entry)
{
    FUNCTION_MARKER(0x800126B4, "GTMENU.EXE");
    return entry < 2 || entry > 4 || license_grade(entry - 1) != 0;
}

uint32 progress_byte(uint32 index)
{
    FUNCTION_MARKER(0x80012718, "GTMENU.EXE");
    return menu_status.profile.results.places[index];
}

void progress_selection_set(uint16 selection)
{
    FUNCTION_MARKER(0x8001272C, "GTMENU.EXE");
    menu_status.menu_selection = selection;
}

sint32 save_record_ids_decode(PROFILE_FILE *data)
{
    FUNCTION_MARKER(0x8001274C, "GTMENU.EXE");
    sint32 count = (sint16)data->career.count;
    if (count <= 0)
        return count;
    if (count > 100)
        game_failure("garage import count", count);
    for (sint32 index = 0; index < count; ++index)
    {
        --data->career.cars[index].equipment[0];
    }
    return count * 2;
}

sint32 save_payload_import(const PROFILE_FILE *data)
{
    FUNCTION_MARKER(0x800127A0, "GTMENU.EXE");
    menu_status.profile = *data;
    return save_record_ids_decode(&menu_status.profile);
}

uint32 save_payload_export(PROFILE_FILE *data)
{
    FUNCTION_MARKER(0x800127DC, "GTMENU.EXE");
    *data = menu_status.profile;
    sint32 count = (sint16)data->career.count;
    if (count > 100)
        game_failure("garage export count", count);
    for (sint32 index = 0; index < count; ++index)
    {
        ++data->career.cars[index].equipment[0];
    }
    data->checksum = data_checksum((const uint8 *)data, 27556);
    return data->checksum;
}

static const CAR_INFO *menu_database;

const CAR_INFO *resource_archive(void)
{
    FUNCTION_MARKER(0x80012A28, "GTMENU.EXE");
    if (!menu_database)
        game_failure("menu car database unavailable", 0);
    return menu_database;
}

void resource_archives_clear(void)
{
    FUNCTION_MARKER(0x80012898, "GTMENU.EXE");
    menu_database = NULL;
}

const CAR_INFO *resource_archive_load(void)
{
    FUNCTION_MARKER(0x800129AC, "GTMENU.EXE");
    menu_database = menu_car_archive_load();
    return menu_database;
}

void resource_archive_release(void)
{
    FUNCTION_MARKER(0x800129DC, "GTMENU.EXE");
    menu_database = NULL;
}

uint32 model_index_find_by_name(const char *name)
{
    FUNCTION_MARKER(0x80012A58, "GTMENU.EXE");
    const PART_SECTION *models = resource_group(13);
    for (uint32 i = 0; i < models->count; ++i)
    {
        if (!strcmp((const char *)part_record(models, i + 1), name))
            return i;
    }
    return 0;
}

const uint8 *model_from_record_id(uint32 id)
{
    FUNCTION_MARKER(0x80012B18, "GTMENU.EXE");
    return part_record(resource_group(13), (id & 0xFFF) + 1);
}

uint32 record_has_parts(const CAR_SETUP *record)
{
    FUNCTION_MARKER(0x80012B68, "GTMENU.EXE");
    return record->equipment[17] || record->equipment[2] || record->equipment[3] || record->equipment[4] || record->equipment[5] || record->equipment[7] || record->equipment[8] || record->equipment[9] || record->equipment[10] || record->equipment[11] || record->equipment[12] || record->equipment[13] || record->equipment[14] || record->equipment[15] || record->equipment[16] || record->equipment[22] || record->equipment[18] || record->equipment[19] || record->equipment[20] || record->equipment[21];
}

uint32 record_matches_filter(const CAR_SETUP *record, uint32 kind, sint32 value)
{
    FUNCTION_MARKER(0x80012CAC, "GTMENU.EXE");
    static const char codes[][6] = {"tstln", "tlevn", "ttrnn", "tstlr", "tlevr", "ttrnr", "tlvon", "ttron", "tlvor", "ttror", "mftrn", "mfton", "mftgn", "mftxn", "mftnn", "mftrr", "mftor", "mftgr", "mftxr", "mftnr", "mmgrn", "mmgon", "mmgrr", "mmgor", "hinsn", "hinrn", "hcfnn", "hcvnn", "hcvrn", "hdeln", "hdern", "hdegn", "hdesn", "hcvon", "hcfon", "hcrxn", "hinsr", "hinrr", "hcfnr", "hcvnr", "hcvrr", "hdelr", "hderr", "hdegr", "hdesr", "hcvor", "hcfor", "hcrxr", "av16n", "as16n", "av16r", "as16r", "amivn", "amisn", "amivr", "amisr", "an16n", "aminn", "an16r", "aminr", "a-emn", "a-emr", "ademn", "adgln", "adlxn", "ademr", "adglr", "adlxr"};
    const uint8 *model = model_from_record_id(record->equipment[0]);
    uint32 make = model[0];
    switch (kind)
    {
        case 0:
            if (value == 0)
            {
                return make == 't' || make == 'n' || make == 'a' || make == 'm' || make == 's' || make == 'h';
            }
            if (value == 1)
                return make - 'c' < 2;
            if (value == 2)
                return make == 'l' || make == 'v';
            return 0;
        case 1:
            return value == model[138];
        case 2:
            return model[417] != 0;
        case 3:
            for (uint32 i = 0; i < sizeof(codes) / sizeof(codes[0]); ++i)
            {
                if (!strcmp((const char *)model, codes[i]))
                    return 1;
            }
            return 0;
        case 4:
            return record->equipment[17] != 0;
        default:
            return 0;
    }
}

static uint32 installed_part_price(const CAR_SETUP *record, uint32 field, uint32 group, uint32 stride, uint32 price_offset)
{
    uint32 id = record->equipment[field / 2];
    if (!id)
        return 0;
    const PART_SECTION *section = resource_group(group);
    if (section->stride != stride || stride + price_offset < 24 || price_offset > 20)
        game_failure("installed part price", group);
    uint32 price;
    memcpy(&price, part_record(section, id) + (stride + price_offset - 24), 4);
    return price;
}

uint32 installed_parts_value(const CAR_SETUP *record)
{
    uint32 total = 0;
    FUNCTION_MARKER(0x80012F78, "GTMENU.EXE");
    total += installed_part_price(record, 34, 30, 32, 8);
    total += installed_part_price(record, 4, 15, 32, 12);
    total += installed_part_price(record, 6, 16, 24, 8);
    total += installed_part_price(record, 8, 17, 28, 12);
    total += installed_part_price(record, 10, 18, 24, 12);
    total += installed_part_price(record, 14, 20, 32, 12);
    total += installed_part_price(record, 16, 21, 32, 12);
    total += installed_part_price(record, 18, 22, 20, 12);
    total += installed_part_price(record, 20, 23, 68, 12);
    total += installed_part_price(record, 22, 24, 32, 12);
    total += installed_part_price(record, 24, 25, 20, 8);
    total += installed_part_price(record, 26, 26, 36, 12);
    total += installed_part_price(record, 28, 27, 36, 8);
    total += installed_part_price(record, 30, 28, 32, 12);
    total += installed_part_price(record, 32, 29, 20, 12);
    total += installed_part_price(record, 44, 35, 56, 12);
    total += installed_part_price(record, 36, 31, 20, 12);
    total += installed_part_price(record, 38, 32, 20, 12);
    total += installed_part_price(record, 40, 33, 72, 12);
    total += installed_part_price(record, 42, 34, 20, 12);
    return total;
}

uint32 record_matches_make(const CAR_SETUP *record, sint32 make_index)
{
    sint32 make;
    FUNCTION_MARKER(0x80013954, "GTMENU.EXE");
    make = model_from_record_id(record->equipment[0])[0];
    switch (make)
    {
        case 't':
            return make_index == 1;
        case 'n':
            return make_index == 2;
        case 'a':
            return make_index == 3;
        case 'm':
            return make_index == 5;
        case 'h':
            return make_index == 6;
        case 's':
            return make_index == 4;
        case 'l':
            return make_index == 7;
        case 'd':
            return make_index == 10;
        case 'v':
            return make_index == 9;
        case 'c':
            return make_index == 8;
        default:
            return 0;
    }
}

uint32 catalog_price(sint32 index)
{
    FUNCTION_MARKER(0x8001406C, "GTMENU.EXE");
    if (index < 0 || index >= catalog_record_count_get())
        game_failure("trade price index", index);
    return trade_menu.profile.career.metadata[index];
}

uint32 catalog_choice_prepare(void)
{
    sint32 index;
    const CAR_SETUP *record;
    sint32 parts;
    uint32 price;
    FUNCTION_MARKER(0x80013AD4, "GTMENU.EXE");
    index = trade_menu.dialog.selection;
    record = catalog_record_address(index);
    trade_menu.selected = record;
    record_display_name_get(record, trade_menu.dialog.display_name, sizeof(trade_menu.dialog.display_name));
    parts = installed_parts_value(record);
    trade_menu.dialog.parts = parts;
    price = catalog_price(index);
    trade_menu.dialog.price = price;
    return price;
}

uint32 catalog_purchase_commit(void)
{
    sint32 count;
    uint64 wallet, cost;
    FUNCTION_MARKER(0x80013B68, "GTMENU.EXE");
    count = (sint16)menu_status.profile.career.count;
    if (count >= 100)
        return 7;
    wallet = (sint64)(sint32)credits_get() * 100;
    cost = (uint64)trade_menu.dialog.parts + trade_menu.dialog.price;
    if ((sint64)wallet < (sint64)cost)
        return 6;
    credits_set((uint32)menu_signed_divide64(wallet - cost, 100, 0x80013C18));
    if (!trade_menu.selected || count < 0)
        game_failure("trade selection", count);
    menu_status.profile.career.metadata[count] = trade_menu.dialog.price;
    menu_status.profile.career.cars[count] = *trade_menu.selected;
    catalog_parts_mark_owned(trade_menu.selected);
    menu_status.profile.career.count = (uint16)(menu_status.profile.career.count + 1);
    return 5;
}

uint8 *owned_parts_category(uint32 category, uint32 index)
{
    FUNCTION_MARKER(0x80031EAC, "GTMENU.EXE");
    static const uint16 offsets[] = {0, 21, 42, 63, 125, 146, 167, 188, 250, 312, 354, 416, 478, 540, 561, 578, 599, 661, 723, 785, 978};
    if (category < 15 || category > 35 || index >= car_info.sections[category].count)
        game_failure("part inventory index", index);
    uint32 offset = offsets[category - 15] + (index >> 3);
    if (offset >= sizeof(menu_status.profile.career.inventory))
        game_failure("part inventory extent", offset);
    return &menu_status.profile.career.inventory[offset];
}

static void mark_installed_part_owned(const CAR_SETUP *record, uint32 field, uint32 category)
{
    uint32 id = record->equipment[field / 2];
    if (!id)
        return;
    uint8 *flags = owned_parts_category(category, id - 1);
    *flags |= (uint8)(1u << (id - 1 & 7));
}

void catalog_parts_mark_owned(const CAR_SETUP *record)
{
    FUNCTION_MARKER(0x8001341C, "GTMENU.EXE");
    mark_installed_part_owned(record, 34, 30);
    mark_installed_part_owned(record, 4, 15);
    mark_installed_part_owned(record, 6, 16);
    mark_installed_part_owned(record, 10, 18);
    mark_installed_part_owned(record, 14, 20);
    mark_installed_part_owned(record, 16, 21);
    mark_installed_part_owned(record, 18, 22);
    mark_installed_part_owned(record, 20, 23);
    mark_installed_part_owned(record, 22, 24);
    mark_installed_part_owned(record, 24, 25);
    mark_installed_part_owned(record, 26, 26);
    mark_installed_part_owned(record, 28, 27);
    mark_installed_part_owned(record, 30, 28);
    mark_installed_part_owned(record, 32, 29);
    mark_installed_part_owned(record, 44, 35);
    mark_installed_part_owned(record, 36, 31);
    mark_installed_part_owned(record, 38, 32);
    mark_installed_part_owned(record, 40, 33);
    mark_installed_part_owned(record, 42, 34);
}

void parts_mark_owned(const CAR_SETUP *record)
{
    FUNCTION_MARKER(0x8001550C, "GTMENU.EXE");
    mark_installed_part_owned(record, 34, 30);
    mark_installed_part_owned(record, 4, 15);
    mark_installed_part_owned(record, 6, 16);
    mark_installed_part_owned(record, 8, 17);
    mark_installed_part_owned(record, 10, 18);
    mark_installed_part_owned(record, 14, 20);
    mark_installed_part_owned(record, 16, 21);
    mark_installed_part_owned(record, 18, 22);
    mark_installed_part_owned(record, 20, 23);
    mark_installed_part_owned(record, 22, 24);
    mark_installed_part_owned(record, 24, 25);
    mark_installed_part_owned(record, 26, 26);
    mark_installed_part_owned(record, 28, 27);
    mark_installed_part_owned(record, 30, 28);
    mark_installed_part_owned(record, 32, 29);
    mark_installed_part_owned(record, 44, 35);
    mark_installed_part_owned(record, 36, 31);
    mark_installed_part_owned(record, 38, 32);
    mark_installed_part_owned(record, 40, 33);
    mark_installed_part_owned(record, 42, 34);
}

uint32 catalog_caption_draw(uint8 *ordering)
{
    char decimal[32], grouped[32];
    uint32 result;
    MENU_BOX rectangle;
    sint32 x, y = 158;
    uint64 cost;
    sint64 amount;
    FUNCTION_MARKER(0x80013CB8, "GTMENU.EXE");
    cost = (uint64)trade_menu.dialog.parts + trade_menu.dialog.price;
    x = (sint32)(640u - menu_text_width_measure(0, trade_menu.dialog.display_name)) / 2;
    if (trade_menu.dialog.mode == 4)
        y = 172;
    text_color_set(0x7F7F7F);
    text_font_set(0);
    menu_text_draw(ordering, x, y, trade_menu.dialog.display_name);
    rectangle = (MENU_BOX){0, y, 638, y + 23};
    rectangle_draw(ordering, rectangle, 0);
    result = 4;
    if (trade_menu.dialog.mode == 4)
    {
        amount = menu_signed_divide64(cost, 100, 0x80013DCC);
        snprintf(decimal, sizeof(decimal), "%lld", (long long)amount);
        decimal_group(grouped, decimal);
        text_font_set(1);
        menu_text_draw(ordering, 320, 205, grouped);
        rectangle = (MENU_BOX){314, 195, 470, 231};
        result = rectangle_draw(ordering, rectangle, 0);
    }
    return result;
}

uint32 catalog_input(const MENU_EVENT *event)
{
    MENU_WIDGET *widget;
    uint32 result;
    sint32 direction, selection;
    FUNCTION_MARKER(0x80013E84, "GTMENU.EXE");
    widget = ui_active_list(0);
    if (event->kind != 24 && event->kind != 26)
        return 26;
    direction = -((event->buttons & 0x10) != 0);
    if (event->buttons & 0x40)
        direction = 1;
    if (direction)
    {
        selection = widget->selection;
        selection += direction;
        if (selection < 0 || selection >= ((sint32)widget->entries->count))
            return sound_effect(6);
        result = sound_effect(0);
        widget->selection = (sint16)selection;
        trade_menu.dialog.selection = selection;
        return result;
    }
    if (event->buttons & 0x9000)
    {
        sound_effect(3);
        return menu_back();
    }
    result = event->buttons & 0x6000;
    if (result)
    {
        sound_effect(5);
        catalog_choice_prepare();
        return menu_trade_page(4);
    }
    return result;
}

MENU_WIDGET *catalog_list_create(MENU_RECT rect)
{
    FUNCTION_MARKER(0x80013F9C, "GTMENU.EXE");
    MENU_WIDGET *widget = ui_list_create(rect, primary_list(), 2);
    ui_active_list_set(widget, 0);
    return widget;
}

void ui_active_list_set(MENU_WIDGET *node, uint32 secondary)
{
    FUNCTION_MARKER(0x8001A8FC, "GTMENU.EXE");
    if (secondary)
        menu_handlers.widgets[1] = node;
    else
        menu_handlers.widgets[0] = node;
}

MENU_WIDGET *ui_active_list(uint32 secondary)
{
    FUNCTION_MARKER(0x8001A920, "GTMENU.EXE");
    if (secondary)
        return menu_handlers.widgets[1];
    return menu_handlers.widgets[0];
}

uint32 rectangle_draw(uint8 *ordering, MENU_BOX rectangle, uint32 color)
{
    uint8 *packet;
    sint32 x0, y0, x1, y1;
    FUNCTION_MARKER(0x80031EC4, "GTMENU.EXE");
    x0 = rectangle.left;
    y0 = rectangle.top;
    x1 = rectangle.right;
    y1 = rectangle.bottom;
    if (y1 < y0)
        ++y0;
    else
        ++y1;
    packet = menu_frame.cursor;
    ((uint32 *)packet)[0] = 0x05000000;
    if (x1 < x0)
        ++x0;
    else
        ++x1;
    ((uint32 *)packet)[1] = color ^ 0x29000000;
    ((uint16 *)packet)[4] = (uint16)x0;
    ((uint16 *)packet)[5] = (uint16)y0;
    ((uint16 *)packet)[6] = (uint16)x1;
    ((uint16 *)packet)[7] = (uint16)y0;
    ((uint16 *)packet)[8] = (uint16)x0;
    ((uint16 *)packet)[9] = (uint16)y1;
    ((uint16 *)packet)[10] = (uint16)x1;
    ((uint16 *)packet)[11] = (uint16)y1;
    AddPrim(ordering, packet);
    menu_frame.cursor = packet + 24;
    return gpu_packet_link((uintptr)packet);
}

uint32 catalog_selection_draw(uint8 *ordering, uint32 selection)
{
    FUNCTION_MARKER(0x80014088, "GTMENU.EXE");
    rectangle_pulse(ordering, trade_menu.dialog.buttons[selection], &trade_menu.pulse);
    return rectangle_shade(ordering, trade_menu.dialog.buttons[selection ^ 1], 128);
}

uint32 catalog_buttons_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x800140F0, "GTMENU.EXE");
    rectangle_shade(ordering, trade_menu.dialog.buttons[0], 255);
    return rectangle_shade(ordering, trade_menu.dialog.buttons[1], 255);
}

uint32 catalog_footer_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x80014134, "GTMENU.EXE");
    text_centered(ordering, (MENU_BOX){0, 350, 640, 366}, 0x707070, shop.checking_card);
    return catalog_buttons_draw(ordering);
}

uint32 loading_banner_draw(uint8 *ordering)
{
    sint32 scroll, brightness, x;
    uint32 phase, index, color;
    FUNCTION_MARKER(0x80014190, "GTMENU.EXE");
    scroll = trade_menu.scroll + 1;
    if (scroll >= 160)
        scroll -= 160;
    phase = trade_menu.phase;
    trade_menu.scroll = scroll;
    phase += 8;
    brightness = (255 - (sint32)(phase & 0x1FF)) >> 1;
    trade_menu.phase = phase;
    if (brightness < 0)
        brightness = -brightness;
    menu_draw_area_set(ordering, 0, 0, 0x77E7F);
    text_font_set(1);
    color = (uint8)brightness;
    text_color_set(color | color << 8 | 0x800000);
    x = 72 - scroll;
    for (index = 0; index < 3; ++index)
    {
        menu_text_draw(ordering, x, 272, "LOADING");
        x += 160;
    }
    return menu_draw_area_set(ordering, 0, 0x36048, 0x5415D);
}

uint32 catalog_mode_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x800142A0, "GTMENU.EXE");
    text_color_set(0x808080);
    text_font_set(0);
    if ((uint32)trade_menu.dialog.mode >= 15)
        return 0;
    switch ((sint32)trade_menu.dialog.mode)
    {
        case 1:
            return catalog_footer_draw(ordering);
        case 2:
            return loading_banner_draw(ordering);
        case 4:
        case 5:
            catalog_caption_draw(ordering);
            break;
        case 3:
        case 7:
        case 8:
            /* These table entries return their loaded branch target */
            return 0x80014334;
        default:
            break;
    }
    return catalog_selection_draw(ordering, trade_menu.dialog.selection);
}

uint32 catalog_draw_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x80014344, "GTMENU.EXE");
    if (event->kind != 3)
        return 3;
    if (trade_menu.dialog.delay)
        trade_menu.dialog.delay -= 1;
    catalog_mode_draw(event->ordering);
    return scene_draw(event->ordering);
}

uint32 catalog_selection_move(uint32 delta)
{
    uint32 selection;
    FUNCTION_MARKER(0x80014658, "GTMENU.EXE");
    selection = trade_menu.dialog.selection + delta;
    if (selection >= 2)
        return sound_effect(6);
    sound_effect(0);
    trade_menu.dialog.selection = selection;
    trade_menu.pulse.intensity = 100;
    return 100;
}

uint32 rectangle_shade(uint8 *ordering, MENU_BOX rectangle, uint8 intensity)
{
    FUNCTION_MARKER(0x8001B810, "GTMENU.EXE");
    rectangle_draw(ordering, rectangle, intensity | (uint32)intensity << 8 | (uint32)intensity << 16 | 0x02000000);
    return texture_page_draw(ordering, 64);
}

uint32 rectangle_pulse(uint8 *ordering, MENU_BOX rectangle, MENU_PULSE *animation)
{
    FUNCTION_MARKER(0x8001B85C, "GTMENU.EXE");
    if (!animation)
        animation = &menu_preview.pulse;
    if (!animation->step)
        *animation = (MENU_PULSE){3, 100, -1};
    sint32 delta = animation->direction * animation->step;
    rectangle_shade(ordering, rectangle, animation->intensity);
    animation->intensity = (uint8)(animation->intensity + delta);
    if (animation->intensity >= 101)
    {
        animation->direction = -1;
        animation->intensity = 100;
    }
    if (animation->intensity < animation->step)
    {
        animation->direction = 1;
        animation->intensity = 0;
    }
    return 1;
}

uint32 text_centered(uint8 *ordering, MENU_BOX rectangle, uint32 color, const char *text)
{
    sint32 x0, y0, x1, y1, offset;
    FUNCTION_MARKER(0x800186DC, "GTMENU.EXE");
    x1 = rectangle.right;
    y1 = rectangle.bottom;
    x0 = rectangle.left;
    y0 = rectangle.top;
    text_font_set(0);
    text_color_set(color);
    offset = (sint32)((uint32)(x1 - x0) - (uint32)menu_text_width_measure(0, text)) >> 1;
    return menu_text_draw(ordering, x0 + (uint32)offset, (sint16)(y0 + ((y1 - y0 - 16) >> 1)), text);
}

uint32 input_dispatch(const MENU_EVENT *event, MENU_MOVE_CALLBACK move, MENU_ACTION_CALLBACK accept, MENU_ACTION_CALLBACK cancel)
{
    uint32 buttons;
    FUNCTION_MARKER(0x80014530, "GTMENU.EXE");
    if (event->kind != 24)
        return 24;
    if (event->buttons & 0x80)
        return move(0xFFFFFFFF);
    if (event->buttons & 0x20)
        return move(1);
    if (event->buttons & 0x9000)
    {
        sound_effect(3);
        return cancel();
    }
    buttons = event->buttons & 0x6000;
    if (buttons)
    {
        sound_effect(5);
        return accept();
    }
    return buttons;
}

uint32 input_acknowledge(const MENU_EVENT *event, MENU_ACTION_CALLBACK action)
{
    uint32 buttons;
    FUNCTION_MARKER(0x80014600, "GTMENU.EXE");
    if (event->kind != 24)
        return 24;
    buttons = event->buttons & 0xF000;
    if (buttons)
    {
        sound_effect(5);
        return action();
    }
    return buttons;
}

uint32 catalog_purchase_accept(void)
{
    uint32 state;
    FUNCTION_MARKER(0x80014744, "GTMENU.EXE");
    if (trade_menu.dialog.selection)
        state = 3;
    else
        state = catalog_purchase_commit();
    return menu_trade_page(state);
}

uint32 catalog_purchase_cancel(void)
{
    FUNCTION_MARKER(0x80014784, "GTMENU.EXE");
    return menu_trade_page(3);
}

uint32 catalog_return_accept(void)
{
    FUNCTION_MARKER(0x800147A4, "GTMENU.EXE");
    if (trade_menu.dialog.selection)
        return menu_back();
    return menu_trade_page(3);
}

uint32 catalog_message_input(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x800147E0, "GTMENU.EXE");
    return input_acknowledge(event, menu_back);
}

uint32 part_stage(sint16 index)
{
    FUNCTION_MARKER(0x80014B0C, "GTMENU.EXE");
    if (index < 0)
        return 0;
    return part_record(resource_group(25), index + 1)[1] + 1;
}
