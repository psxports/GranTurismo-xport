#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "game_format.h"
#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"
#include "psx_spu.h"
#include "game_runtime.h"
#include "psx_gte.h"

sint32 record_count_get(void)
{
    FUNCTION_MARKER(0x80011B70, "GTMENU.EXE");
    return (sint16)menu_status.profile.career.count;
}

CAR_SETUP *record_address(sint32 index)
{
    FUNCTION_MARKER(0x80011B90, "GTMENU.EXE");
    if (index < 0)
        return NULL;
    if (index >= 100)
        game_failure("garage index", index);
    return &menu_status.profile.career.cars[index];
}

sint32 record_counters_decrement(void)
{
    FUNCTION_MARKER(0x80010154, "GTMENU.EXE");
    sint32 count = record_count_get();
    if (count <= 0)
        return count;
    if (count > 100)
        game_failure("garage count", count);
    for (sint32 index = 0; index < count; ++index)
    {
        --record_address(index)->equipment[0];
    }
    return 0;
}

sint32 record_counters_increment(void)
{
    FUNCTION_MARKER(0x800101AC, "GTMENU.EXE");
    sint32 count = record_count_get();
    if (count <= 0)
        return count;
    if (count > 100)
        game_failure("garage count", count);
    for (sint32 index = 0; index < count; ++index)
    {
        ++record_address(index)->equipment[0];
    }
    return 0;
}

sint32 angle_wrap(sint32 angle)
{
    FUNCTION_MARKER(0x800105E8, "GTMENU.EXE");
    if (angle < -2048)
    {
        do
        {
            angle += 4096;
        } while (angle < -2048);
    }
    else
    {
        while (angle >= 2048)
        {
            angle -= 4096;
        }
    }
    return angle;
}

sint32 angle_difference(sint32 first, sint32 second)
{
    sint32 difference;
    FUNCTION_MARKER(0x80010624, "GTMENU.EXE");
    first = angle_wrap(first);
    second = angle_wrap(second);
    difference = first - second;
    if (difference >= 2048)
        return difference - 4096;
    if (difference < -2048)
        return difference + 4096;
    return difference;
}

uint32 cursor_snap(uint32 index)
{
    const MENU_RECT *rectangle;
    uint32 x, height, y;
    FUNCTION_MARKER(0x8001067C, "GTMENU.EXE");
    menu_cursor.selected = index;
    if (index >= menu_cursor.count)
        game_failure("menu cursor", index);
    rectangle = &menu_cursor.rectangles[index];
    x = rectangle->x;
    x += (uint32)rectangle->width >> 1;
    height = rectangle->height;
    menu_cursor.moving = 0;
    menu_cursor.x = x;
    menu_cursor.target_x = x;
    y = rectangle->y;
    height >>= 1;
    y += height;
    menu_cursor.y = y;
    menu_cursor.target_y = y;
    return height;
}

uint32 cursor_target(uint32 index)
{
    const MENU_RECT *rectangle;
    uint32 x, height;
    FUNCTION_MARKER(0x800106E4, "GTMENU.EXE");
    menu_cursor.moving = 1;
    menu_cursor.selected = index;
    if (index >= menu_cursor.count)
        game_failure("menu cursor", index);
    rectangle = &menu_cursor.rectangles[index];
    x = rectangle->x;
    x += (uint32)rectangle->width >> 1;
    height = rectangle->height;
    menu_cursor.target_x = x;
    height >>= 1;
    menu_cursor.target_y = rectangle->y + height;
    return height;
}

sint32 cursor_position(sint32 x, sint32 y)
{
    sint32 count, index;
    const MENU_RECT *rectangle;
    FUNCTION_MARKER(0x80010740, "GTMENU.EXE");
    count = menu_cursor.count;
    menu_cursor.x = x;
    menu_cursor.y = y;
    menu_cursor.target_x = x;
    menu_cursor.target_y = y;
    menu_cursor.selected = 0xFFFFFFFF;
    if (count <= 0)
        return -1;
    for (index = 0; index < count; ++index)
    {
        rectangle = &menu_cursor.rectangles[index];
        if (x < rectangle->x)
            continue;
        if (x >= rectangle->x + rectangle->width)
            continue;
        if (y < rectangle->y)
            continue;
        if (y >= rectangle->y + rectangle->height)
            continue;
        menu_cursor.selected = index;
        menu_cursor.moving = 0;
        return index;
    }
    return -1;
}

sint32 cursor_nearest(sint32 x, sint32 y)
{
    sint32 count, index, selected = -1, best = 0x10000;
    sint32 dx, dy, minimum, distance;
    const MENU_RECT *rectangle;
    uint32 center_x, center_y;
    FUNCTION_MARKER(0x80010818, "GTMENU.EXE");
    count = menu_cursor.count;
    if (count > 0)
    {
        for (index = 0; index < count; ++index)
        {
            rectangle = &menu_cursor.rectangles[index];
            center_x = rectangle->x;
            center_x += (uint32)rectangle->width >> 1;
            center_y = rectangle->y;
            center_y += (uint32)rectangle->height >> 1;
            dx = x - center_x;
            dy = y - center_y;
            if (dx < 0)
                dx = 0u - dx;
            minimum = dx;
            if (dy < 0)
                dy = 0u - dy;
            if (dy < minimum)
                minimum = dy;
            distance = dx + (uint32)dy - (minimum >> 1);
            if (distance < best)
            {
                selected = index;
                best = distance;
            }
        }
    }
    if (selected != -1)
    {
        cursor_snap(selected);
        menu_cursor.moving = 0;
    }
    return selected;
}

uint32 cursor_step(void)
{
    uint32 moving, x, target_x, y, next_x, next_y;
    FUNCTION_MARKER(0x800108F8, "GTMENU.EXE");
    moving = menu_cursor.moving;
    if (!moving)
        return moving;
    if (menu_cursor.x == menu_cursor.target_x)
    {
        if (menu_cursor.y == menu_cursor.target_y)
            menu_cursor.moving = 0;
    }
    x = menu_cursor.x;
    target_x = menu_cursor.target_x;
    y = menu_cursor.y;
    next_x = (sint32)((x << 1) + target_x) / 3;
    next_y = (sint32)((y << 1) + menu_cursor.target_y) / 3;
    menu_cursor.x = next_x;
    menu_cursor.y = next_y;
    if (x == next_x)
        menu_cursor.x = target_x;
    next_y = menu_cursor.y;
    if (y == next_y)
    {
        next_y = menu_cursor.target_y;
        menu_cursor.y = next_y;
    }
    return next_y;
}

void list_initialize(MENU_ITEMS *list)
{
    FUNCTION_MARKER(0x80010C94, "GTMENU.EXE");
    *list = (MENU_ITEMS){0};
}

void list_clear(MENU_ITEMS *list)
{
    FUNCTION_MARKER(0x80010CA8, "GTMENU.EXE");
    MENU_ITEM *node = list->head;
    while (node)
    {
        MENU_ITEM *next = node->next;
        free(node);
        node = next;
    }
    list_initialize(list);
}

uint32 list_append(MENU_ITEMS *list, MENU_ITEM *node)
{
    FUNCTION_MARKER(0x80010CFC, "GTMENU.EXE");
    if (list->tail)
        list->tail->next = node;
    else
        list->head = node;
    list->tail = node;
    return ++list->count;
}

/* GTMENU.EXE 80010D48 */
/* GTMENU.EXE 80019CD8 */
MENU_ITEM *list_node_allocate(void)
{
    MENU_ITEM *node = calloc(1, sizeof(*node));
    if (!node)
        game_failure("menu item allocation", 0);
    return node;
}

sint32 cursor_move(uint32 direction)
{
    const MENU_RECT *rectangle;
    uint32 x, y;
    uint32 scaled_x, scaled_y;
    sint32 count;
    sint32 selected = -1;
    sint32 best = 0;
    sint32 index;
    uint32 vector_x;
    uint32 vector_y;
    uint32 dx;
    uint32 dy;
    sint32 distance;
    sint32 unit_x;
    sint32 dot;
    sint32 factor;
    sint32 score;
    FUNCTION_MARKER(0x800109F4, "GTMENU.EXE");
    rectangle = menu_cursor.rectangles;
    count = menu_cursor.count;
    static const sint16 vectors[10][2] = {
        {0,     0    },
        {-2896, 2896 },
        {0,     4096 },
        {2896,  2896 },
        {-4096, 0    },
        {0,     0    },
        {4096,  0    },
        {-2896, -2896},
        {0,     -4096},
        {2896,  -2896},
    };
    vector_x = vectors[direction][0];
    x = menu_cursor.x;
    y = menu_cursor.y;
    vector_y = vectors[direction][1];
    for (index = 0; index < count; ++index, ++rectangle)
    {
        if (x - rectangle->x < (uint32)rectangle->width && y - rectangle->y < (uint32)rectangle->height)
            continue;
        dx = rectangle->x + ((uint32)rectangle->width >> 1) - x;
        dy = rectangle->y + ((uint32)rectangle->height >> 1) - y;
        distance = fixed_sqrt(dx * dx + dy * dy, 0);
        if (!distance)
            continue;
        scaled_x = dx << 12;
        if (distance == -1 && scaled_x == 0x80000000)
            arithmetic_failure(6);
        unit_x = (sint32)scaled_x / distance;
        scaled_y = dy << 12;
        if (distance == -1 && scaled_y == 0x80000000)
            arithmetic_failure(6);
        dot = (uint32)((sint32)(vector_x * unit_x) >> 12) + (uint32)((sint32)(vector_y * ((sint32)scaled_y / distance)) >> 12);
        factor = 0x1000000 / distance;
        if (dot < 0)
            continue;
        score = (sint32)(((sint64)factor * ((sint32)(dot * (uint32)dot) >> 12)) >> 12);
        if (best < score)
        {
            best = score;
            selected = index;
        }
    }
    if (selected >= 0)
    {
        cursor_target(selected);
    }
    else
    {
        menu_cursor.moving = 1;
        menu_cursor.x += vectors[direction][0] >> 8;
        menu_cursor.y += vectors[direction][1] >> 8;
    }
    return selected;
}

const PART_SECTION *resource_group(uint32 index)
{
    FUNCTION_MARKER(0x80012A04, "GTMENU.EXE");
    if (index >= 39)
        game_failure("menu car section", index);
    return &resource_archive()->sections[index];
}

sint32 catalog_record_count_get(void)
{
    FUNCTION_MARKER(0x80014034, "GTMENU.EXE");
    return trade_menu.active ? trade_menu.profile.career.count : 0;
}

const CAR_SETUP *catalog_record_address(sint32 index)
{
    FUNCTION_MARKER(0x8001404C, "GTMENU.EXE");
    if (index < 0 || index >= catalog_record_count_get())
        game_failure("trade record index", index);
    return &trade_menu.profile.career.cars[index];
}

sint32 catalog_nodes_build(void)
{
    sint32 count, index;
    const CAR_SETUP *record;
    MENU_ITEM *node;
    FUNCTION_MARKER(0x80010D88, "GTMENU.EXE");
    count = catalog_record_count_get();
    if (count <= 0)
        return count;
    for (index = 0; index < count; ++index)
    {
        record = catalog_record_address(index);
        node = list_node_allocate();
        node->kind = (uint8)0;
        node->category = (uint8)2;
        node->model = (uint16)(record->equipment[0] & 0xFFF);
        node->index = (uint16)index;
        node->price = 0;
        node->unavailable = (uint8)0;
        list_append(primary_list(), node);
    }
    return 0;
}

sint32 record_nodes_build(uint8 kind)
{
    sint32 count, index;
    CAR_SETUP *record;
    MENU_ITEM *node;
    FUNCTION_MARKER(0x80010E5C, "GTMENU.EXE");
    count = record_count_get();
    if (count <= 0)
        return count;
    for (index = 0; index < count; ++index)
    {
        record = record_address(index);
        node = list_node_allocate();
        node->kind = (uint8)0;
        node->category = kind;
        node->model = (uint16)(record->equipment[0] & 0xFFF);
        node->index = (uint16)index;
        node->price = 0;
        node->unavailable = (uint8)0;
        list_append(primary_list(), node);
    }
    return 0;
}

uint32 offer_nodes_build(sint8 group, uint8 kind)
{
    FUNCTION_MARKER(0x80010F28, "GTMENU.EXE");
    const MENU_OFFERS *period = offer_period_table(offer_period());
    const MENU_OFFERS *offers = offer_group_table(group, period);
    for (uint32 i = 0; i < offers->count; ++i)
    {
        uint16 entry[2];
        memcpy(entry, offers->entries + i * 4, sizeof(entry));
        uint16 model_index = entry[1] & 0x1FF;
        const uint8 *model = model_from_record_id(model_index);
        if (car_find((const char *)model) >= 0 && !model[417])
        {
            MENU_ITEM *node = list_node_allocate();
            node->kind = 0;
            node->category = kind;
            node->model = node->index = model_index;
            node->price = entry[0] * 1000;
            node->unavailable = node->price == 0;
            node->color = (uint8)(entry[1] >> 9);
            list_append(primary_list(), node);
        }
    }
    return offers->count * 4;
}

uint32 model_nodes_build(sint8 make, uint8 kind, sint8 group, uint32 flags)
{
    FUNCTION_MARKER(0x800110A8, "GTMENU.EXE");
    const PART_SECTION *models = resource_group(13);
    for (uint32 index = 0; index < models->count; ++index)
    {
        const uint8 *model = part_record(models, index + 1);
        if ((sint8)model[0] == make && (sint8)model[4] == group && model[416] == 48 && model[417] == flags && car_find((const char *)model) >= 0)
        {
            MENU_ITEM *node = list_node_allocate();
            node->model = node->index = (uint16)index;
            node->category = kind;
            uint32 price;
            memcpy(&price, model + 388, 4);
            node->unavailable = !price;
            list_append(primary_list(), node);
        }
    }
    return models->count * 2;
}

sint32 days_get(void)
{
    FUNCTION_MARKER(0x8001176C, "GTMENU.EXE");
    return menu_status.profile.career.sessions;
}

sint32 offer_period(void)
{
    FUNCTION_MARKER(0x8001179C, "GTMENU.EXE");
    return days_get() % 600 / 10;
}

void offer_archive_bind(void)
{
    FUNCTION_MARKER(0x800128B0, "GTMENU.EXE");
    ARCHIVE_SECTION section = archive_section(&menu_resources.raw, 4);
    const uint8 *data = menu_resources.raw.data - 16 + section.offset;
    if (section.size < 256 || memcmp(data, "@(#)USEDCAR", 11))
        game_failure("menu offer archive", section.size);
    uint32 cursor = 256;
    for (uint32 period = 0; period < 60; ++period)
    {
        uint32 start;
        memcpy(&start, data + 16 + period * 4, 4);
        if (start != cursor)
            game_failure("menu offer period", period);
        for (uint32 group = 0; group < 6; ++group)
        {
            MENU_OFFERS *offers = &menu_resources.offers[period][group];
            if (section.size - cursor < 4)
                game_failure("menu offer header", group);
            memcpy(&offers->count, data + cursor, 4);
            cursor += 4;
            if (offers->count > (section.size - cursor) / 4)
                game_failure("menu offer count", group);
            offers->entries = data + cursor;
            cursor += offers->count * 4;
        }
    }
    if (cursor != section.size)
        game_failure("menu offer extent", cursor);
}

sint32 menu_car_record_find(const char *name, uint32 section, uint32 require_alternate)
{
    FUNCTION_MARKER(0x800313F0, "GTMENU.EXE");
    if (section >= 13)
        game_failure("template section", section);
    const PART_SECTION *templates = &car_info.sections[section];
    for (uint32 index = 0; index < templates->count; ++index)
    {
        const uint8 *record = part_record(templates, index + 1);
        uint16 model, alternate;
        memcpy(&model, record, 2);
        memcpy(&alternate, record + 34, 2);
        if (model && !strcmp(car_model_code(model), name) && (!require_alternate || alternate))
            return index;
    }
    return -1;
}

sint32 menu_car_record_find_variant(const char *name, uint32 section)
{
    FUNCTION_MARKER(0x80031500, "GTMENU.EXE");
    sint32 result = menu_car_record_find(name, section, 0);
    if (result < 0 && name[4] == 'r')
    {
        char alternate[6];
        memcpy(alternate, name, sizeof(alternate));
        alternate[4] = 'n';
        result = menu_car_record_find(alternate, section, 1);
    }
    return result;
}

void menu_car_config_copy(CAR_SPECIFICATION *spec, const uint8 *record)
{
    FUNCTION_MARKER(0x80031618, "GTMENU.EXE");
    race_car_config_copy(spec, record);
}

void menu_car_config_fields(CAR_SPECIFICATION *spec, const uint8 *record, const CONFIG_FIELD *fields)
{
    FUNCTION_MARKER(0x80031638, "GTMENU.EXE");
    race_car_config_fields(spec, record, fields);
}

void settings_from_record(CAR_SPECIFICATION *spec, const CAR_SETUP *setup)
{
    FUNCTION_MARKER(0x80031854, "GTMENU.EXE");
    car_config_build(spec, setup);
}

sint32 range_index(sint32 minimum, sint32 maximum, sint32 value, sint32 count)
{
    sint32 denominator, numerator, result;
    FUNCTION_MARKER(0x80031B04, "GTMENU.EXE");
    denominator = maximum - (uint32)minimum;
    if (!denominator)
        return 0;
    numerator = (value - (uint32)minimum) * ((uint32)count - 1);
    if (denominator == -1 && numerator == -2147483647 - 1)
        arithmetic_failure(6);
    result = numerator / denominator;
    if (result < 0)
        result = 0;
    if (result >= count)
        result = (uint32)count - 1;
    return result;
}

void part_settings_apply(CAR_SETUP *record, uint32 category, const uint8 *data)
{
    uint32 value;
    sint32 step;
    FUNCTION_MARKER(0x80031B80, "GTMENU.EXE");
    switch (category)
    {
        case 17:
            value = data[0];
            record->axle[0].brake = (uint8)value;
            step = range_index(data[2], data[3], data[0], data[4]);
            record->axle[0].brake_level = (uint8)step;
            value = data[1];
            record->axle[1].brake = (uint8)value;
            step = range_index(data[5], data[6], data[1], data[7]);
            record->axle[1].brake_level = (uint8)step;
            break;
        case 23:
            memcpy(record->gears, data + 2, sizeof(record->gears));
            break;
        case 30:
            value = data[8];
            record->axle[0].clutch = (uint8)value;
            value = data[9];
            record->axle[1].clutch = (uint8)value;
            break;
        case 31:
        case 32:
            value = data[0];
            record->axle[category - 31].stabilizer = (uint8)value;
            step = range_index(data[2], data[3], data[0], data[1]);
            record->axle[category - 31].stabilizer_level = (uint8)step;
            break;
        case 33:
            value = data[11];
            record->axle[0].ride_height = (uint8)value;
            value = data[12];
            record->axle[0].spring = (uint8)value;
            value = data[10];
            record->axle[0].camber = (uint8)value;
            value = data[13];
            record->axle[0].dampers[0] = (uint8)value;
            value = data[14];
            record->axle[0].dampers[1] = (uint8)value;
            value = data[15];
            record->axle[0].dampers[2] = (uint8)value;
            value = data[16];
            record->axle[0].dampers[3] = (uint8)value;
            step = range_index(data[30], data[31], data[13], data[38]);
            record->axle[0].damper_level = (uint8)step;
            value = data[18];
            record->axle[1].ride_height = (uint8)value;
            value = data[19];
            record->axle[1].spring = (uint8)value;
            value = data[17];
            record->axle[1].camber = (uint8)value;
            value = data[20];
            record->axle[1].dampers[0] = (uint8)value;
            value = data[21];
            record->axle[1].dampers[1] = (uint8)value;
            value = data[22];
            record->axle[1].dampers[2] = (uint8)value;
            value = data[23];
            record->axle[1].dampers[3] = (uint8)value;
            step = range_index(data[45], data[46], data[20], data[53]);
            record->axle[1].damper_level = (uint8)step;
            break;
        case 35:
            record->boost = data[16];
            break;
        default:
            break;
    }
}
