#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game_state.h"
#include "menu_catalog.h"
#include "menu_versus.h"
#include "game_services.h"
#include "xport_trace.h"

sint32 menu_part_install(MENU_PART node)
{
    const uint8 *target;
    uint8 *flags;
    CAR_SETUP *record;
    uint32 category, field, index, bit, value, color;
    sint32 current_stage, requested_stage, installed = 0;
    FUNCTION_MARKER(0x80014B64, "GTMENU.EXE");
    record = record_address(current_record_index());
    category = node.category;
    switch (category)
    {
        case 15:
            field = 4;
            break;
        case 21:
            field = 16;
            break;
        case 28:
            field = 30;
            break;
        case 25:
            index = record->equipment[12];
            target = part_record(resource_group(node.category), node.index + 1);
            requested_stage = target[1];
            current_stage = (sint32)part_stage((sint16)(index - 1)) - 1;
            if (record->equipment[17])
                return -5;
            if (record->equipment[12])
            {
                if (requested_stage == 2 && !current_stage)
                    return -3;
                if (current_stage >= requested_stage)
                    return -1;
            }
            else
            {
                if (requested_stage == 2)
                    return -3;
                if (requested_stage == 1)
                    return -2;
            }
            field = 24;
            break;
        case 30:
            if (record->equipment[17])
                return -1;
            record->equipment[17] = (uint16)(node.index + 1);
            color = selected_color_get();
            record->equipment[12] = (uint16)0;
            record->equipment[0] = (uint16)(record->equipment[0] & 0xFFF | color << 12);
            category = node.category;
            target = part_record(resource_group(node.category), node.index + 1);
            part_settings_apply(record, category, target);
            installed = 1;
            goto mark_owned;
        default:
            index = node.index;
            flags = owned_parts_category(node.category, index);
            bit = index & 7;
            value = *flags;
            if (value >> bit & 1)
                return -1;
            goto mark_owned;
    }
    if (category != 25 && record->equipment[field / 2])
        return -1;
    record->equipment[field / 2] = (uint16)(node.index + 1);
    category = node.category;
    target = part_record(resource_group(node.category), node.index + 1);
    part_settings_apply(record, category, target);
    installed = 1;
mark_owned:
    index = node.index;
    flags = owned_parts_category(node.category, index);
    *flags |= (uint8)(1u << (index & 7));
    return installed;
}

uint32 part_adjustment_value(MENU_PART node)
{
    uint32 offset;
    FUNCTION_MARKER(0x80015424, "GTMENU.EXE");
    switch (node.category)
    {
        case 15:
        case 20:
        case 21:
        case 24:
        case 27:
        case 28:
            offset = 20;
            break;
        case 16:
        case 22:
        case 29:
        case 31:
        case 32:
        case 34:
            offset = 8;
            break;
        case 17:
        case 30:
            offset = 16;
            break;
        case 18:
            offset = 12;
            break;
        case 23:
            offset = 56;
            break;
        case 25:
            offset = 4;
            break;
        case 26:
            offset = 24;
            break;
        case 33:
            offset = 60;
            break;
        case 35:
            offset = 44;
            break;
        default:
            return 0;
    }
    uint32 price;
    memcpy(&price, part_record(resource_group(node.category), node.index + 1) + offset, 4);
    return price;
}

typedef struct
{
    const char *name;
    sint16 category;
    uint8 kind, style;
} MENU_ROUTE;

static const MENU_ROUTE menu_routes[] = {
#include "menu_routes.inc"
};

sint32 menu_route_category(const char *page)
{
    for (uint32 i = 0; i < sizeof(menu_routes) / sizeof(menu_routes[0]); ++i)
    {
        if (!menu_compare_folded(page, menu_routes[i].name))
            return menu_routes[i].category;
    }
    return 0;
}

static const MENU_ROUTE *menu_route(sint32 category)
{
    for (uint32 i = 0; i < sizeof(menu_routes) / sizeof(menu_routes[0]); ++i)
    {
        if (menu_routes[i].category == category)
            return &menu_routes[i];
    }
    return NULL;
}

static const MENU_ROUTE *menu_route_attributes(sint32 category)
{
    /* preserve the bytes originally selected beyond the route sentinel */
    static const MENU_ROUTE extra[] = {
        {NULL, 0,   0,   0  },
        {NULL, 655, 138, 65 },
        {NULL, 656, 238, 1  },
        {NULL, 657, 174, 140},
        {NULL, 658, 68,  170},
    };
    const MENU_ROUTE *route = menu_route(category);
    if (route)
        return route;
    for (uint32 i = 0; i < sizeof(extra) / sizeof(extra[0]); ++i)
    {
        if (extra[i].category == category)
            return &extra[i];
    }
    game_failure("menu category", category);
    return NULL;
}

const char *category_name_get(sint32 category)
{
    FUNCTION_MARKER(0x80015AC0, "GTMENU.EXE");
    const MENU_ROUTE *route = menu_route(category);
    return route ? route->name : NULL;
}

uint32 category_kind(sint32 category)
{
    FUNCTION_MARKER(0x80015B30, "GTMENU.EXE");
    return menu_route_attributes(category)->kind;
}

uint32 category_style(sint32 category)
{
    FUNCTION_MARKER(0x80015B6C, "GTMENU.EXE");
    return menu_route_attributes(category)->style;
}

const char *part_caption(MENU_PART node, uint32 short_caption)
{
    const char *text = "????", *prefix = NULL;
    const char *const single_labels[] = {shop.single, shop.twin, shop.triple};
    const char *const street_flywheel_labels[] = {shop.street_flywheel, shop.semi_flywheel, shop.racing_flywheel};
    const char *const close_ratio_labels[] = {shop.close_ratio, shop.super_close, shop.race_support};
    const char *const sport_intercooler_labels[] = {shop.sport_intercooler, shop.high_capacity};
    const char *const reduction_one_labels[] = {shop.reduction_one, shop.reduction_two, shop.reduction_three};
    const char *const muffler_labels[] = {shop.sports, shop.semi_racing, shop.race};
    const char *const stage_one_labels[] = {shop.stage_one, shop.stage_two, shop.stage_three};
    const char *const carbon_labels[] = {shop.carbon};
    const char *const race_modify_labels[] = {shop.race_modify};
    const char *const soft_labels[] = {shop.soft, shop.medium, shop.hard};
    const char *const suspension_labels[] = {shop.sports, shop.semi_racing, shop.racing};
    const char *const semi_ss_labels[] = {shop.semi_ss, shop.semi_hs, shop.semi_sh, shop.semi_hh, shop.race_ss, shop.race_hs, shop.race_sh, shop.race_hh};
    const char *const spec_one_labels[] = {shop.spec_one, shop.spec_two, shop.spec_three, shop.spec_four};
    const char *const *table = NULL;
    uint32 stride = 0, offset = 0, index, half_index = 0, count = 0;
    FUNCTION_MARKER(0x80014DC0, "GTMENU.EXE");
    uint32 category = node.category;
    const PART_SECTION *group = resource_group(category);
    switch (category)
    {
        case 15:
            text = shop.engine_balance;
            break;
        case 16:
            prefix = shop.brakes;
            text = shop.sports;
            break;
        case 17:
            text = shop.controller;
            break;
        case 18:
            table = single_labels;
            count = 3;
            stride = 24;
            offset = 33;
            prefix = shop.clutch;
            break;
        case 20:
            text = shop.rom;
            break;
        case 21:
            text = shop.displacement_increase;
            break;
        case 22:
            table = street_flywheel_labels;
            count = 3;
            stride = 20;
            offset = 31;
            break;
        case 23:
            table = close_ratio_labels;
            count = 3;
            stride = 68;
            offset = 76;
            prefix = shop.gear;
            half_index = 1;
            break;
        case 24:
            table = sport_intercooler_labels;
            count = 2;
            stride = 32;
            offset = 43;
            prefix = shop.intercooler;
            break;
        case 25:
            table = reduction_one_labels;
            count = 3;
            stride = 20;
            offset = 40;
            break;
        case 26:
            table = muffler_labels;
            count = 3;
            stride = 36;
            offset = 46;
            prefix = shop.muffler;
            break;
        case 27:
            table = stage_one_labels;
            count = 3;
            stride = 36;
            offset = 56;
            prefix = shop.tuning;
            break;
        case 28:
            text = shop.polish;
            break;
        case 29:
            table = carbon_labels;
            count = 1;
            stride = 20;
            offset = 31;
            prefix = shop.shaft;
            break;
        case 30:
            table = race_modify_labels;
            count = 1;
            stride = 32;
            offset = 52;
            break;
        case 31:
            table = soft_labels;
            count = 3;
            stride = 20;
            offset = 31;
            prefix = shop.front_bar;
            break;
        case 32:
            table = soft_labels;
            count = 3;
            stride = 20;
            offset = 31;
            prefix = shop.rear_bar;
            break;
        case 33:
            table = suspension_labels;
            count = 3;
            stride = 72;
            offset = 81;
            prefix = shop.suspension;
            break;
        case 34:
            table = semi_ss_labels;
            count = 8;
            stride = 20;
            offset = 31;
            prefix = shop.tires;
            break;
        case 35:
            table = spec_one_labels;
            count = 4;
            stride = 56;
            offset = 54;
            prefix = shop.turbines;
            break;
        default:
            break;
    }
    if (table)
    {
        index = node.index;
        if (stride != group->stride)
            game_failure("part caption stride", category);
        const uint8 *item = part_record(group, index + 1) + (offset - 24);
        if (half_index)
        {
            uint16 variant;
            memcpy(&variant, item, 2);
            index = variant;
        }
        else
            index = *item;
        if (index == 255 && category == 33)
            text = "NEED-JA.HTM";
        else if (index == 255 && category == 34)
            text = "NEED-LIGHTWEIGHT.HTM";
        else
        {
            if (index >= count)
                game_failure("part caption index", index);
            text = table[index];
        }
    }
    char *caption = menu_preview.part_title;
    uint32 capacity = sizeof(menu_preview.part_title);
    int length = prefix ? snprintf(caption, capacity, "%s: %s", prefix, text) : snprintf(caption, capacity, "%s", text);
    if (length < 0 || (uint32)length >= capacity)
        game_failure("part caption", category);
    if (!short_caption)
    {
        const CAR_SETUP *record = record_address(current_record_index());
        MENU_MODEL model = menu_model_read(record->equipment[0]);
        char title[64];
        menu_model_title(title, sizeof(title), &model, 0);
        int written = snprintf(caption + length, capacity - length, " / %s", title);
        if (written < 0 || (uint32)written >= capacity - length)
            game_failure("part title", category);
    }
    return caption;
}

uint32 record_special_parts_mark(const CAR_SETUP *record)
{
    FUNCTION_MARKER(0x80015A88, "GTMENU.EXE");
    if (!record_is_special_model(record))
        return 0;
    parts_mark_owned(record);
    return 1;
}

uint32 record_is_special_model(const CAR_SETUP *record)
{
    FUNCTION_MARKER(0x8001D704, "GTMENU.EXE");
    static const char codes[][6] = {"tsplr", "t-hvr", "t-plr", "nl33r", "n-15r", "mgtlr", "m-tor", "hnslr", "h-err", "afn7r", "a-a7r", "sipxr", "d-pgr", "d-phr", "v-rbr"};
    const char *model = (const char *)model_from_record_id(record->equipment[0]);
    for (uint32 i = 0; i < sizeof(codes) / sizeof(codes[0]); ++i)
    {
        if (!strcmp(model, codes[i]))
            return 1;
    }
    return 0;
}
