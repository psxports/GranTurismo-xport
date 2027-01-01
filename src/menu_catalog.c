#include <string.h>
#include <stdlib.h>

#include "menu_catalog.h"
#include "game_state.h"
#include "menu_resources.h"
#include "menu_session.h"

sint32 menu_secondary_enabled(void)
{
    FUNCTION_MARKER(0x80024440, "GTMENU.EXE");
    return (sint8)menu_cursor.secondary;
}

uint32 menu_selection_highlight(uint8 *ordering, sint32 x, uint32 y, uint32 width, uint32 slow)
{
    MENU_BOX rectangle;
    uint32 step, value;
    FUNCTION_MARKER(0x80024930, "GTMENU.EXE");
    if (x >= 641 || y >= 481)
        return 0;
    if (slow)
    {
        const double factor = 2.5;
        sint32 direction;
        direction = menu_cursor.highlight_direction;
        XASSERT(factor == 2.5 && (direction == 1 || direction == -1));
        step = (sint32)((double)direction * factor);
    }
    else
        step = menu_cursor.highlight_direction * 5;
    rectangle = (MENU_BOX){x, y, x + width - 1, y + 29};
    rectangle_draw(ordering, rectangle, (uint8)menu_cursor.highlight);
    value = menu_cursor.highlight + ((sint16)step);
    menu_cursor.highlight = value;
    if ((sint32)value >= 129)
    {
        menu_cursor.highlight_direction = 0xFFFFFFFF;
        menu_cursor.highlight = 128;
    }
    if ((sint32)menu_cursor.highlight < 0)
    {
        menu_cursor.highlight_direction = 1;
        menu_cursor.highlight = 0;
    }
    return 1;
}

uint32 menu_row_separator_draw(uint8 *ordering, uint32 x, uint32 y, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x80019D38, "GTMENU.EXE");
    uint32 bottom = (y + height) << 16;
    uint32 vertices[2] = {(uint16)x | bottom, (uint16)(x + width) | bottom};
    return line_packet(ordering, vertices, 0x606060);
}

uint32 menu_car_row_draw(uint8 *ordering, sint32 x, uint32 y, uint32 width, const MENU_ITEM *node)
{
    char title[64];
    uint32 price, result;
    sint32 mode;
    FUNCTION_MARKER(0x80019D8C, "GTMENU.EXE");
    MENU_MODEL model = menu_model_read(node->model);
    mode = (sint8)menu_handlers.list_style;
    if (mode == 1)
    {
        price = node->price;
        if (!price)
            price = model.price;
    }
    else if (mode == 2)
    {
        price = installed_parts_value(catalog_record_address(node->index));
        price += catalog_price(node->index);
    }
    else
        price = 0;
    result = y < 481;
    if (x >= 641 || !result)
        return result;
    menu_model_title(title, sizeof(title), &model, 1);
    text_color_set(0x808080);
    text_font_set(0);
    menu_text_draw(ordering, (uint32)x + 8, y + 6, title);
    if (menu_handlers.list_style)
        price_draw(ordering, x + (uint32)(sint16)width - 8, y + 6, 1, (sint32)price);
    return menu_row_separator_draw(ordering, x, y, ((sint16)width), 30);
}

uint32 menu_part_row_draw(uint8 *ordering, sint32 x, uint32 y, uint32 width, const MENU_ITEM *node)
{
    const char *caption;
    FUNCTION_MARKER(0x80019FA8, "GTMENU.EXE");
    if (x >= 641 || y >= 481)
        return 0;
    text_color_set(0x808080);
    text_font_set(0);
    MENU_PART part = {node->category, node->index};
    caption = part_caption(part, 0);
    menu_text_draw(ordering, (uint32)x + 8, y + 6, caption);
    if (menu_handlers.list_style)
    {
        price_draw(ordering, x + (uint32)(sint16)width - 8, y + 6, 1, part_adjustment_value(part));
    }
    return menu_row_separator_draw(ordering, x, y, ((sint16)width), 30);
}

uint32 menu_list_draw(uint8 *ordering, MENU_WIDGET *owner)
{
    MENU_BOX rectangle;
    const MENU_ITEM *node;
    uint32 position, size, row, index;
    sint32 x, selected_bottom, top, bottom, text_width, center_x, center_y;
    FUNCTION_MARKER(0x8001A0BC, "GTMENU.EXE");
    position = owner->rect.x | (uint32)owner->rect.y << 16;
    size = owner->rect.width | (uint32)owner->rect.height << 16;
    selected_bottom = owner->top + 30 * owner->selection;
    x = (sint16)position;
    rectangle = (MENU_BOX){owner->rect.x, owner->rect.y, owner->rect.x + owner->rect.width - 1, owner->rect.y + 1};
    rectangle_draw(ordering, rectangle, 0x8080);
    rectangle = (MENU_BOX){owner->rect.x, owner->rect.y, owner->rect.x + 1, owner->rect.y + owner->rect.height - 1};
    rectangle_draw(ordering, rectangle, 0x8080);
    rectangle = (MENU_BOX){owner->rect.x + owner->rect.width, owner->rect.y, owner->rect.x + owner->rect.width + 1, owner->rect.y + owner->rect.height + 1};
    rectangle_draw(ordering, rectangle, 0x8080);
    selected_bottom += 30;
    rectangle = (MENU_BOX){owner->rect.x, owner->rect.y + owner->rect.height, owner->rect.x + owner->rect.width - 1, owner->rect.y + owner->rect.height + 1};
    rectangle_draw(ordering, rectangle, 0x8080);
    clip_rectangle(ordering, (MENU_RECT){0, 0, 639, 479});
    top = (sint16)(position >> 16);
    bottom = top + (sint16)(size >> 16);
    if (bottom < selected_bottom)
    {
        owner->top = (sint16)((uint32)((uint16)owner->top) - (selected_bottom - bottom));
    }
    else if (selected_bottom - 30 < top)
    {
        owner->top = (sint16)((uint32)((uint16)owner->top) + (top - (selected_bottom - 30)));
    }
    node = owner->entries->head;
    row = owner->top;
    index = 0;
    if (node)
    {
        do
        {
            if (!node->kind)
                menu_car_row_draw(ordering, x, row, size, node);
            else if ((uint32)node->kind == 1)
                menu_part_row_draw(ordering, x, row, size, node);
            if ((sint8)menu_handlers.selecting && index == (uint32)owner->selection)
            {
                menu_selection_highlight(ordering, x + 2, row + 1, size, menu_secondary_enabled());
            }
            row += 30;
            node = node->next;
            x = (sint16)position;
            ++index;
        } while (node);
    }
    else
    {
        text_width = menu_text_width_measure(1, shop.none);
        center_x = (sint32)(((sint16)owner->rect.width) - (uint32)text_width) / 2;
        center_x += ((sint16)owner->rect.x);
        center_y = (sint16)owner->rect.y + (sint16)owner->rect.height / 2 - 20;
        text_color_set(0x808080);
        text_font_set(1);
        menu_text_draw(ordering, center_x, center_y, shop.none);
    }
    return clip_rectangle(ordering, owner->rect);
}

void menu_selection_restore(void)
{
    MENU_EVENT_HANDLER previous;
    FUNCTION_MARKER(0x80019D18, "GTMENU.EXE");
    previous = menu_handlers.selection;
    menu_handlers.selecting = 0;
    menu_handlers.active = previous;
}

void menu_selection_event(const MENU_EVENT *event)
{
    MENU_WIDGET *owner;
    uint32 value, page;
    sint32 selected;
    FUNCTION_MARKER(0x8001A488, "GTMENU.EXE");
    page = (sint16)menu_handlers.widgets[0]->rect.height / 30;
    if (event->kind != 24 && event->kind != 26)
    {
        if (event->kind == 3)
        {
            scene_draw(event->ordering);
            return;
        }
        return;
    }
    if (event->buttons & 0xF0)
    {
        if (event->buttons & 0x10)
        {
            owner = menu_handlers.widgets[0];
            selected = owner->selection;
            if (selected <= 0)
            {
                sound_effect(6);
                return;
            }
            owner->selection = (sint16)(selected - 1);
            {
                sound_effect(0);
                return;
            }
        }
        if (event->buttons & 0x40)
        {
            owner = menu_handlers.widgets[0];
            selected = owner->selection;
            if (selected >= (sint32)(owner->entries->count - 1))
            {
                sound_effect(6);
                return;
            }
            owner->selection = (sint16)(selected + 1);
            {
                sound_effect(0);
                return;
            }
        }
        if (event->buttons & 0x80 && (sint8)menu_handlers.selection_mode == 2)
        {
            sound_effect(0);
            {
                menu_selection_restore();
                return;
            }
        }
        return;
    }
    if (event->buttons & 0xA00)
    {
        owner = menu_handlers.widgets[0];
        value = (uint16)owner->selection + page;
        owner->selection = (sint16)value;
        if (((sint16)value) < (sint32)owner->entries->count)
        {
            sound_effect(0);
            return;
        }
        sound_effect(6);
        owner = menu_handlers.widgets[0];
        owner->selection = (sint16)((uint16)owner->entries->count - 1);
        return;
    }
    if (event->buttons & 0x500)
    {
        owner = menu_handlers.widgets[0];
        value = (uint16)owner->selection - page;
        owner->selection = (sint16)value;
        if ((sint16)value >= 0)
        {
            sound_effect(0);
            return;
        }
        sound_effect(6);
        owner = menu_handlers.widgets[0];
        owner->selection = (sint16)0;
        return;
    }
    if (event->buttons & 0x9000)
    {
        if ((sint8)menu_handlers.selection_mode == 2)
        {
            sound_effect(3);
            menu_selection_restore();
            page_transition_prepare(page_back_target());
            menu_page_open(page_back_target());
            return;
        }
        sound_effect(3);
        {
            menu_selection_restore();
            return;
        }
    }
    if (!(event->buttons & 0x6000))
        return;
    menu_selection_restore();
    owner = menu_handlers.widgets[0];
    selected = owner->selection;
    menu_handlers.selection_index = owner->selection;
    {
        car_detail_open(selected);
        return;
    }
}

void menu_selection_set_active(uint8 active)
{
    FUNCTION_MARKER(0x8001A8B8, "GTMENU.EXE");
    menu_handlers.selecting = active;
}

uint32 menu_confirmation_activate(void)
{
    MENU_EVENT_HANDLER callback;
    const char *action, *page;
    uint32 status;
    sint32 sound;
    uint32 previous;
    FUNCTION_MARKER(0x80020688, "GTMENU.EXE");
    action = menu_handlers.hovered;
    if (!strcmp(action ? action : "", "SELL_OK"))
    {
        sound_effect(5);
        if (!used_sell_commit())
        {
            sound = 6;
            goto play_sound;
        }
        page = "SELL.HTM";
        sound = 10;
        goto confirmation_page;
    }
    if (!strcmp(action ? action : "", "BUY_OK"))
    {
        if (!menu_preview.confirmation.style)
        {
            status = model_purchase_commit();
            switch (status)
            {
                case 0:
                    page = "BUY-CAR-CONF.HTM";
                    goto purchase_confirmation;
                case 1:
                    page = "BUY.HTM";
                    goto purchase_confirmation;
                case 2:
                    page = "MORE-MONEY.HTM";
                    goto rejected_page;
                case 3:
                    page = "MORE-LAND.HTM";
                    goto rejected_page;
                default:
                    return 0;
            }
        }
        if (menu_preview.confirmation.style != 1)
            return 0;
        status = parts_purchase_commit();
        if (!status)
        {
            page = "BUY-PARTS-CONF.HTM";
            goto purchase_confirmation;
        }
        if (status == 1)
        {
            page = "BUY.HTM";
            goto purchase_confirmation;
        }
        goto parts_error;
    }
    if (!strcmp(action ? action : "", "DO_OK"))
    {
        status = parts_purchase_commit();
        if (status > 1)
            goto parts_error;
        sound_effect(5);
        menu_preview.confirmation.compare = 1;
        page = "puton2.HTM";
        sound = 8;
        goto confirmation_page;
    }
    if (!strcmp(action ? action : "", "OK"))
    {
        sound_effect(5);
        music_fade_in(5000);
        if (menu_preview.confirmation.compare)
        {
            parts_baseline_update(record_address(current_record_index()));
        }
        confirmation_restore();
        return 0;
    }
    if (!strcmp(action ? action : "", "CANCEL"))
    {
        sound_effect(3);
        music_fade_in(5000);
        menu_preview.confirmation.compare = 0;
        confirmation_restore();
        return 0;
    }
    if (!strcmp(action ? action : "", "BUY_CHANGE_OK"))
    {
        sound_effect(5);
        music_fade_in(5000);
        menu_preview.confirmation.compare = 0;
        current_record_set(record_count_get() - 1);
        page = "CHANGE.HTM";
        goto change_page;
    }
    if (!strcmp(action ? action : "", "BUY_PUTON_OK"))
    {
        sound_effect(5);
        music_fade_in(5000);
        menu_preview.confirmation.compare = 1;
        selected_part_equip(record_address(current_record_index()));
        page = "puton.htm";
        goto change_page;
    }
    if (!strcmp(action ? action : "", "POOR_OK") || !strcmp(action ? action : "", "LAND_OK"))
    {
        confirmation_cancel();
        return 0;
    }
    if (!strcmp(action ? action : "", "ALREADY_OK"))
    {
        confirmation_accept();
        return 0;
    }
    if (!strcmp(action ? action : "", "MACHINE_OK") || !strcmp(action ? action : "", "NEED_B_OK") || !strcmp(action ? action : "", "NEED_A_OK") || !strcmp(action ? action : "", "NEED_IA_OK") || !strcmp(action ? action : "", "GET_LICENSE_OK") || !strcmp(action ? action : "", "REGURATION_OK"))
    {
        confirmation_cancel();
        return 0;
    }
    if (!strcmp(action ? action : "", "ALREADYOFRACE_OK") || !strncmp(action ? action : "", "NEEDST", 6) || !strcmp(action ? action : "", "NEED_CHAMP"))
    {
        confirmation_accept();
        return 0;
    }
    if (!strcmp(action ? action : "", "SAVEDONE_OK"))
    {
        sound_effect(5);
        callback = menu_handlers.confirmation;
        previous = menu_page.category;
        menu_preview.confirmation.active = 0;
        menu_page.category = 3;
        menu_handlers.active = callback;
        menu_page.previous = (uint16)previous;
        menu_page_open("LOADSAVE.HTM");
        return 0;
    }
    if (menu_preview.confirmation.kind == 14)
        return 0;
    sound = 6;
    goto play_sound;

parts_error:
    switch (status)
    {
        case 2:
            page = "MORE-MONEY.HTM";
            break;
        case 4:
            page = "NEEDST1.HTM";
            break;
        case 5:
            page = "NEEDST2.HTM";
            break;
        case 6:
            page = "NEEDST3.HTM";
            break;
        case 7:
            page = "ALREADYOFRACE.HTM";
            break;
        case 8:
            page = "ALREADY.HTM";
            break;
        default:
            return 0;
    }
rejected_page:
    sound_effect(6);
    menu_page_open(page);
    return 0;

purchase_confirmation:
    sound_effect(5);
    sound = 8;
confirmation_page:
    menu_page_open(page);
    music_stop();
play_sound:
    sound_effect(sound);
    return 0;

change_page:
    previous = menu_page.category;
    menu_page.category = 658;
    menu_page.previous = (uint16)previous;
    menu_page_open(page);
    return 0;
}

void menu_catalog_widget_draw(uint8 *ordering, const MENU_CONTROL *owner)
{
    FUNCTION_MARKER(0x80013C88, "GTMENU.EXE");
    if (owner->widget)
        menu_widget_draw(ordering, owner->widget);
}

void menu_catalog_control_draw(uint8 *ordering, const MENU_CONTROL *owner)
{
    FUNCTION_MARKER(0x80014014, "GTMENU.EXE");
    menu_catalog_widget_draw(ordering, owner);
}

void menu_widget_release(MENU_WIDGET *widget)
{
    FUNCTION_MARKER(0x8001A888, "GTMENU.EXE");
    for (uint32 i = 0; i < 2; ++i)
    {
        if (menu_handlers.widgets[i] == widget)
            menu_handlers.widgets[i] = NULL;
    }
    free(widget);
}

const MENU_LOGO *menu_logo_lookup(const char *make, uint32 alternate)
{
    static const MENU_LOGO standard[] = {
        {"tm2v", 10, 5  },
        {"tm2s", 10, 5  },
        {"tsoo", 13, -46},
        {"tsor", 13, -45},
        {"tson", 13, -45},
        {"nr02", 7,  -33},
        {"nr32", 9,  -33},
        {"nr33", 13, -43},
        {"nv33", 13, -33},
        {"nq14", 13, -44},
        {"ns14", 13, -44},
        {"nq23", 9,  -23},
        {"ns23", 9,  -23},
        {"nq13", 6,  -23},
        {"ns13", 6,  -23},
        {"npro", 8,  -28},
        {"npri", 13, -27},
        {"n180", 12, -28},
        {"nplo", 9,  -28},
        {"mgoo", 10, 0  },
        {"mgot", 10, 0  },
        {"mgto", 13, 0  },
        {"mgtt", 13, 0  },
        {"mgtm", 13, 0  },
        {"mftr", 12, -3 },
        {"mfto", 12, -18},
        {"mmgo", 10, -33},
        {"hnsx", 8,  -8 },
        {"hnsr", 10, -49},
        {"hpre", 9,  -12},
        {"hprv", 9,  -40},
        {"hdel", 10, -25},
        {"hder", 10, -25},
        {"hcvo", 11, -21},
        {"hcfo", 11, -21},
        {"an16", 7,  -49},
        {"av16", 8,  -49},
        {"as16", 10, -49},
        {"afo7", 9,  -48},
        {"slgn", 11, 1  },
        {"slgw", 11, 1  },
        {"sipa", 14, -11},
        {"sipb", 14, 15 },
        {"sipc", 14, 15 },
        {"sipd", 14, 15 },
        {"sipz", 12, 41 },
        {"sips", 13, 23 },
        {"sipw", 12, 41 },
        {"sipt", 13, 23 },
        {"ccrv", 14, -42},
        {"ccrc", 14, -42},
        {"cc67", 17, -6 },
        {"c-67", 17, -6 },
        {"arod", 16, -49},
        {"a-od", 16, -49},
    };
    static const MENU_LOGO localized[] = {
        {"hnsx", 9,  -8 },
        {"hnsr", 11, -8 },
        {"hpre", 11, -12},
        {"hprv", 12, -31},
        {"hdel", 11, -14},
        {"hder", 11, -14},
        {"hcvo", 11, -49},
        {"hcfo", 11, -49},
        {"hcrx", 9,  -10},
        {"h-rx", 9,  -10},
    };
    const MENU_LOGO *entries = alternate ? localized : standard;
    uint32 count = alternate ? sizeof(localized) / sizeof(*localized) : sizeof(standard) / sizeof(*standard);
    for (uint32 i = 0; i < count; ++i)
    {
        if (!strcmp(make, entries[i].key))
            return &entries[i];
    }
    return NULL;
}

void menu_catalog_dispatch(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x80014808, "GTMENU.EXE");
    if (trade_menu.dialog.delay)
    {
        return;
    }
    switch (trade_menu.dialog.mode)
    {
        case 3:
            catalog_input(event);
            break;
        case 4:
            input_dispatch(event, catalog_selection_move, catalog_purchase_accept, catalog_purchase_cancel);
            break;
        case 5:
        case 6:
            input_dispatch(event, catalog_selection_move, catalog_return_accept, menu_back);
            break;
        case 7:
            catalog_message_input(event);
            break;
        default:
            break;
    }
}

uint32 menu_trade_page(uint32 state)
{
    FUNCTION_MARKER(0x80014920, "GTMENU.EXE");
    static const char *const pages[] = {"trade.htm", "trade.htm", "trade-loading.htm", "trade-info.htm", "trade-buy-conf.htm", "trade-buy.htm", "trade-money.htm", "trade-full.htm", "trade-nocard.htm", "trade-cardbreak.htm", "trade-unformat.htm", "trade-error.htm", "trade-incorrectdata.htm", "trade-nodata.htm", "trade-nocar.htm"};
    static const MENU_BOX buttons[][2] = {
        {{139, 286, 261, 391}, {357, 282, 491, 392}},
        {{257, 288, 369, 388}, {257, 288, 369, 388}},
    };
    if (state >= sizeof(pages) / sizeof(pages[0]))
        game_failure("trade page", state);
    trade_menu.dialog.mode = (sint16)state;
    trade_menu.dialog.buttons[0] = buttons[state == 8][0];
    trade_menu.dialog.buttons[1] = buttons[state == 8][1];
    trade_menu.dialog.selection = 0;
    trade_menu.dialog.delay = 4;
    return menu_page_open(pages[state]);
}

void menu_catalog_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x8001499C, "GTMENU.EXE");
    menu_catalog_dispatch(event);
    {
        catalog_draw_event(event);
        return;
    }
}

uint32 menu_widget_draw(uint8 *ordering, MENU_WIDGET *node)
{
    FUNCTION_MARKER(0x8001A7C8, "GTMENU.EXE");
    return menu_list_draw(ordering, node);
}

/* GTMENU.EXE 80017298 */
/* GTMENU.EXE 800173AC */
uint32 menu_category_cars_rebuild(sint8 make, sint8 kind)
{
    return car_list_rebuild(make, kind);
}
