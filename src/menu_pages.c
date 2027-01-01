#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_state.h"
#include "menu_frames.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 scene_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x8001B93C, "GTMENU.EXE");
    menu_layout.x = menu_layout.left;
    menu_layout.y = menu_layout.top;
    menu_targets_prepare();
    return fullscreen_clip(ordering);
}

uint32 fullscreen_present(void)
{
    FUNCTION_MARKER(0x8001B984, "GTMENU.EXE");
    fullscreen_clip(menu_ordering_get());
    menu_frame_send(0);
    return display_buffers_clear(0);
}

uint32 fullscreen_clip(uint8 *ordering)
{
    FUNCTION_MARKER(0x8001B9BC, "GTMENU.EXE");
    return clip_rectangle(ordering, (MENU_RECT){0, 0, 640, 480});
}

uint32 clip_rectangle(uint8 *ordering, MENU_RECT rect)
{
    uint8 *first, *second;
    uint32 command, result;
    uint32 y;
    FUNCTION_MARKER(0x80024854, "GTMENU.EXE");
    first = menu_frame.cursor;
    menu_frame.cursor = first + 8;
    AddPrim(ordering, first);
    first[3] = (uint8)1;
    ((uint32 *)first)[1] = 0xE3000000;
    second = menu_frame.cursor;
    command = 0xE3000000 | ((sint16)rect.x) & 0x3FF;
    ((uint32 *)first)[1] = command;
    y = (sint16)rect.y;
    menu_frame.cursor = second + 8;
    command |= (y & 0x3FF) << 10;
    ((uint32 *)first)[1] = command;
    AddPrim(ordering, second);
    second[3] = (uint8)1;
    ((uint32 *)second)[1] = 0xE4000000;
    command = 0xE4000000 | ((sint16)rect.x) + ((sint16)rect.width) - 1 & 0x3FF;
    ((uint32 *)second)[1] = command;
    result = ((uint32)(((sint16)rect.y) + ((sint16)rect.height) - 1) & 0x3FF) << 10;
    ((uint32 *)second)[1] = command & 0xFFF003FF | result;
    return result;
}

uint32 texture_page_draw(uint8 *ordering, uint32 mode)
{
    uint8 *packet;
    FUNCTION_MARKER(0x80032798, "GTMENU.EXE");
    packet = menu_frame.cursor;
    mode &= 0xFFFF;
    ((uint32 *)packet)[0] = 0x01000000;
    ((uint32 *)packet)[1] = mode | 0xE1000000;
    AddPrim(ordering, packet);
    menu_frame.cursor = packet + 8;
    return gpu_packet_link((uintptr)packet);
}

void car_info_color_toggle(void)
{
    FUNCTION_MARKER(0x8001C198, "GTMENU.EXE");
    menu_preview.alternate_color = (uint8)(menu_preview.alternate_color ^ 1);
    model_info_selection_set((sint8)menu_preview.alternate_color);
}

sint32 current_car_preview_initialize(void)
{
    CAR_SETUP *record;
    uint32 disabled, page, id;
    sint32 selected;
    FUNCTION_MARKER(0x8001C1E4, "GTMENU.EXE");
    disabled = menu_preview.unavailable;
    page = menu_page.kind;
    menu_preview.rotating = 0;
    if (disabled)
        return disabled;
    if (page != 25)
        return 2;
    selected = current_record_index();
    if (selected < 0)
        return selected;
    record = record_address(current_record_index());
    id = record->equipment[0] & 0xFFF;
    model_info_bind((const char *)model_from_record_id(id), (MENU_RECT){186, 55, 421, 242}, 1);
    preview_control_set(0);
    model_info_selection_set(0);
    menu_preview.rotating = 1;
    menu_preview.alternate_color = 0;
    return 1;
}

void parts_price_placeholders_draw(uint8 *ordering, uint16 category, uint16 x, uint16 y)
{
    FUNCTION_MARKER(0x8001C5A8, "GTMENU.EXE");
    if ((uint16)(category - 26) >= 16)
        return;
    text_color_set(0x808080);
    for (uint32 i = 0; i < 2; ++i)
    {
        y = (uint16)(y + 30);
        sint32 width = menu_text_width_measure(0, "- - - -");
        menu_text_draw(ordering, (sint16)(x - width), y, "- - - -");
    }
}

uint32 parts_purchase_commit(void)
{
    sint64 credits, price;
    sint32 status;
    FUNCTION_MARKER(0x8001C320, "GTMENU.EXE");
    credits = (sint64)(sint32)credits_get() * 100;
    price = (sint32)part_adjustment_value(menu_preview.part);
    if (credits < price)
        return 2;
    status = menu_part_install(menu_preview.part);
    if (status == 0 || status == 1)
    {
        credits_set((uint32)((credits - price) / 100));
        menu_preview.owned = 1;
        return status;
    }
    switch (status)
    {
        case -4:
            return 6;
        case -3:
            return 5;
        case -2:
            return 4;
        case -5:
            return 7;
        default:
            return 8;
    }
}

void selected_part_equip(CAR_SETUP *record)
{
    MENU_PART node = menu_preview.part;
    uint32 stage, category;
    FUNCTION_MARKER(0x8001C49C, "GTMENU.EXE");
    stage = node.index;
    category = node.category;
    ++stage;
    switch (category)
    {
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 22:
        case 23:
        case 24:
        case 26:
        case 29:
        case 31:
        case 32:
        case 33:
        case 34:
            record->equipment[category - 13] = (uint16)stage;
            break;
        case 27:
            record->equipment[14] = (uint16)stage;
            if (record->equipment[22])
                record->equipment[22] = (uint16)0;
            break;
        case 35:
            record->equipment[22] = (uint16)stage;
            if (record->equipment[14])
                record->equipment[14] = (uint16)0;
            break;
    }
    const uint8 *data = part_record(resource_group(category), stage);
    part_settings_apply(record, category, data);
}

sint32 power_display_value(uint32 value)
{
    FUNCTION_MARKER(0x8001F868, "GTMENU.EXE");
    return ((sint32)(value * 1000)) / 1014;
}

uint32 page_footer_draw(uint8 *ordering)
{
    char first_buffer[128], grouped_buffer[128];
    uint32 page, price = 0;
    const char *text;
    uint32 position, index;
    sint32 power;
    uint32 result;
    FUNCTION_MARKER(0x8001C68C, "GTMENU.EXE");
    page = menu_page.kind;
    uint16 y = 304;
    if (page - 42 < 8)
        y = 332;
    else if (page - 1 < 21)
        y = 354;
    else if (page - 22 < 4)
        y = 365;
    if ((uint32)menu_page.category - 165 >= 490)
    {
        return 0;
    }
    if (menu_preview.has_part)
        price = part_adjustment_value(menu_preview.part);
    text_color_set(0x808080);
    text_font_set(0);
    text = 0;
    if (menu_preview.unavailable)
        text = "- - - -";
    else if (menu_preview.owned)
        text = shop.purchased;
    if (text)
    {
        text_color_set(0x807040);
        position = 510u - menu_text_width_measure(0, text);
        menu_text_draw(ordering, (sint16)position, y, text);
        parts_price_placeholders_draw(ordering, page, 510, y);
        rectangle_shade(ordering, (MENU_BOX){521, 299, 612, 390}, 96);
    }
    else
    {
        snprintf(first_buffer, sizeof(first_buffer), "%d", (sint32)(price / 100));
        decimal_group(grouped_buffer, first_buffer);
        position = 510u - menu_text_width_measure(0, grouped_buffer);
        menu_text_draw(ordering, (sint16)position, y, grouped_buffer);
        if (page - 26 < 16)
        {
            for (index = 0; index < 2; ++index)
            {
                y = (uint16)(y + 30);
                power = power_display_value((index ? menu_preview.proposed_stats.peak_power : menu_preview.current_stats.peak_power));
                snprintf(first_buffer, sizeof(first_buffer), "%d%s", power, shop.hp);
                position = 510u - menu_text_width_measure(0, first_buffer);
                menu_text_draw(ordering, (sint16)position, y, first_buffer);
            }
        }
        if ((sint16)page == 25)
        {
            rectangle_pulse(ordering, (MENU_BOX){98, 219, 185, 266}, NULL);
        }
    }
    result = 160;
    if (menu_preview.rotating)
    {
        model_info_angle_add(5);
        color_picker_bounds_set((MENU_BOX){160, 55, 458, 242});
        result = model_preview_frame_draw();
    }
    return result;
}

uint32 parts_purchase_open(void)
{
    uint32 page, mode;
    const char *caption;
    FUNCTION_MARKER(0x8001CA90, "GTMENU.EXE");
    page = menu_page.kind;
    if (menu_preview.unavailable || menu_preview.blocked || menu_preview.owned || !menu_preview.has_part)
    {
        sound_effect(6);
        return 0;
    }
    sound_effect(5);
    mode = page - 22 < 4 || page - 33 < 3;
    caption = part_caption(menu_preview.part, 0);
    confirmation_open(mode, caption, menu_page.category, 1);
    return 1;
}

uint32 available_parts_initialize(void)
{
    CAR_SETUP *record;
    CAR_SETUP current, proposed;
    uint32 page, make, model, category, variant = 0;
    const PART_SECTION *resource;
    uint32 index, selected, stride, id_offset, kind_offset = 0;
    uint32 price_offset, kind_check = 0, field, special = 0, installed = 0, stage, owned;
    FUNCTION_MARKER(0x8001CB74, "GTMENU.EXE");
    page = menu_page.kind;
    make = menu_page.style;
    menu_preview.has_part = 0;
    menu_preview.blocked = 0;
    if (current_record_index() < 0)
    {
        menu_preview.unavailable = 1;
        return 0;
    }
    record = record_address(current_record_index());
    resource_group(13);
    if (!record_matches_make(record, make))
    {
        menu_preview.unavailable = 1;
        menu_preview.wrong_make = 1;
        return 0;
    }
    menu_preview.unavailable = 0;
    menu_preview.wrong_make = 0;
    current = *record;
    ++current.equipment[0];
    proposed = current;
    model = current.equipment[0] & 0xFFF;
    switch (page)
    {
        case 1:
            category = 16;
            break;
        case 2:
            category = 17;
            break;
        case 3:
        case 4:
        case 5:
            category = 33;
            variant = page - 3;
            break;
        case 6:
        case 7:
        case 8:
            category = 31;
            variant = page - 6;
            break;
        case 9:
        case 10:
        case 11:
            category = 32;
            variant = page - 9;
            break;
        case 12:
        case 13:
        case 14:
            category = 23;
            variant = page - 12;
            break;
        case 15:
        case 16:
        case 17:
            category = 18;
            variant = page - 15;
            break;
        case 18:
        case 19:
        case 20:
            category = 22;
            variant = page - 18;
            break;
        case 21:
            category = 29;
            break;
        case 22:
        case 23:
        case 24:
            category = 25;
            variant = page - 22;
            break;
        case 25:
            category = 30;
            break;
        case 26:
        case 27:
        case 28:
            category = 26;
            variant = page - 26;
            break;
        case 29:
            category = 20;
            break;
        case 30:
        case 31:
        case 32:
            category = 27;
            variant = page - 30;
            break;
        case 33:
            category = 28;
            break;
        case 34:
            category = 15;
            break;
        case 35:
            category = 21;
            break;
        case 36:
        case 37:
            category = 24;
            variant = page - 36;
            break;
        case 38:
        case 39:
        case 40:
        case 41:
            category = 35;
            variant = page - 38;
            break;
        case 42:
            category = 34;
            variant = 3;
            break;
        case 43:
            category = 34;
            variant = 1;
            break;
        case 44:
            category = 34;
            variant = 2;
            break;
        case 45:
            category = 34;
            break;
        case 46:
            category = 34;
            variant = 7;
            break;
        case 47:
            category = 34;
            variant = 5;
            break;
        case 48:
            category = 34;
            variant = 6;
            break;
        case 49:
            category = 34;
            variant = 4;
            break;
        default:
            return 0;
    }
    resource = resource_group(category);
    field = 2 * (category - 13);
    switch (category)
    {
        case 15:
        case 21:
        case 28:
            stride = 32;
            id_offset = 16;
            price_offset = 20;
            break;
        case 16:
            stride = 24;
            id_offset = 4;
            price_offset = 8;
            break;
        case 17:
            stride = 28;
            id_offset = 10;
            kind_offset = 8;
            price_offset = 16;
            kind_check = 2;
            break;
        case 18:
            stride = 24;
            id_offset = 6;
            kind_offset = 8;
            price_offset = 12;
            kind_check = 1;
            break;
        case 20:
            stride = 32;
            id_offset = 16;
            kind_offset = 18;
            price_offset = 20;
            kind_check = 2;
            break;
        case 23:
            stride = 68;
            id_offset = 50;
            kind_offset = 1;
            price_offset = 56;
            kind_check = 1;
            break;
        case 24:
            stride = 32;
            id_offset = 16;
            kind_offset = 18;
            price_offset = 20;
            kind_check = 1;
            break;
        case 25:
            stride = 20;
            id_offset = 2;
            kind_offset = 1;
            price_offset = 4;
            kind_check = 1;
            break;
        case 26:
            stride = 36;
            id_offset = 16;
            kind_offset = 18;
            price_offset = 24;
            kind_check = 1;
            break;
        case 27:
            stride = 36;
            id_offset = 16;
            kind_offset = 19;
            price_offset = 20;
            kind_check = 1;
            break;
        case 30:
            stride = 32;
            id_offset = 14;
            price_offset = 16;
            break;
        case 33:
            stride = 72;
            id_offset = 54;
            kind_offset = 56;
            price_offset = 60;
            kind_check = 1;
            break;
        case 35:
            stride = 56;
            id_offset = 26;
            kind_offset = 43;
            price_offset = 44;
            kind_check = 1;
            break;
        default:
            stride = 20;
            id_offset = 4;
            kind_offset = 6;
            price_offset = 8;
            kind_check = 1;
            break;
    }
    selected = 0xFFFFFFFF;
    if (stride != resource->stride)
        game_failure("menu part stride", category);
    for (index = 0; index < resource->count; ++index)
    {
        const uint8 *entry = part_record(resource, index + 1);
        uint16 owner;
        uint32 price;
        memcpy(&owner, entry + id_offset, 2);
        memcpy(&price, entry + price_offset, 4);
        stage = owner;
        if (category == 15 || category == 21 || category == 25 || category == 28 || category == 30)
            special = 1;
        if (stage != model)
            continue;
        if (kind_check == 1 && entry[kind_offset] != variant)
            continue;
        if (kind_check == 2 && entry[kind_offset] == 255)
            continue;
        if (!price)
            continue;
        selected = index;
        menu_preview.part = (MENU_PART){category, index};
        proposed.equipment[field / 2] = (uint16)(index + 1);
        if (category == 27)
            proposed.equipment[22] = 0;
        if (category == 35)
            proposed.equipment[14] = 0;
        if (special)
        {
            if (category == 25)
            {
                stage = record->equipment[12];
                if (stage)
                    installed = part_record(resource, stage)[1] >= variant;
                else
                    installed = record->equipment[17] != 0;
            }
            else
                installed = record->equipment[field / 2] != 0;
        }
        break;
    }
    settings_from_record(&menu_preview.current, &current);
    model_stats_build(&menu_preview.current, &menu_preview.current_stats);
    if (selected == 0xFFFFFFFF)
    {
        menu_preview.unavailable = 1;
        return 0;
    }
    part_settings_apply(&proposed, category, part_record(resource, selected + 1));
    settings_from_record(&menu_preview.proposed, &proposed);
    model_stats_build(&menu_preview.proposed, &menu_preview.proposed_stats);
    owned = *owned_parts_category(category, selected) >> (selected & 7) & 1;
    menu_preview.owned = owned && (!special || installed);
    menu_preview.has_part = 1;
    return 1;
}

uint32 car_power_get(void)
{
    FUNCTION_MARKER(0x8001D674, "GTMENU.EXE");
    return menu_preview.current_stats.peak_power;
}

uint32 parts_baseline_update(const CAR_SETUP *record)
{
    FUNCTION_MARKER(0x8001D694, "GTMENU.EXE");
    CAR_SETUP setup = *record;
    ++setup.equipment[0];
    settings_from_record(&menu_preview.current, &setup);
    return model_stats_build(&menu_preview.current, &menu_preview.current_stats);
}
