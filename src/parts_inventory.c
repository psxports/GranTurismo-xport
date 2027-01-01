#include <stdio.h>
#include <string.h>

#include "game_state.h"
#include "xport_trace.h"
#include "game_services.h"

uint32 menu_settings_mask(const PART_OPTION *table, sint32 count)
{
    FUNCTION_MARKER(0x8004A9B8, "GTMAIN.EXE");
    return menu_settings_mask_context(table, count, &race_roster.setup[0]);
}

uint32 menu_settings_mask_context(const PART_OPTION *table, sint32 count, const CAR_SETUP *context)
{
    uint32 car = context->equipment[0] & 0xFFF, mask = 0;
    sint32 index;
    FUNCTION_MARKER(0x8004A9C0, "GTMAIN.EXE");
    if (count <= 0)
        return mask;
    for (index = 0; index < count; ++index, ++table)
    {
        uint32 kind = table->category, variant = 1;
        sint32 limit;
        limit = parts_count_get(kind);
        if (limit > 0)
        {
            for (;;)
            {
                if (parts_record_matches_car(car, kind, variant))
                {
                    mask |= 1u << (count & 31u);
                    break;
                }
                ++variant;
                if (limit < (sint32)variant)
                    break;
            }
        }
        mask = (sint32)mask >> 1;
    }
    return mask;
}

/* GTMAIN.EXE 8004ACB8 */
/* GTOS.EXE 8002865C */
sint32 menu_parts_check(const CAR_SETUP *target, const CAR_SETUP *current, const CAREER *career)
{
    static const uint8 fields[6] = {30, 34, 4, 12, 16, 24};
    uint32 target_number, current_number, i;
    sint32 result, equal = 1;
    printf("    -- parts check --\n");
    target_number = target->equipment[0];
    current_number = current->equipment[0];
    printf("\tcurrent car num <%d>    target car <%d>\n", (int)(current_number & 4095), (int)(target_number & 4095));
    if ((current->equipment[0] & 4095u) != (target->equipment[0] & 4095u))
        return -1;
    for (uint32 group = 0; group < 4; ++group)
    {
        const PART_GROUP *section = &part_groups[group];
        for (i = 0; i < section->count; ++i)
        {
            result = menu_part_check(target, section->options[i].category, current, career);
            if (result)
                return result;
        }
    }
    for (i = 0; i < 6; ++i)
    {
        if ((uint32)target->equipment[fields[i] / 2] != (uint32)current->equipment[fields[i] / 2])
            equal = 0;
    }
    return equal ? 0 : -2;
}

static uint32 part_equipment_fit(uint32 car, sint32 type, uint32 item)
{
    return parts_record_matches_car(car, type, item);
}

/* GTMAIN.EXE 8004ABA0 */
/* GTOS.EXE 80028544 */
sint32 part_inventory_check(const CAR_SETUP *target, sint32 part_type, const CAR_SETUP *context, const CAREER *career)
{
    const uint8 *bits;
    uint32 offset, item, index, available;
    if (context->reserved && part_type != 34)
        return 0;
    offset = part_setting_offset_get(part_type);
    item = target->equipment[offset / 2];
    if (!item)
        return 0;
    bits = parts_inventory_flags_get(part_type, career);
    if (item > parts_count_get(part_type))
        return -2;
    index = item - 1;
    available = bits[index >> 3] & 1u << (index & 7);
    printf("\t    check a parts : type %d --- <%d> :", part_type, (int)item);
    if (!available)
    {
        printf(" no item\n");
        return -2;
    }
    if (!part_equipment_fit(context->equipment[0] & 4095, part_type, item))
    {
        printf(" can't equipment!!! \n");
        return -3;
    }
    printf("\n");
    return 0;
}

static void selection_centered_text(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity)
{
    parts_caption_draw(ordering, text, x, y, intensity);
}

/* GTMAIN.EXE 80045718 */
uint32 parts_group_draw(uint8 *ordering, sint32 x, sint32 y, sint32 selection_style, sint32 intensity)
{
    sint32 half = intensity >> 1, category, index;
    const char *name;
    PIT_DROPDOWN *descriptor;
    FUNCTION_MARKER(0x80045718, "GTMAIN.EXE");
    text_flags_set(1);
    text_font(0);
    race_text_color_set(menu_palette_color_get(7, half));
    const char *model = resource_name_get(((sint16)race_session.players[0].car_id));
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x + 24u, y + 40u, model, 0, 0);
    category = parts_menu.equip.selected;
    race_text_color_set(menu_gray((uint8)half));
    text_flags_set(2);
    text_font(2);
    menu_category_draw(ordering, &parts_menu.equip, x + 32u, y + 56u, selection_style, intensity, ((sint8)parts_menu.phase) == 0);
    descriptor = parts_dropdown(category);
    menu_dropdown_draw(ordering, descriptor, x + 64u, y + 56u, selection_style, intensity, ((sint8)parts_menu.phase));
    if (parts_menu.phase)
    {
        index = descriptor->selected;
        if ((uint32)index >= part_groups[category].count)
            game_failure("parts group label", (uint32)index);
        name = part_groups[category].options[index].label;
    }
    else
    {
        name = pit_strings.equipped;
    }
    selection_centered_text(ordering, name, x, y, intensity);
    return 0;
}

static sint32 parts_list_add(sint32 a, sint32 b)
{
    return a + (uint32)b;
}

static void parts_list_value_draw(uint8 *ordering, sint32 x, sint32 y, uint32 value)
{
    parts_availability_draw(ordering, x, y, value);
}

static void parts_list_detail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, const ENGINE_SUMMARY *summary, sint32 text_intensity, sint32 first_x, sint32 first_y, sint32 second_x, sint32 second_y, uint32 first_flags, uint32 second_flags)
{
    parts_detail_draw(ordering, x, y, intensity, &parts_menu.peaks, summary, text_intensity, first_x, first_y, second_x, second_y, first_flags, second_flags);
}

static void parts_list_sprite(uint8 *ordering, uint32 xy, uint32 texture, uint32 size, uint32 color)
{
    packet_sprite_draw(ordering, xy, texture, size, color);
}

static void parts_list_caption(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity)
{
    parts_caption_draw(ordering, text, x, y, intensity);
}

/* GTMAIN.EXE 80045CF0 */
uint32 parts_list_draw(uint8 *ordering, sint32 x, sint32 y, uint32 carried_argument, sint32 intensity)
{
    MENU_LAYOUT_ROWS output;
    sint32 extent = menu_list_extent(&race_selectors.parts);
    sint32 list_x, list_y, shade = intensity >> 1;
    uint32 category = parts_menu.part_type, color, xy;
    const char *text;
    if (category == 27 || category == 35)
    {
        list_x = parts_list_add(x, 120);
        list_y = y - (extent - 126u);
    }
    else
    {
        list_x = parts_list_add(x, 160);
        list_y = y - ((extent >> 1) - 112u);
    }
    menu_descriptor_draw(ordering, &race_selectors.parts, list_x, list_y, intensity, &output);
    category = parts_menu.part_type;
    if (category == 34)
    {
        uint32 i;
        text_font(2);
        for (i = 0; i < 9; ++i)
        {
            uint32 brightness = output.brightness[i];
            uint32 value;
            sint32 row_y;
            race_text_color_set(menu_gray((uint8)brightness));
            value = race_selectors.parts.rows[i].style;
            row_y = output.y[i];
            parts_list_value_draw(ordering, parts_list_add(x, 152), row_y, value);
        }
    }
    else if (category == 27 || category == 35)
    {
        if (category == 27)
            shade = 0;
        shade >>= 2;
        if (parts_menu.pending < 0)
        {
            sint32 selected = race_selectors.parts.selected;
            if ((uint32)selected >= (uint32)parts_menu.preview_count)
                game_failure("parts preview selection", (uint32)selected);
            uint32 empty = !parts_menu.preview_enabled[selected];
            parts_list_detail_draw(ordering, parts_list_add(x, 176), parts_list_add(y, 80), intensity, &parts_menu.current, intensity >> 2, parts_list_add(x, 140), parts_list_add(y, 138), parts_list_add(x, 140), parts_list_add(y, 166), 1, empty);
            if (!empty)
            {
                parts_list_detail_draw(ordering, parts_list_add(x, 176), parts_list_add(y, 80), intensity, &parts_menu.previews[selected], intensity, parts_list_add(x, 140), parts_list_add(y, 138), parts_list_add(x, 140), parts_list_add(y, 166), 0, 1);
            }
        }
    }
    color = (uint8)shade;
    color |= color << 8 | color << 16 | 0x03000000;

    static const struct
    {
        uint8 page;
        uint32 size, texture;
    } icons[12] = {
        {23, 0x00500050, 0x7C1C0000},
        {23, 0x00500050, 0x7C1C0050},
        {23, 0x00500050, 0x7C1C00A0},
        {23, 0x00500050, 0x7C1C5000},
        {23, 0x00500050, 0x7C1C5050},
        {23, 0x00500050, 0x7C1C50A0},
        {23, 0x00500050, 0x7C1CA000},
        {23, 0x00500050, 0x7C1CA050},
        {23, 0x00500050, 0x7C1CA0A0},
        {24, 0x00500050, 0x7C1C0000},
        {24, 0x00500050, 0x7C1C0050},
        {24, 0x00500050, 0x7C1C00A0},
    };

    uint32 icon = parts_menu.option_mode;
    if (icon >= 12)
        game_failure("parts icon", icon);
    xy = x + 180u & 65535;
    xy |= (y + 80u) << 16;
    parts_list_sprite(ordering, xy, icons[icon].texture, icons[icon].size, color);
    packet_page_set(ordering, ((sint8)(icons[icon].page | 32)) | 512);
    {
        sint32 selected = race_selectors.parts.selected;
        if ((uint32)selected >= parts_menu.part_count)
            game_failure("parts caption", selected);
        text = parts_menu.part_names[selected];
    }
    parts_list_caption(ordering, text, x, y, intensity);
    return 0;
}

/* GTMAIN.EXE 80046F6C */
/* GTOS.EXE 8001F6C4 */
uint32 menu_saved_entry_delete(SAVED_SETUP *entries, sint32 index)
{
    if ((uint32)index >= 120)
        return 0;
    for (sint32 i = index; i < 119; ++i)
    {
        entries[i] = entries[i + 1];
    }
    entries[119].active = 0;
    return 0;
}

/* GTMAIN.EXE 8004AB30 */
void part_install(sint32 category, uint16 part)
{
    CAR_SETUP *setup = &race_roster.setup[0];
    setup->equipment[part_setting_offset_get(category) / 2] = part;
    if (category == 27)
        setup->equipment[22] = 0;
    if (category == 35)
        setup->equipment[14] = 0;
}

/* GTMAIN.EXE 8004AB98 */
/* GTOS.EXE 8002853C */
sint32 menu_part_check(const CAR_SETUP *target, sint32 part_type, const CAR_SETUP *current, const CAREER *career)
{
    return part_inventory_check(target, part_type, current, career);
}

uint32 saved_setting_restore(const SAVED_SETUP *entries, sint32 index)
{
    FUNCTION_MARKER(0x80047168, "GTMAIN.EXE");
    if ((uint32)index >= 120)
        return 0;
    race_roster.setup[0] = entries[index].setup;
    printf("====================== setting %d loaded =========================\n", index);
    return 1;
}

uint32 settings_checksum_publish(SETTINGS_FILE *data)
{
    FUNCTION_MARKER(0x80047260, "GTMAIN.EXE");
    data->checksum = data_checksum((const uint8 *)data, 14432);
    return data->checksum;
}

sint32 settings_checksum_validate(const SETTINGS_FILE *data)
{
    FUNCTION_MARKER(0x8004728C, "GTMAIN.EXE");
    return data->checksum == data_checksum((const uint8 *)data, 14432) ? 0 : -1;
}

uint32 parts_category_names_update(sint32 group)
{
    uint32 count, category, offset, part, index;
    sint32 kind;
    FUNCTION_MARKER(0x8004AE44, "GTMAIN.EXE");
    const PART_GROUP *section = &part_groups[group];
    count = section->count;
    if (!count)
        return (uint32)group * 4;
    for (index = 0; index < count; ++index)
    {
        category = section->options[index].category;
        offset = part_setting_offset_get(category);
        PIT_ROW *row = &parts_menu.equip.groups[group].rows[index];
        part = race_roster.setup[0].equipment[offset / 2];
        const PART_OPTION *option = &section->options[index];
        if (!part)
            row->text = parts_menu.masks[group] >> index & 1 ? option->rows[0].text : "----";
        else
        {
            kind = parts_kind(category, part);
            if ((uint32)(kind + 1) >= option->count)
                game_failure("equipped part kind", kind);
            row->text = option->rows[kind + 1].text;
        }
    }
    return 0;
}

uint32 parts_all_names_update(void)
{
    sint32 group;
    FUNCTION_MARKER(0x8004AF94, "GTMAIN.EXE");
    for (group = 0; group < 4; ++group)
    {
        parts_category_names_update(group);
    }
    return 0;
}

uint32 parts_available_build_context(VERTICAL_ROW *descriptors, sint32 count, uint32 category, const CAR_SETUP *context)
{
    const uint8 *inventory;
    uint32 car, offset, found = 0, result = 0;
    sint32 index, available, kind, slot;
    FUNCTION_MARKER(0x8004AFD4, "GTMAIN.EXE");
    static const uint8 slot_order[9] = {0, 4, 2, 3, 1, 8, 6, 7, 5};
    if ((uint32)count > 9)
        game_failure("parts list size", (uint32)count);
    parts_menu.item_count = (uint8)count;
    car = context->equipment[0] & 0xFFF;
    for (index = 0; index < count; ++index)
    {
        VERTICAL_ROW *address = &descriptors[index];
        address->flags |= 0x40;
        parts_menu.items[index] = 0;
    }
    descriptors->flags &= 0x3F;
    if (context->reserved)
    {
        printf("special model : disable 0\n");
        descriptors->flags |= 0x40;
    }
    inventory = parts_inventory_flags_get(category, &race_status.profile.career);
    available = parts_count_get(category);
    for (index = 1; index <= available; ++index)
    {
        found = parts_record_matches_car(car, category, index);
        if (found)
            break;
    }
    if (!found)
    {
        printf("not exist : disable 0\n");
        result = descriptors->flags | 0x40;
        descriptors->flags = result;
    }
    for (index = 1; index <= available; ++index)
    {
        offset = (uint32)index - 1;
        if ((uint32)inventory[offset >> 3] & 1u << (offset & 7))
        {
            kind = parts_kind(category, index);
            slot = kind + 1;
            if (parts_record_matches_car(context->equipment[0] & 0xFFF, category, index))
            {
                printf("ENABLE  number<%-3.3d> type<%d> name<%s>\n", index, kind, "test");
                if (slot < count && slot > 0)
                {
                    if (category == 34)
                        slot = slot_order[slot];
                    VERTICAL_ROW *address = &descriptors[slot];
                    parts_menu.items[slot] = (uint16)index;
                    address->flags &= 0x3F;
                }
            }
            else
            {
                printf("        number<%-3.3d> type<%d> name<%s>\n", index, kind, "");
            }
        }
        result = 1;
    }
    return result;
}
