#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_state.h"
#include "hd.h"
#include "psx_gpu.h"
#include "menu_catalog.h"
#include "menu_frames.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "menu_sound.h"
#include "menu_versus.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 model_info_open_id(uint16 id, sint32 category)
{
    FUNCTION_MARKER(0x80016C44, "GTMENU.EXE");
    MENU_MODEL offer = menu_model_read(id);
    menu_preview.item = (MENU_ITEM){.index = id, .model = id & 0xFFF, .unavailable = !offer.price};
    const char *model = (const char *)model_from_record_id(menu_preview.item.model);
    menu_preview.category = (sint16)category;
    menu_preview.active = 1;
    menu_preview.source = 0;
    menu_preview.setup = (CAR_SETUP){0};
    menu_preview.shade = (uint8)model_info_change_available(model);
    sint32 model_index = car_find(model);
    uint32 count = model_color_count_get(model_index);
    if (count > 16)
        game_failure("preview colors", count);
    const MODEL_COLORS *colors = model_color_table(model_index);
    menu_preview.setup.equipment[0] = (uint16)((id & 0xFFF) + 1);
    for (uint32 i = 0; i < count; ++i)
    {
        sint8 code = (sint8)model_color_code(i, colors);
        menu_preview.colors[i] = model_color_name_get(menu_preview.item.model + 1, code);
    }
    model_info_selection_set(id >> 12);
    settings_from_record(&menu_preview.model, &menu_preview.setup);
    model_stats_build(&menu_preview.model, &menu_preview.model_stats);
    uint16 previous = menu_page.category;
    menu_handlers.active = model_info_event;
    menu_page.category = 661;
    menu_page.previous = previous;
    model_info_page_open(category);
    model_info_bind(model, menu_preview.position, 0);
    preview_control_set(0);
    return model_logo_load(model);
}

void model_info_selection_set(sint16 selection)
{
    FUNCTION_MARKER(0x8001DBA4, "GTMENU.EXE");
    menu_preview.selection = selection;
}

const MODEL_COLORS *model_color_table(uint32 index)
{
    FUNCTION_MARKER(0x800320A8, "GTMENU.EXE");
    return color_table_entry(index);
}

sint32 model_color_index(uint32 code, const MODEL_COLORS *table)
{
    FUNCTION_MARKER(0x800320D4, "GTMENU.EXE");
    code |= 0x20;
    for (uint32 i = 0; i < table->count; ++i)
    {
        if (code == (uint32)table->entries[i].code)
            return table->entries[i].index;
    }
    return -1;
}

sint32 model_color_code(uint32 index, const MODEL_COLORS *table)
{
    FUNCTION_MARKER(0x8003212C, "GTMENU.EXE");
    for (uint32 i = 0; i < table->count; ++i)
    {
        if (index == table->entries[i].index)
            return table->entries[i].code;
    }
    return 0;
}

uint32 model_info_bind(const char *model, MENU_RECT rect, uint32 mode)
{
    FUNCTION_MARKER(0x8001DCC8, "GTMENU.EXE");
    if (rect.x & 1)
        ++rect.x;
    menu_preview.bounds = rect;
    uint32 result = model_preview_bind(model, mode);
    menu_preview.ready = 1;
    return result;
}

void preview_control_set(uint32 mode)
{
    FUNCTION_MARKER(0x8001E3B8, "GTMENU.EXE");
    menu_preview.control = mode;
}

uint32 model_info_open_garage(sint32 index, sint16 category)
{
    FUNCTION_MARKER(0x80016EB8, "GTMENU.EXE");
    const CAR_SETUP *record = record_address(index);
    uint16 id = record->equipment[0];
    menu_preview.item = (MENU_ITEM){.index = (uint16)index, .model = id & 0xFFF};
    const char *model = (const char *)model_from_record_id(menu_preview.item.model);
    menu_preview.category = category;

    menu_preview.active = 1;
    menu_preview.source = 2;
    menu_preview.shade = (uint8)model_info_change_available(model);
    sint32 model_index = car_find(model);
    uint32 count = model_color_count_get(model_index);
    if (count > 16)
        game_failure("preview colors", count);
    const MODEL_COLORS *colors = model_color_table(model_index);
    model_info_selection_set(id >> 12);
    for (uint32 i = 0; i < count; ++i)
    {
        sint8 code = (sint8)model_color_code(i, colors);
        menu_preview.colors[i] = model_color_name_get(menu_preview.item.model + 1, code);
    }
    menu_preview.setup = *record;
    ++menu_preview.setup.equipment[0];
    settings_from_record(&menu_preview.model, &menu_preview.setup);
    model_stats_build(&menu_preview.model, &menu_preview.model_stats);
    uint16 previous = menu_page.category;
    menu_handlers.active = model_info_event;
    menu_page.category = 661;
    menu_page.previous = previous;
    menu_page_open("GARAGE-CAR.HTM");
    model_info_bind(model, menu_preview.position, record->equipment[17] != 0);
    preview_control_set(record->rpm);
    return model_logo_load(model);
}

uint32 model_purchase_commit(void)
{
    const MENU_ITEM *descriptor = &menu_preview.item;
    sint32 selection;
    sint64 credits, price, remaining;
    FUNCTION_MARKER(0x800170F8, "GTMENU.EXE");
    credits = (sint64)(sint32)credits_get() * 100;
    if (descriptor->price)
        price = (sint32)descriptor->price;
    else
    {
        price = menu_model_read(descriptor->model).price;
    }
    if (credits < price)
        return 2;
    selection = model_info_selection();
    if (garage_add(descriptor, (uint8)selection))
        return 3;
    if (descriptor->price)
        price = (sint32)descriptor->price;
    else
    {
        price = menu_model_read(descriptor->model).price;
    }
    remaining = credits - price;
    credits_set((uint32)menu_signed_divide64(remaining, 100, 0x800171FC));
    if (current_record_index() >= 0)
        return 0;
    current_record_set((sint16)(record_count_get() - 1));
    return 1;
}

uint32 model_change_prepare(void)
{
    CAR_SETUP *record;
    FUNCTION_MARKER(0x80017244, "GTMENU.EXE");
    current_record_set(menu_preview.item.index);
    record = record_address(current_record_index());
    return record_special_parts_mark(record);
}

MENU_WIDGET *garage_widget_create(MENU_RECT rect)
{
    FUNCTION_MARKER(0x800172C4, "GTMENU.EXE");
    MENU_WIDGET *widget = ui_list_create(rect, primary_list(), 1);
    ui_active_list_set(widget, 0);
    if (widget->entries->head)
    {
        ui_selection_mode_set(2);
        if (menu_page.previous == 661)
            ui_selection_restore();
    }
    return widget;
}

MENU_WIDGET *ui_list_create(MENU_RECT rect, MENU_ITEMS *list, uint8 kind)
{
    FUNCTION_MARKER(0x8001A808, "GTMENU.EXE");
    MENU_WIDGET *widget = malloc(sizeof(*widget));
    if (!widget)
        game_failure("menu widget allocation", kind);
    menu_handlers.list_style = kind;
    *widget = (MENU_WIDGET){.rect = rect, .entries = list, .top = (sint16)rect.y};
    return widget;
}

uint32 ui_child_list_event(uint8 *ordering, const MENU_CONTROL *owner)
{
    return owner->widget && owner->kind != 10 ? menu_widget_draw(ordering, owner->widget) : 3;
}

MENU_WIDGET *current_car_widget_create(MENU_RECT rect)
{
    FUNCTION_MARKER(0x800173D8, "GTMENU.EXE");
    sint32 selected = current_record_index();
    MENU_WIDGET *widget = ui_list_create(rect, primary_list(), 0);
    ui_active_list_set(widget, 0);
    if (widget->entries->head)
    {
        ui_selection_mode_set(2);
        if (menu_page.previous == 661)
            ui_selection_restore();
        else if (selected >= 0)
            ui_selection_set(0, (sint16)selected);
    }
    return widget;
}

uint32 ui_selection_mode_set(uint32 mode)
{
    MENU_EVENT_HANDLER previous;
    FUNCTION_MARKER(0x8001A78C, "GTMENU.EXE");
    previous = menu_handlers.active;
    menu_handlers.active = menu_selection_event;
    menu_handlers.selection_mode = mode;
    menu_handlers.selecting = 1;
    menu_handlers.selection = previous;
    return 1;
}

void ui_selection_set(uint32 secondary, sint16 selection)
{
    FUNCTION_MARKER(0x8001A948, "GTMENU.EXE");
    ui_active_list(secondary)->selection = selection;
}

uint32 ui_selection_restore(void)
{
    FUNCTION_MARKER(0x8001A970, "GTMENU.EXE");
    menu_handlers.widgets[0]->selection = menu_handlers.selection_index;
    return menu_handlers.selection_index;
}

void menu_texture_load(const char *name, uint32 clut_position, uint32 pixel_position)
{
    FUNCTION_MARKER(0x800175E4, "GTMENU.EXE");
    MENU_DATA image = menu_image_read(name);
    MENU_READER reader = {image.data, image.data + image.size};
    menu_tim_upload(&reader, clut_position, pixel_position);
    if (reader.cursor != reader.end)
        game_failure("menu logo size", image.size);
    free(image.data);
}

void music_resources_initialize(void)
{
    FUNCTION_MARKER(0x800176B0, "GTMENU.EXE");
    resource_names_index(menu_resources.tracks, 14, 2);
    menu_resources.sequences = menu_raw_directory(3, 14, 1);
}

void resource_names_index(const char **names, uint32 count, uint32 section)
{
    FUNCTION_MARKER(0x800230D0, "GTMENU.EXE");
    ARCHIVE_SECTION part = archive_section(&menu_resources.raw, section);
    char *cursor = (char *)menu_resources.raw.data - 16 + part.offset;
    char *end = cursor + part.size;
    for (uint32 i = 0; i < count; ++i)
    {
        char *next = memchr(cursor, 10, end - cursor);
        if (!next || next == cursor)
            game_failure("menu resource name", i);
        names[i] = cursor;
        *next = 0;
        cursor = next + 1;
    }
    if (end - cursor != 1 || *cursor != 10)
        game_failure("menu resource list", section);
}

uint32 menu_initialize(void)
{
    uint32 state = 4;
    FUNCTION_MARKER(0x80017704, "GTMENU.EXE");
    menu_page.input_delay = 0;
    menu_page.timer = 0;
    menu_page.pointer_width = menu_page.pointer_height = 0;
    menu_page.clip_width = menu_page.clip_height = 0;
    menu_handlers.active = 0;
    menu_resources_load();
    render_reset();
    menu_state_reset();
    input_initialize();
    menu_handlers.active = model_info_actions_event;
    navigation_initialize();
    lists_initialize();
    if (menu_status.menu_flags & 0x10C40037)
        state = menu_status.menu_selection;
    else
        menu_status.menu_flags |= 0x10C40037;
    menu_layout.hitboxes_ready = 0;
    menu_cursor.count = 0;
    menu_page.timer = 0;
    return menu_initial_page(state);
}

void ordering_draw_current(void)
{
    FUNCTION_MARKER(0x800177F4, "GTMENU.EXE");
    text_surface_upload(text_surface_address_get());
}

uint32 menu_frame_loop(void)
{
    FUNCTION_MARKER(0x8001781C, "GTMENU.EXE");
    HD_CLOCK clock = {0};
    sint32 previous_mode = xport_hd;
    sint32 first = 1;
    do
    {
        gpu_frame_begin();
        uint32 steps = hd_clock_steps(&clock, frame_poll(), 1);
        sint32 active = xport_hd;
        for (uint32 step = 0; step < steps; ++step)
        {
            hd_begin_step(active);
            if (first)
            {
                menu_frame_begin(1);
                menu_frame_send(1);
                DrawSync(0);
                first = 0;
            }
            else
            {
                pad_poll_ports();
                menu_frame_begin(0);
                menu_frame_swap(0);
                menu_display_mask_set(1);
            }
            ordering_draw_current();
            menu_frame_send(1);
            DrawSync(0);
            hd_end_step(&menu_frame);
            clock.cursor += clock.advance;
            if (previous_mode != active)
            {
                previous_mode = active;
                clock.cursor = xport_frame();
                break;
            }
            if (menu_page.exit_flags & 0x80000000)
                break;
        }
        gpu_frame_end();
        hd_present(hd_clock_phase(&clock));
    } while (!(menu_page.exit_flags & 0x80000000));
    gpu_set_raster(1);
    frames_flush();
    DrawSync(0);
    return 0;
}

void menu_state_reset(void)
{
    uint32 x, y, width, height;
    FUNCTION_MARKER(0x800178EC, "GTMENU.EXE");
    menu_layout = (MENU_LAYOUT){0};
    x = menu_defaults.fonts[5].width;
    y = menu_defaults.fonts[5].height;
    width = menu_defaults.line_spacing;
    height = menu_defaults.glyph_offset;
    menu_cursor.count = 0;
    menu_layout.hitboxes_ready = 0;
    menu_layout.font_width = (uint16)x;
    menu_layout.font_height = (uint16)y;
    menu_layout.line_spacing = (uint16)width;
    menu_layout.glyph_offset = height;
}

void page_runtime_release(void)
{
    FUNCTION_MARKER(0x80017958, "GTMENU.EXE");
    layout_initialize();
    navigation_owners_release();
}

void hitboxes_disable(void)
{
    FUNCTION_MARKER(0x80017B40, "GTMENU.EXE");
    menu_layout.hitboxes_ready = 0;
}

uint32 press_button_draw(uint8 *ordering)
{
    sint32 available, x;
    uint32 result;
    FUNCTION_MARKER(0x80017B50, "GTMENU.EXE");
    available = 640u - menu_text_width_measure(0, "Press Button");
    x = available / 2;
    text_font_set(0);
    text_color_set(((sint32)menu_handlers.blink < 14 ? 0 : 0xFFFFFF));
    menu_text_draw(ordering, x, 360, "Press Button");
    menu_handlers.blink += 1;
    result = (sint32)menu_handlers.blink < 28;
    if (!result)
        menu_handlers.blink = 0;
    return result;
}

uint32 letterbox_draw(uint8 *ordering)
{
    MENU_BOX rectangle;
    FUNCTION_MARKER(0x80017C1C, "GTMENU.EXE");
    rectangle = (MENU_BOX){0, 0, 639, 15};
    rectangle_draw(ordering, rectangle, 0);
    rectangle = (MENU_BOX){0, 496, 639, 511};
    return rectangle_draw(ordering, rectangle, 0);
}

uint32 frames_flush(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8001BCFC, "GTMENU.EXE");
    for (index = 0; index < 2; ++index)
    {
        DrawSync(0);
        ordering_draw_current();
        frame_wait(1);
        menu_frame_send(1);
    }
    return 0;
}

uint32 hitboxes_build(void)
{
    FUNCTION_MARKER(0x80017990, "GTMENU.EXE");
    MENU_RECT *output = menu_hitbox_storage();
    uint32 count = layout_rect_count_get();
    if (count > sizeof(menu_cursor.rectangles) / sizeof(menu_cursor.rectangles[0]))
        game_failure("menu hitboxes", count);
    uint32 index = 0;
    for (MENU_ACTION *owner = menu_handlers.actions; owner; owner = owner->next)
    {
        for (MENU_TARGET *target = owner->head; target; target = target->next)
        {
            MENU_BOX box = target->bounds;
            MENU_RECT *rect = &output[index++];
            if (target->mode == 1)
            {
                *rect = (MENU_RECT){(uint16)box.left, (uint16)box.top, (uint16)(box.right - box.left), (uint16)(box.bottom - box.top)};
            }
            else if (target->mode == 2)
            {
                uint32 center = (uint16)box.right | (uint32)(uint16)box.bottom << 16;
                *rect = circle_bounds(center, (uint16)box.left);
            }
            else
                game_failure("menu hitbox mode", target->mode);
            rect->x = (uint16)(rect->x + owner->origin);
            rect->y = (uint16)(rect->y + (owner->origin >> 16));
        }
    }
    menu_layout.hitboxes_ready = 1;
    hitboxes_bind(count);
    return 1;
}

MENU_CONTROL *navigation_node_create(uint32 kind, MENU_RECT rect)
{
    FUNCTION_MARKER(0x80017CC0, "GTMENU.EXE");
    MENU_CONTROL *node = malloc(sizeof(*node));
    if (!node)
        game_failure("menu control allocation", kind);
    *node = (MENU_CONTROL){.rect = rect, .kind = kind};
    return node;
}

uint32 page_action_code(const char *page)
{
    sint8 first;
    FUNCTION_MARKER(0x80017D18, "GTMENU.EXE");
    if (!page || menu_handlers.filter_specs && !menu_compare_folded(page, "CARSPEC_2") || menu_handlers.filter_hifi && !menu_compare_folded(page, "GTF-HIFI.HTM"))
        return 0;
    if (!menu_status.language)
    {
        first = (sint8)ascii_lower((sint8)page[0]);
        if (first == 'c')
        {
            if (((sint8)ascii_lower((sint8)page[1])) == first)
            {
                if (!menu_compare_folded(page + 2, "hdegn"))
                    return 0;
                return 56;
            }
        }
    }

    static const struct
    {
        const char *name;
        uint32 code;
    } actions[] = {

        {"LIST_GARAGE",              11 },
        {"CAR_NOW",                  12 },
        {"CAR_SELECT",               13 },
        {"LIST_TRADE",               54 },
        {"CARSPEC_ENGINE",           51 },
        {"CARSPEC_PERFORM",          0  },
        {"LIST_VS1",                 52 },
        {"LIST_VS2",                 53 },
        {"LIST_CAR_TOYOTA",          1  },
        {"LIST_CAR_NISSAN",          2  },
        {"LIST_CAR_HONDA",           3  },
        {"LIST_CAR_SUBARU",          4  },
        {"LIST_CAR_MAZDA",           5  },
        {"LIST_CAR_MITSUBISHI",      6  },
        {"LIST_CAR_ASTON",           7  },
        {"LIST_CAR_TVR",             8  },
        {"LIST_CAR_CHRYSLER",        9  },
        {"LIST_CAR_CHEVROLET",       10 },
        {"TRD-MUFFLER21.HTM",        0  },
        {"MUGEN-MUFFLER21.HTM",      0  },
        {"MAZDASPEED-MUFFLER21.HTM", 0  },
        {"RALLYART-MUFFLER21.HTM",   0  },
        {"STI-MUFFLER21.HTM",        0  },
        {"NISMO-MUFFLER21.HTM",      0  },
        {"REPLAY_DEMO",              0  },
        {"GOODIES",                  664},
        {"CARINFO_PREV",             0  },
        {"CARINFO_NEXT",             0  },
    };

    for (uint32 i = 0; i < sizeof(actions) / sizeof(actions[0]); ++i)
    {
        if (!menu_compare_folded(page, actions[i].name))
            return actions[i].code;
    }
    return 56;
}

void page_widgets_draw(uint8 *ordering)
{
    MENU_CONTROL *node;
    FUNCTION_MARKER(0x80017E78, "GTMENU.EXE");
    node = menu_handlers.head;
    while (node)
    {
        if (node->kind - 1 < 10 || node->kind == 11)
            ui_child_list_event(ordering, node);
        else
        {
            if (node->kind == 54)
                menu_catalog_control_draw(ordering, node);
            else if (node->kind == 14)
                ui_child_list_event(ordering, node);
        }
        node = node->next;
    }
    if (menu_page.category == 655)
        press_button_draw(ordering);
    license_panel_pulse_draw(ordering);
    if ((uint32)menu_page.category == 19)
    {
        page_hint_draw(ordering, !menu_handlers.filter_hifi);
    }
    if ((uint32)menu_page.category == 39)
        page_hint_draw(ordering, 2);
    if ((uint32)menu_page.category - 655 >= 2)
    {
        if ((uint32)menu_page.category != 1 && (uint32)menu_page.category - 658 >= 2 && (uint32)menu_page.category != 48 && (uint32)menu_page.category != 46 && (uint32)menu_page.category != 662 && (uint32)menu_page.category - 14 >= 2 && (uint32)menu_page.category - 16 >= 2 && (uint32)menu_page.category - 34 >= 2 && (uint32)menu_page.category - 36 >= 2 && (uint32)menu_page.category != 38 && (uint32)menu_page.category - 20 >= 2 && (uint32)menu_page.category - 22 >= 2 && (uint32)menu_page.category - 24 >= 2 && (uint32)menu_page.category - 26 >= 2 && (uint32)menu_page.category - 28 >= 2 && (uint32)menu_page.category - 30 >= 2 && (uint32)menu_page.category != 32 && (uint32)menu_page.category - 41 >= 2 && (uint32)menu_page.category != 43 && (uint32)menu_page.category != 6)
        {
            hud_current_car_draw(ordering);
            hud_credits_draw(ordering);
            hud_days_draw(ordering);
        }
    }
    page_footer_draw(ordering);
    page_cursor_draw(ordering);
}

MENU_WIDGET *page_widget_create(const MENU_CONTROL *description)
{
    FUNCTION_MARKER(0x80018120, "GTMENU.EXE");
    uint32 kind = description->kind;
    MENU_RECT rect = description->rect;
    if (kind >= 1 && kind <= 10)
        return garage_widget_create(rect);
    if (kind == 11)
        return current_car_widget_create(rect);
    if (kind == 54)
        return catalog_list_create(rect);
    if (kind == 12)
        current_car_preview_bind(rect);
    if (kind == 13)
        model_info_position_set(rect);
    if (kind == 14)
        return simple_list_widget_create(rect);
    return NULL;
}

void navigation_initialize(void)
{
    FUNCTION_MARKER(0x80018278, "GTMENU.EXE");
    menu_handlers.head = NULL;
    menu_handlers.tail = NULL;
    menu_handlers.selected = NULL;
}

MENU_WIDGET *simple_list_widget_create(MENU_RECT rect)
{
    FUNCTION_MARKER(0x8001C0EC, "GTMENU.EXE");
    MENU_WIDGET *widget = ui_list_create(rect, primary_list(), 1);
    ui_active_list_set(widget, 0);
    return widget;
}

MENU_RECT circle_bounds(uint32 packed_center, uint32 radius)
{
    FUNCTION_MARKER(0x80023CC0, "GTMENU.EXE");
    uint16 diameter = (uint16)(radius * 2);
    return (MENU_RECT){(uint16)(packed_center - radius), (uint16)((packed_center >> 16) - radius), diameter, diameter};
}

void navigation_append(uint32 kind, MENU_RECT rect)
{
    FUNCTION_MARKER(0x80018290, "GTMENU.EXE");
    MENU_CONTROL *node = navigation_node_create(kind, rect);
    if (menu_handlers.tail)
        menu_handlers.tail->next = node;
    else
        menu_handlers.head = node;
    menu_handlers.tail = node;
}

void page_widgets_initialize(void)
{
    FUNCTION_MARKER(0x80018300, "GTMENU.EXE");
    for (MENU_CONTROL *node = menu_handlers.head; node; node = node->next)
    {
        node->widget = page_widget_create(node);
    }
}

void navigation_bind_pair(MENU_WIDGET *first, MENU_WIDGET *second, MENU_RECT first_rectangle, MENU_RECT second_rectangle)
{
    FUNCTION_MARKER(0x80018354, "GTMENU.EXE");
    navigation_append(page_action_code("LIST_VS1"), first_rectangle);
    navigation_append(page_action_code("LIST_VS2"), second_rectangle);
    menu_handlers.head->widget = first;
    menu_handlers.head->next->widget = second;
}

void navigation_bind_trade(MENU_WIDGET *child, MENU_RECT rect)
{
    FUNCTION_MARKER(0x800183FC, "GTMENU.EXE");
    navigation_append(page_action_code("LIST_TRADE"), rect);
    menu_handlers.head->widget = child;
}

void navigation_nodes_clear(void)
{
    FUNCTION_MARKER(0x80018450, "GTMENU.EXE");
    MENU_CONTROL *node = menu_handlers.head;
    while (node)
    {
        MENU_CONTROL *next = node->next;
        if (node->widget)
            menu_widget_release(node->widget);
        free(node);
        node = next;
    }
    navigation_initialize();
}

uint32 navigation_select_point(uint16 x, uint32 y)
{
    FUNCTION_MARKER(0x800184FC, "GTMENU.EXE");
    MENU_CONTROL *node = menu_handlers.head;
    while (node && !rectangle_contains_point(node->rect, x, (sint16)y))
    {
        node = node->next;
    }
    navigation_selection_set(node);
    return node != NULL;
}

void navigation_selection_set(MENU_CONTROL *node)
{
    FUNCTION_MARKER(0x8001858C, "GTMENU.EXE");
    menu_handlers.selected = node;
}

MENU_CONTROL *navigation_selection(void)
{
    FUNCTION_MARKER(0x8001859C, "GTMENU.EXE");
    return menu_handlers.selected;
}

uint32 rectangle_contains_point(MENU_RECT rect, sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x80023D0C, "GTMENU.EXE");
    return (uint32)(x - (sint16)rect.x) < (uint32)(sint16)rect.width && (uint32)(y - (sint16)rect.y) < (uint32)(sint16)rect.height;
}

uint32 navigation_input(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x800185AC, "GTMENU.EXE");
    if (!(event->buttons & 0xF0))
        navigation_selection();
    return 0;
}

void car_spec_filter_set(uint8 enabled)
{
    FUNCTION_MARKER(0x80018600, "GTMENU.EXE");
    menu_handlers.filter_specs = enabled;
}

void hifi_filter_set(uint8 enabled)
{
    FUNCTION_MARKER(0x8001860C, "GTMENU.EXE");
    menu_handlers.filter_hifi = enabled;
}
