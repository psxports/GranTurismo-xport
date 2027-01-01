#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "psx_gte.h"
#include "menu_models.h"
#include "game_state.h"
#include "menu_catalog.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "menu_versus.h"
#include "polygon_clipping.h"
#include "game_services.h"
#include "xport_trace.h"

const char *menu_car_file(void)
{
    FUNCTION_MARKER(0x80032E54, "GTMENU.EXE");
    return menu_setting("car.file");
}

ARCHIVE_TABLE menu_model_directory_load(const char *path, uint8 *buffer, uint32 capacity)
{
    FUNCTION_MARKER(0x80032EAC, "GTMENU.EXE");
    return menu_archive_open(path, buffer, capacity);
}

static uint32 projection_asr(uint32 value, uint32 shift)
{
    shift &= 31;
    if (!shift)
        return value;
    return value >> shift | ((value & 0x80000000) ? (~0u << (32 - shift)) : 0u);
}

uint32 menu_projection_prepare(SCENE_VIEW *view)
{
    FUNCTION_MARKER(0x80032EEC, "GTMENU.EXE");
    menu_projection_scale(view);
    return view_rectangle_prepare(view);
}

uint32 menu_projection_scale(SCENE_VIEW *context)
{
    FUNCTION_MARKER(0x80036EC8, "GTMENU.EXE");
    uint32 right = (uint16)context->right, left = (uint16)context->left;
    uint32 bottom = (uint16)context->bottom, top = (uint16)context->top;
    sint32 numerator, divisor, quotient;
    uint32 depth, result;
    sint64 product;
    context->width = right - left;
    context->height = bottom - top;
    menu_projection_horizontal(context);
    menu_projection_vertical(context);
    numerator = context->distance * 8192;
    divisor = context->width;
    if (!divisor)
        arithmetic_failure(7);
    if (divisor == -1 && numerator == -2147483647 - 1)
        arithmetic_failure(6);
    quotient = numerator / divisor;
    product = (sint64)quotient * quotient;
    depth = (uint16)context->distance;
    context->far_z = 0x7FFF;
    context->near_z = projection_asr((sint16)depth, 1) + 1;
    context->scale = quotient;
    context->scale_squared = product >> 12;
    /* preserve LZCS and LZCR through the existing shared runtime */
    xport_gte_write_data(30, quotient);
    result = 31 - xport_gte_read_data(31);
    context->scale_exponent = result;
    return result;
}

void menu_model_section_load(const char *path, const ARCHIVE_TABLE *table, uint32 section, uint8 *output, uint32 capacity)
{
    FUNCTION_MARKER(0x80036BE0, "GTMENU.EXE");
    menu_archive_read(path, table, section, output, capacity);
}

uint32 menu_mesh_clipped_draw(const CAR_MESH *model)
{
    uint32 result = 0;
    FUNCTION_MARKER(0x800397D0, "GTMENU.EXE");
    result = clipped_model_triangles(model, result, 0);
    result = clipped_model_quads(model, result, 0);
    result = clipped_model_triangles(model, result, 1);
    result = clipped_model_quads(model, result, 1);
    result = clipped_model_triangles(model, result, 2);
    result = clipped_model_quads(model, result, 2);
    result = clipped_model_triangles(model, result, 3);
    return clipped_model_quads(model, result, 3);
}

uint32 menu_projection_horizontal(SCENE_VIEW *context)
{
    sint16 vector[2], depth;
    sint32 right;
    FUNCTION_MARKER(0x8003EDC0, "GTMENU.EXE");
    right = context->right;
    depth = context->distance;
    right = right - context->center_x + context->margin_x;
    vector[0] = (sint16)(context->left - context->center_x - context->margin_x);
    vector[1] = depth;
    menu_vector_normalize(vector, vector);

    context->horizontal.v[1] = 0;
    context->horizontal.v[0] = vector[1];
    context->horizontal.v[2] = -vector[0];
    vector[0] = (sint16)right;
    vector[1] = depth;
    menu_vector_normalize(vector, vector);

    context->horizontal.v[4] = 0;
    context->horizontal.v[6] = 0;
    context->horizontal.v[7] = 0;
    context->horizontal.v[8] = 4096;
    context->horizontal.v[3] = -vector[1];
    context->horizontal.v[5] = vector[0];
    return 4096;
}

uint32 menu_projection_vertical(SCENE_VIEW *context)
{
    sint16 vector[2], depth;
    sint32 bottom;
    FUNCTION_MARKER(0x8003EE84, "GTMENU.EXE");
    bottom = context->bottom;
    depth = context->distance;
    bottom = bottom - context->center_y + context->margin_y;
    vector[0] = (sint16)(context->top - context->center_y - context->margin_y);
    vector[1] = depth;
    menu_vector_normalize(vector, vector);

    context->vertical.v[0] = 0;
    context->vertical.v[1] = vector[1];
    context->vertical.v[2] = -vector[0];
    vector[0] = (sint16)bottom;
    vector[1] = depth;
    menu_vector_normalize(vector, vector);

    context->vertical.v[3] = 0;
    context->vertical.v[6] = 0;
    context->vertical.v[7] = 0;
    context->vertical.v[8] = 0xF000;
    context->vertical.v[4] = -vector[1];
    context->vertical.v[5] = vector[0];
    return 0xFFFFF000;
}

uint32 menu_vector_normalize(sint16 output[2], const sint16 input[2])
{
    sint32 x, y;
    uint32 length = 0;
    FUNCTION_MARKER(0x80040550, "GTMENU.EXE");
    x = input[0];
    y = input[1];
    if (x || y)
    {
        sint32 ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
        sint32 maximum = ax >= ay ? ax : ay, numerator, divisor;
        while (maximum < 4096)
        {
            maximum *= 2;
            x *= 2;
            y *= 2;
        }
        length = fixed_sqrt(x * (uint32)x + y * (uint32)y, 0);
        divisor = length;
        numerator = x * 4096;
        if (!divisor)
        {
            arithmetic_failure(7);
        }
        if (divisor == -1 && numerator == -2147483647 - 1)
        {
            arithmetic_failure(6);
        }
        x = numerator / divisor;
        numerator = y * 4096;
        if (!divisor)
        {
            arithmetic_failure(7);
        }
        if (divisor == -1 && numerator == -2147483647 - 1)
        {
            arithmetic_failure(6);
        }
        y = numerator / divisor;
    }
    output[0] = (sint16)x;
    output[1] = (sint16)y;
    return length;
}

sint32 page_category_set(const char *page)
{
    uint32 previous, value;
    sint32 category;
    FUNCTION_MARKER(0x80015BA8, "GTMENU.EXE");
    if (!page)
        return 664;
    if (!menu_compare_folded(page, "TITLE.HTM"))
        category = 655;
    else if (!menu_compare_folded(page, "GAMEMODE.HTM"))
        category = 656;
    else if (!strcmp(page, "NAMEENTRY.htm"))
        category = 657;
    else if (!menu_compare_folded(page, "used_confirm.htm") || !menu_compare_folded(page, "collection_con.htm") || !menu_compare_folded(page, "deal_confirm.htm") || !menu_compare_folded(page, "delete_con.htm") || !menu_compare_folded(page, "garage_con.htm") || !menu_compare_folded(page, "load_con.htm"))
        category = 658;
    else if (!strcmp(page, "NAMEENTRY.htm"))
        category = 657;
    else if (!menu_compare_folded(page, "save_con.htm") || !menu_compare_folded(page, "nis_brake_con.htm") || !menu_compare_folded(page, "nis_con_cashier.htm") || !menu_compare_folded(page, "nis_con_cashier2.htm") || !menu_compare_folded(page, "theater_del_con.htm") || !menu_compare_folded(page, "toy_sp_confirm.htm") || !menu_compare_folded(page, "used_confirm.htm"))
        category = 658;
    else
    {
        category = menu_route_category(page);
    }
    previous = menu_page.category;
    menu_page.category = (uint16)category;
    menu_page.previous = (uint16)previous;
    value = category_kind(category);
    menu_page.kind = (uint16)value;
    value = category_style(category);
    menu_page.style = (uint16)value;
    return category;
}

uint32 model_info_page_open(sint32 category)
{
    const char *page;
    FUNCTION_MARKER(0x80015E48, "GTMENU.EXE");
    switch (category)
    {
        case 50:
        case 53:
            page = "TOYOTA-SPECIAL.HTM";
            break;
        case 51:
        case 52:
            page = "TOYOTA-NEW-INFO.HTM";
            break;
        case 54:
        case 57:
            page = "NISSAN-SPECIAL.HTM";
            break;
        case 55:
        case 56:
            page = "NISSAN-NEW-INFO.HTM";
            break;
        case 58:
        case 61:
            page = "HONDA-SPECIAL.HTM";
            break;
        case 59:
        case 60:
            page = "HONDA-NEW-INFO.HTM";
            break;
        case 62:
        case 65:
            page = "SUBARU-SPECIAL.HTM";
            break;
        case 63:
        case 64:
            page = "SUBARU-NEW-INFO.HTM";
            break;
        case 66:
        case 69:
            page = "MAZDA-SPECIAL.HTM";
            break;
        case 67:
        case 68:
            page = "MAZDA-NEW-INFO.HTM";
            break;
        case 70:
        case 73:
            page = "MITSUBISHI-SPECIAL.HTM";
            break;
        case 71:
        case 72:
            page = "MITSUBISHI-NEW-INFO.HTM";
            break;
        case 74:
        case 77:
            page = "ASTON-SPECIAL.HTM";
            break;
        case 75:
        case 76:
            page = "ASTON-NEW-INFO.HTM";
            break;
        case 78:
        case 81:
            page = "TVR-SPECIAL.HTM";
            break;
        case 79:
        case 80:
            page = "TVR-NEW-INFO.HTM";
            break;
        case 82:
        case 85:
            page = "CHRYSLER-SPECIAL.HTM";
            break;
        case 83:
        case 84:
            page = "CHRYSLER-NEW-INFO.HTM";
            break;
        case 86:
        case 89:
            page = "CHEVROLET-SPECIAL.HTM";
            break;
        case 87:
        case 88:
            page = "CHEVROLET-NEW-INFO.HTM";
            break;
        case 90:
            page = "TOYOTA-USED-INFO.HTM";
            break;
        case 91:
            page = "NISSAN-USED-INFO.HTM";
            break;
        case 92:
            page = "HONDA-USED-INFO.HTM";
            break;
        case 93:
            page = "SUBARU-USED-INFO.HTM";
            break;
        case 94:
            page = "MAZDA-USED-INFO.HTM";
            break;
        case 95:
            page = "MITSUBISHI-USED-INFO.HTM";
            break;
        case 96:
            page = "ASTON-USED-INFO.HTM";
            break;
        case 97:
            page = "TVR-USED-INFO.HTM";
            break;
        case 98:
            page = "CHRYSLER-USED-INFO.HTM";
            break;
        case 99:
            page = "CHEVROLET-USED-INFO.HTM";
            break;
        case 110:
            page = "GARAGE-CAR.HTM";
            break;
        default:
            page = category_name_get(category);
            break;
    }
    return menu_page_open(page);
}

uint32 model_info_draw(void)
{
    char buffer[128];
    MENU_BOX rectangle;
    uint8 *ordering;
    uint32 result;
    sint32 x, value;
    FUNCTION_MARKER(0x80016010, "GTMENU.EXE");
    ordering = menu_ordering_get();
    const char *units = menu_status.language ? "kg" : "lb";
    MENU_MODEL model = menu_model_read(menu_preview.item.model);
    text_color_set(0x808080);
    text_font_set(0);
    if (!menu_preview.setup.equipment[17])
    {
        uint16 selection = (uint16)model_info_selection();
        if (selection >= 16)
            game_failure("preview selection", selection);
        const char *color = menu_preview.colors[selection];
        menu_text_draw(ordering, 128, 98, color ? color : "");
    }
    if (menu_preview.item.unavailable)
    {
        rectangle = (MENU_BOX){521, 298, 612, 389};
        rectangle_shade(ordering, rectangle, 96);
    }
    else if ((sint8)menu_preview.source != 2)
    {
        if ((sint32)menu_preview.blink < 27)
            text_color_set(128);
        else
            text_color_set(32896);
        text_font_set(0);
        menu_text_draw(ordering, 108, 276, shop.price);
        x = (uint32)menu_text_width_measure(0, shop.price) + 124;
        price_draw(ordering, x, 276, 0, (menu_preview.item.price ? (sint64)(sint32)menu_preview.item.price : (sint64)model.price));
    }
    text_color_set(0x808080);
    text_font_set(1);
    static const char *const drives[] = {"FR", "FF", "4WD", "MR", "RR"};
    snprintf(buffer, sizeof(buffer), "%s %s", shop.drivetrain, drives[model.base.drivetrain]);
    menu_text_draw(ordering, 108, 306, buffer);
    if (menu_preview.source < 2)
        value = model.power;
    else
        value = menu_preview.model_stats.peak_power;
    value = power_display_value(value);
    snprintf(buffer, sizeof(buffer), "%d%s", value, shop.hp);
    menu_text_draw(ordering, 108, 336, buffer);
    if (menu_preview.source < 2)
        value = (uint16)model.base.mass;
    else
        value = menu_preview.model.mass;
    value = mass_display_value(value);
    snprintf(buffer, sizeof(buffer), "%d%s\n", value, units);
    menu_text_draw(ordering, 108, 366, buffer);
    if ((uint32)menu_preview.source - 1 < 2)
    {
        rectangle = (MENU_BOX){480, 60, 613, 91};
        rectangle_shade(ordering, rectangle, 255);
    }
    if (!(sint8)menu_preview.source)
    {
        rectangle = (MENU_BOX){98, 219, 185, 266};
        if (model_info_count_get() < 2)
            rectangle_shade(ordering, rectangle, 96);
        else
            rectangle_pulse(ordering, rectangle, 0);
    }
    model_preview_draw(ordering, 352, 240);
    menu_preview.blink += 1;
    result = (sint32)menu_preview.blink < 56;
    if (!result)
        menu_preview.blink = 0;
    return result;
}

uint32 model_info_close(void)
{
    uint32 category, previous;
    const char *page;
    FUNCTION_MARKER(0x80016480, "GTMENU.EXE");
    category = (uint16)menu_preview.category;
    menu_handlers.active = model_info_actions_event;
    previous = menu_page.category;
    menu_preview.active = 0;
    menu_page.previous = (uint16)previous;
    menu_page.category = (uint16)category;
    menu_page.previous = 661;
    page = category_name_get((sint16)category);
    return menu_page_open(page);
}

void model_info_callback_restore(void)
{
    FUNCTION_MARKER(0x800164F0, "GTMENU.EXE");
    menu_preview.active = 0;
    menu_handlers.active = model_info_actions_event;
}

uint8 *menu_ordering_get(void)
{
    FUNCTION_MARKER(0x8001D93C, "GTMENU.EXE");
    return render_layers.menu_primary.current;
}

sint32 model_info_selection(void)
{
    FUNCTION_MARKER(0x8001DB94, "GTMENU.EXE");
    return menu_preview.selection;
}

sint32 model_info_count_get(void)
{
    FUNCTION_MARKER(0x8001DBB0, "GTMENU.EXE");
    return model_color_count_get(menu_preview.loaded);
}

uint32 model_color_count_get(uint32 index)
{
    FUNCTION_MARKER(0x80032078, "GTMENU.EXE");
    return color_table_entry(index)->count;
}

const MODEL_COLORS *color_table_entry(uint32 index)
{
    FUNCTION_MARKER(0x80035E0C, "GTMENU.EXE");
    return &catalog_model(index)->colors;
}

sint32 selected_color_get(void)
{
    FUNCTION_MARKER(0x8001C1D4, "GTMENU.EXE");
    return (sint8)menu_preview.alternate_color;
}

uint32 model_info_activate(void)
{
    const char *action;
    uint32 selection;
    FUNCTION_MARKER(0x80016510, "GTMENU.EXE");
    action = menu_handlers.hovered;
    selection = model_info_selection();
    if (!action)
        return 0;
    if (!strcmp(action ? action : "", "CARINFO_COLOR_NEXT"))
    {
        if (model_info_count_get() < 2)
        {
            sound_effect(6);
            return 0;
        }
        sound_effect(5);
        model_color_next();
        menu_preview.setup.equipment[0] = (uint16)(menu_preview.setup.equipment[0] & 0xFFF | selection << 12);
        return 1;
    }
    if (!strcmp(action ? action : "", "CARINFO_NEXT") || !strcmp(action ? action : "", "CARINFO_PREV"))
        return 0;
    if (!strcmp(action ? action : "", "CARINFO_BACK"))
    {
        sound_effect(5);
        model_info_close();
        return 1;
    }
    if (!strcmp(action ? action : "", "CARINFO_MORE"))
    {
        sound_effect(5);
        model_more_open(&menu_preview.setup, menu_preview.category, 0);
        return 1;
    }
    if (!strcmp(action ? action : "", "CARINFO_SPEC"))
    {
        sound_effect(5);
        model_spec_open(&menu_preview.setup, menu_preview.category, ((uint8)menu_preview.source < 2 ? 0 : 2));
        return 1;
    }
    if (!strcmp(action ? action : "", "CARINFO_BUY"))
    {
        if (menu_preview.item.unavailable)
            sound_effect(6);
        else
        {
            sound_effect(5);
            confirmation_open(0, "", menu_preview.category, 0);
        }
        return 1;
    }
    if (!strcmp(action ? action : "", "CARINFO_CHANGE"))
    {
        sound_effect(5);
        model_change_prepare();
        confirmation_open(3, "", menu_preview.category, 0);
        return 1;
    }
    model_info_callback_restore();
    return ui_default_activate() != 0;
}

void model_info_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x800167DC, "GTMENU.EXE");
    if (event->kind == 3)
    {
        model_info_angle_add(5);
        model_info_frame_draw(event->ordering);
        hud_current_car_draw(event->ordering);
        hud_credits_draw(event->ordering);
        hud_days_draw(event->ordering);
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
            model_info_close();
            return;
        }
    }
    if (event->buttons & 0x6000)
    {
        model_info_activate();
        return;
    }
}

uint32 model_info_position_set(MENU_RECT rect)
{
    FUNCTION_MARKER(0x800168B8, "GTMENU.EXE");
    menu_preview.position = rect;
    return rect.x | (uint32)rect.y << 16;
}

uint32 model_info_frame_draw(uint8 *ordering)
{
    MENU_BOX rectangle, other;
    uint32 result;
    FUNCTION_MARKER(0x800168E8, "GTMENU.EXE");
    rectangle = (MENU_BOX){150, 55, 458, 242};
    other = (MENU_BOX){448, 322, 517, 391};
    model_info_draw();
    color_picker_bounds_set(rectangle);
    model_preview_frame_draw();
    result = ((sint8)menu_preview.shade);
    if (result)
        result = rectangle_shade(ordering, other, 96);
    return result;
}

uint32 model_info_change_available(const char *model)
{
    uint32 category;
    FUNCTION_MARKER(0x800169AC, "GTMENU.EXE");
    category = menu_page.category;
    if (model_has_more_info(model))
        return 0;
    switch (category)
    {
        case 50:
        case 54:
        case 62:
        case 70:
        case 58:
        case 66:
            return 0;
        default:
            return 1;
    }
}

uint32 color_picker_bounds_set(MENU_BOX rectangle)
{
    FUNCTION_MARKER(0x8001DB60, "GTMENU.EXE");
    menu_preview.bounds = (MENU_RECT){(uint16)rectangle.left, (uint16)rectangle.top, (uint16)rectangle.right, (uint16)rectangle.bottom};
    return menu_preview.bounds.height;
}

uint32 model_has_more_info(const char *model)
{
    FUNCTION_MARKER(0x80020194, "GTMENU.EXE");
    if (model[4] == 'r' || model[1] == '-')
        return 0;
    return 1;
}

uint32 model_info_angle_add(uint32 delta)
{
    uint32 result;
    FUNCTION_MARKER(0x8001DB44, "GTMENU.EXE");
    result = menu_preview.yaw + delta;
    menu_preview.yaw = result;
    return result;
}

void model_color_next(void)
{
    sint32 count;
    FUNCTION_MARKER(0x8001DC6C, "GTMENU.EXE");
    count = model_color_count_get(menu_preview.loaded);
    menu_preview.selection += 1;
    if (menu_preview.selection >= count)
        menu_preview.selection = 0;
}

uint32 model_info_open_node(const MENU_ITEM *node, sint32 category)
{
    FUNCTION_MARKER(0x80016A20, "GTMENU.EXE");
    menu_preview.item = *node;
    menu_preview.item.next = NULL;
    const char *model = (const char *)model_from_record_id(menu_preview.item.model);
    menu_preview.category = (sint16)category;
    menu_preview.active = 1;
    menu_preview.source = 1;
    menu_preview.setup = (CAR_SETUP){0};
    menu_preview.shade = (uint8)model_info_change_available(model);
    sint32 model_index = car_find(model);
    uint32 count = model_color_count_get(model_index);
    if (count > 16)
        game_failure("preview colors", count);
    const MODEL_COLORS *colors = model_color_table(model_index);
    sint32 selection = model_color_index(menu_preview.item.color, colors);
    if (selection < 0 || selection >= (sint32)count)
        selection = 0;
    model_info_selection_set((sint16)selection);
    menu_preview.setup.equipment[0] = (uint16)(menu_preview.item.index + 1 | (uint32)selection << 12);
    for (uint32 i = 0; i < count; ++i)
    {
        sint8 code = (sint8)model_color_code(i, colors);
        menu_preview.colors[i] = model_color_name_get(menu_preview.item.model + 1, code);
    }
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
