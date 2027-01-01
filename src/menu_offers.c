#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game_state.h"
#include "menu_catalog.h"
#include "game_services.h"
#include "xport_trace.h"

const MENU_OFFERS *offer_period_table(sint32 period)
{
    FUNCTION_MARKER(0x80012900, "GTMENU.EXE");
    if ((uint32)period >= 60)
        game_failure("menu offer date", period);
    return menu_resources.offers[period];
}

const MENU_OFFERS *offer_group_table(sint8 group, const MENU_OFFERS *offers)
{
    uint32 skip;
    FUNCTION_MARKER(0x8001291C, "GTMENU.EXE");
    switch (group)
    {
        case 'n':
            skip = 1;
            break;
        case 'm':
            skip = 2;
            break;
        case 'h':
            skip = 3;
            break;
        case 'a':
            skip = 4;
            break;
        case 's':
            skip = 5;
            break;
        default:
            skip = 0;
            break;
    }
    return &offers[skip];
}

uint32 car_nodes_build(sint8 make, uint32 kind)
{
    FUNCTION_MARKER(0x80011220, "GTMENU.EXE");
    if (kind == 2)
        return record_nodes_build(2);
    if (kind == 3)
        return offer_nodes_build(make, 3);
    if (kind == 1)
        return model_nodes_build(make, kind, 'r', 1);
    return model_nodes_build(make, kind, 'n', 0);
}

static MENU_ITEMS menu_lists[2];

const MENU_ITEM *list_node_snapshot(const MENU_ITEMS *list, uint32 index)
{
    FUNCTION_MARKER(0x800116C8, "GTMENU.EXE");
    const MENU_ITEM *node = list->head;
    while (node && index)
    {
        --index;
        node = node->next;
    }
    if (!node)
        return NULL;
    menu_preview.item = *node;
    menu_preview.item.next = NULL;
    return &menu_preview.item;
}

MENU_ITEMS *primary_list(void)
{
    FUNCTION_MARKER(0x8001173C, "GTMENU.EXE");
    return &menu_lists[0];
}

void days_set(uint32 days)
{
    FUNCTION_MARKER(0x8001175C, "GTMENU.EXE");
    menu_status.profile.career.sessions = days;
}

uint32 days_add(uint32 amount)
{
    uint32 days;
    FUNCTION_MARKER(0x8001177C, "GTMENU.EXE");
    days = menu_status.profile.career.sessions;
    menu_status.profile.career.sessions = days + amount;
    return days;
}

void lists_initialize(void)
{
    FUNCTION_MARKER(0x80011808, "GTMENU.EXE");
    list_initialize(&menu_lists[0]);
    list_initialize(&menu_lists[1]);
}

sint32 current_record_index(void)
{
    FUNCTION_MARKER(0x80011CE8, "GTMENU.EXE");
    return menu_status.profile.career.selected;
}

uint32 part_nodes_build(uint32 group)
{
    const PART_SECTION *archive;
    uint32 owner, result, count;
    uint32 stride = 0, owner_offset = 0, variant_offset = 0, index = 0;
    sint32 selected;
    FUNCTION_MARKER(0x80011294, "GTMENU.EXE");
    archive = resource_group(group);
    selected = current_record_index();
    if (selected < 0)
        return selected;
    selected = current_record_index();
    const CAR_SETUP *selected_record = record_address(selected);
    result = selected_record->equipment[0] & 0xFFF;
    count = archive->count;
    owner = result + 1;
    if (!count)
        return result;
    switch (group)
    {
        case 0x0F:
        case 0x15:
        case 0x1C:
            stride = 32;
            owner_offset = 16;
            break;
        case 0x10:
            stride = 24;
            owner_offset = 4;
            variant_offset = 3;
            break;
        case 0x12:
            stride = 24;
            owner_offset = 6;
            variant_offset = 8;
            break;
        case 0x14:
        case 0x18:
            stride = 32;
            owner_offset = 16;
            variant_offset = 18;
            break;
        case 0x16:
        case 0x1D:
        case 0x1F:
        case 0x20:
        case 0x22:
            stride = 20;
            owner_offset = 4;
            variant_offset = 6;
            break;
        case 0x17:
            stride = 68;
            owner_offset = 50;
            variant_offset = 1;
            break;
        case 0x19:
            stride = 20;
            owner_offset = 2;
            break;
        case 0x1A:
            stride = 36;
            owner_offset = 16;
            variant_offset = 18;
            break;
        case 0x1B:
            stride = 36;
            owner_offset = 16;
            variant_offset = 19;
            break;
        case 0x1E:
            stride = 32;
            owner_offset = 14;
            break;
        case 0x21:
            stride = 72;
            owner_offset = 54;
            variant_offset = 56;
            break;
        case 0x23:
            stride = 56;
            owner_offset = 26;
            variant_offset = 43;
            break;
        default:
            break;
    }
    if (!stride)
        return group - 15 < 21;
    if (stride != archive->stride)
        game_failure("part row stride", group);
    do
    {
        const uint8 *record = part_record(archive, index + 1);
        uint16 model;
        memcpy(&model, record + owner_offset, 2);
        if (model == owner && (!variant_offset || record[variant_offset] != 255))
        {
            MENU_ITEM *node = list_node_allocate();
            node->kind = 1;
            node->category = (uint8)group;
            node->index = (uint16)index;
            list_append(&menu_lists[0], node);
        }
        ++index;
        result = group - 15 < 21;
    } while (index < count);
    return result;
}

void current_record_set(sint16 index)
{
    FUNCTION_MARKER(0x80011CD8, "GTMENU.EXE");
    menu_status.profile.career.selected = index;
}

void credits_set(uint32 credits)
{
    FUNCTION_MARKER(0x80012534, "GTMENU.EXE");
    menu_status.profile.career.balance = credits;
}

uint32 player_state_initialize(void)
{
    FUNCTION_MARKER(0x80011840, "GTMENU.EXE");
    credits_set(10000);
    current_record_set(-1);
    days_set(1);
    menu_status.profile.career.count = (uint16)0;
    CAREER *career = &menu_status.profile.career;
    memset(career->cars, 0, sizeof(career->cars));
    memset(career->inventory, 0, 1061);
    memset(career->medals, 0, sizeof(career->medals));
    return 0;
}

void lists_clear(void)
{
    FUNCTION_MARKER(0x800118D0, "GTMENU.EXE");
    list_clear(&menu_lists[0]);
    list_clear(&menu_lists[1]);
}

uint32 part_list_build(uint32 group, uint32 append)
{
    FUNCTION_MARKER(0x80011C7C, "GTMENU.EXE");
    if (!append)
        lists_clear();
    return part_nodes_build(group);
}

MENU_PREVIEW menu_preview = {.loaded = -1, .pitch = -96};

MENU_MODEL menu_model_read(uint32 index)
{
    MENU_MODEL result;
    const PART_SECTION *models = resource_group(13);
    if (models->stride != sizeof(result))
        game_failure("model stride", models->stride);
    memcpy(&result, part_record(models, (index & 0xFFF) + 1), sizeof(result));
    return result;
}

const char *menu_label(const PART_SECTION *section, uint32 key)
{
    uint32 group = key >> 16, index = key & 0xFFFF;
    if (group >= section->label_count)
        game_failure("model label group", group);
    const uint8 *list = section->labels[group];
    uint16 count;
    memcpy(&count, list, 2);
    if (index >= count)
        game_failure("model label index", index);
    return (const char *)(resource_records_end(list, index, section->end) + 1);
}

void menu_model_title(char *destination, uint32 capacity, const MENU_MODEL *model, uint32 omit_dash)
{
    const PART_SECTION *section = resource_group(13);
    const char *first = menu_label(section, model->title);
    const char *second = menu_label(section, model->subtitle);
    int written = omit_dash && second[0] == '-' ? snprintf(destination, capacity, "%s", first) : snprintf(destination, capacity, "%s %s", first, second);
    if (written < 0 || (uint32)written >= capacity)
        game_failure("menu model title", capacity);
}

sint32 garage_add(const MENU_ITEM *node, uint8 color)
{
    FUNCTION_MARKER(0x80011928, "GTMENU.EXE");
    CAREER *career = &menu_status.profile.career;
    uint32 count = career->count;
    if (count >= 100)
        return -1;
    uint32 model = node->index + 1;
    sint32 index = menu_car_record_find_variant(car_model_code(model), 0);
    if (index < 0)
        return -1;
    CAR_SETUP *record = &career->cars[count];
    const uint8 *source = part_record(&car_info.sections[0], (uint32)index + 1);
    memcpy(record, source, sizeof(*record));
    record->equipment[0] = (uint16)(record->equipment[0] - 1 & 0xFFF | (uint32)color << 12);
    parts_mark_owned(record);
    uint32 price = node->price;
    if (!price)
        memcpy(&price, model_from_record_id(node->model) + 388, 4);
    career->metadata[count] = price;
    ++career->count;
    return 0;
}

sint32 garage_remove(sint32 index)
{
    FUNCTION_MARKER(0x80011AAC, "GTMENU.EXE");
    CAREER *career = &menu_status.profile.career;
    if ((uint32)index >= career->count || career->count > 100)
        return -1;
    while (index + 1 < career->count)
    {
        career->cars[index] = career->cars[index + 1];
        career->metadata[index] = career->metadata[index + 1];
        ++index;
    }
    --career->count;
    return 0;
}

uint32 garage_price(sint32 index)
{
    FUNCTION_MARKER(0x80011BBC, "GTMENU.EXE");
    if (index < 0)
        return 0;
    if (index >= 100)
        game_failure("garage price", index);
    return menu_status.profile.career.metadata[index];
}

uint32 car_list_rebuild(sint8 make, sint8 kind)
{
    FUNCTION_MARKER(0x80011BE8, "GTMENU.EXE");
    lists_clear();
    return car_nodes_build(make, kind);
}

void list_build_finish(void)
{
    FUNCTION_MARKER(0x80011C2C, "GTMENU.EXE");
    lists_clear();
    runtime_noop();
}

uint32 car_detail_open(uint32 index)
{
    uint32 state;
    MENU_ITEMS *list;
    const MENU_ITEM *node;
    FUNCTION_MARKER(0x80011CF8, "GTMENU.EXE");
    state = menu_page.category;
    switch (state)
    {
        case 0x35:
        case 0x39:
        case 0x3D:
        case 0x41:
        case 0x45:
        case 0x49:
        case 0x4D:
        case 0x51:
        case 0x55:
        case 0x59:
        case 0x5A:
        case 0x5B:
        case 0x5C:
        case 0x5D:
        case 0x5E:
        case 0x5F:
        case 0x60:
        case 0x61:
        case 0x62:
        case 0x63:
            sound_effect(5);
            list = primary_list();
            node = list_node_snapshot(list, index);
            return model_info_open_node(node, menu_page.category);
        case 0x6E:
            sound_effect(5);
            return model_info_open_garage(index, menu_page.category);
        default:
            return state - 0x35 < 0x3A ? 0x80011D84 : 0;
    }
}

uint32 car_category_open(uint32 state)
{
    sint8 make;
    FUNCTION_MARKER(0x80011D94, "GTMENU.EXE");
    switch (state)
    {
        case 0x35:
        case 0x5A:
            make = 't';
            break;
        case 0x39:
        case 0x5B:
            make = 'n';
            break;
        case 0x3D:
        case 0x5C:
            make = 'h';
            break;
        case 0x41:
        case 0x5D:
            make = 's';
            break;
        case 0x45:
        case 0x5E:
            make = 'a';
            break;
        case 0x49:
        case 0x5F:
            make = 'm';
            break;
        case 0x4D:
        case 0x60:
            make = 'l';
            break;
        case 0x51:
        case 0x61:
            make = 'v';
            break;
        case 0x55:
        case 0x62:
            make = 'd';
            break;
        case 0x59:
        case 0x63:
            make = 'c';
            break;
        case 0x6E:
            return menu_category_cars_rebuild('g', 2);
        default:
            return state - 0x35 < 0x3A ? 0x80011E88 : 0;
    }
    return menu_category_cars_rebuild(make, state >= 0x5A ? 3 : 1);
}

MENU_AUDIO menu_audio;

uint32 sound_settings_apply(void)
{
    uint32 level;
    FUNCTION_MARKER(0x80011EC0, "GTMENU.EXE");
    sound_music_volume_set(menu_status.profile.options.music * 0x3FFF / 255);
    level = menu_status.profile.options.reverb;
    menu_audio.level = 0x3FFF;
    menu_audio.effects = (uint16)(level * 0x3FFF / 255);
    return 0;
}

void sound_workspaces_clear(void)
{
    FUNCTION_MARKER(0x80012038, "GTMENU.EXE");
    menu_audio = (MENU_AUDIO){0};
}

sint32 sample_play(const SOUND_SAMPLE *sample, sint8 *handle, sint32 note, sint32 volume, sint32 pan)
{
    FUNCTION_MARKER(0x800122EC, "GTMENU.EXE");
    MENU_VOICE_PARAMS params;
    voice_pan(&params, volume, pan);
    params.pitch = (uint16)voice_pitch((note < 0 ? sample->low : (uint32)note) << 8, sample->reference);
    params.duration = sample->duration;
    params.adsr1 = sample->adsr1;
    params.adsr2 = sample->adsr2;
    params.start = sample->start;
    params.priority = sample->priority;
    params.flags = sample->flags;
    return voice_start(handle, &params);
}

uint32 sound_effect(sint32 effect)
{
    FUNCTION_MARKER(0x800123BC, "GTMENU.EXE");

    static const struct
    {
        uint8 sample;
        sint8 note;
        uint8 gain, pan;
    } effects[] = {
        {0,  -1, 40, 64 },
        {1,  -1, 70, 64 },
        {2,  -1, 70, 64 },
        {3,  -1, 60, 64 },
        {4,  -1, 80, 64 },
        {5,  -1, 50, 64 },
        {6,  -1, 50, 64 },
        {7,  -1, 80, 64 },
        {8,  -1, 60, 0  },
        {9,  -1, 60, 127},
        {10, -1, 60, 0  },
        {11, -1, 60, 127},
    };

    if ((uint32)effect >= 12)
        game_failure("menu effect", effect);
    uint32 result = -1;
    sint32 first = effect == 8 || effect == 10 ? effect + 1 : effect;
    for (sint32 i = first; i >= effect; --i)
    {
        uint32 index = menu_audio.bank.effect_base + effects[i].sample;
        if (index >= 30)
            game_failure("menu effect sample", index);
        sint32 volume = (menu_audio.effects * effects[i].gain) >> 7;
        result = sample_play(&menu_audio.bank.samples[index], NULL, effects[i].note, volume, effects[i].pan);
    }
    return result;
}
