#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "menu_sound.h"
#include "render.h"
#include "game_services.h"
#include "xport_trace.h"
#include "psx_press.h"

void used_sell_event(const MENU_EVENT *event)
{
    MENU_BOX rectangle;
    uint32 previous;
    const char *target;
    sint32 count = 0;
    FUNCTION_MARKER(0x80026874, "GTMENU.EXE");
    if (menu_preview.selling)
        count = model_info_count_get();
    if (event->kind == 3)
    {
        scene_draw(event->ordering);
        sell_price_draw(event->ordering);
        if (!menu_preview.selling)
            return;
        rectangle = (MENU_BOX){150, 65, 458, 252};
        model_info_angle_add(5);
        color_picker_bounds_set(rectangle);
        model_preview_frame_draw();
        model_preview_draw(event->ordering, 192, 64);
    }
    else if (event->kind == 24)
    {
        if (event->buttons & 0x9000 && page_back_target())
        {
            sound_effect(3);
            garage_callback_reset();
            previous = (uint16)menu_preview.sale_page;
            menu_page.previous = menu_page.category;
            menu_page.category = (uint16)previous;
            target = page_back_target();
            menu_page_open(target);
        }
        else if (event->buttons & 0x6000)
        {
            used_sell_activate();
        }
    }
    if (menu_preview.selling && model_info_selection() >= count)
        model_info_selection_set((uint32)count - 1);
}

uint32 used_sell_begin(uint32 previous_page)
{
    CAR_SETUP *record;
    uint32 category;
    sint32 index;
    FUNCTION_MARKER(0x80026A2C, "GTMENU.EXE");
    category = menu_page.style;
    menu_preview.selling = 0;
    menu_preview.sale_page = previous_page;
    menu_handlers.active = used_sell_event;
    menu_preview.sale_make = category;
    index = current_record_index();
    if (index < 0)
        return index;
    index = current_record_index();
    record = record_address(index);
    MENU_MODEL model = menu_model_read(record->equipment[0]);
    menu_model_title(menu_preview.sale_title, sizeof(menu_preview.sale_title), &model, 0);
    menu_preview.selling = 1;
    return 1;
}

uint32 used_sell_commit(void)
{
    CAR_SETUP *record;
    uint32 base, bonus = 0;
    sint32 index;
    sint64 credits;
    FUNCTION_MARKER(0x80026B80, "GTMENU.EXE");
    credits = (sint64)(sint32)credits_get() * 100;
    if (current_record_index() < 0)
        return 0;
    index = current_record_index();
    record = record_address(index);
    index = current_record_index();
    base = garage_price(index);
    if (!base)
        return 0;
    index = record_pointer_index(record);
    if (record_matches_make(record, menu_preview.sale_make))
        bonus = base / 10;
    credits += (base >> 1) + bonus;
    if (credits > 200000000000LL)
        credits = 200000000000LL;
    credits = menu_signed_divide64(credits, 100, 0x80026C94);
    credits_set(credits);
    garage_remove(index);
    current_record_set(-1);
    menu_preview.selling = 0;
    return 1;
}

static struct
{
    sint16 rotation, timer;
    uint16 level, step;
    uint8 preview;
} car_wash;

uint32 map_return(void)
{
    MENU_EVENT_HANDLER callback;
    uint32 page;
    FUNCTION_MARKER(0x80026CD8, "GTMENU.EXE");
    callback = menu_handlers.wash;
    car_wash.preview = 0;
    menu_handlers.active = callback;
    music_stop();
    music_select(1);
    music_start();
    page = menu_page.category;
    menu_page.category = 1;
    menu_page.previous = (uint16)page;
    return menu_page_open("MAP.HTM");
}

uint32 car_wash_activate(void)
{
    CAR_SETUP *record;
    const char *action;
    sint32 index;
    sint64 credits;
    FUNCTION_MARKER(0x80026D4C, "GTMENU.EXE");
    action = menu_handlers.hovered;
    credits = (sint64)(sint32)credits_get() * 100;
    if (strcmp(action ? action : "", "CAR_WASH"))
    {
        if (strcmp(action ? action : "", "MAP.HTM"))
            return 0;
        sound_effect(5);
        map_return();
        return 1;
    }
    if (current_record_index() < 0)
    {
        sound_effect(6);
        return 0;
    }
    index = current_record_index();
    record = record_address(index);
    if (!record->rpm)
    {
        sound_effect(6);
        return 0;
    }
    if (credits < 5000)
    {
        sound_effect(6);
        confirmation_open(15, 0, menu_page.category, 2);
        return 0;
    }
    sound_effect(7);
    credits -= 5000;
    car_wash.rotation = 400;
    car_wash.timer = 225;
    credits = menu_signed_divide64(credits, 100, 0x80026E2C);
    record->rpm = (uint16)0;
    credits_set(credits);
    return 1;
}

uint32 car_wash_draw(uint8 *ordering)
{
    MENU_BOX rectangle, other;
    CAR_SETUP *record;
    sint32 index;
    FUNCTION_MARKER(0x80026EC0, "GTMENU.EXE");
    rectangle = (MENU_BOX){50, 70, 421, 366};
    other = (MENU_BOX){486, 226, 616, 356};
    if (car_wash.preview)
    {
        color_picker_bounds_set(rectangle);
        model_preview_frame_draw();
    }
    if (current_record_index() >= 0)
    {
        index = current_record_index();
        record = record_address(index);
        if (record->rpm)
        {
            return rectangle_pulse(ordering, other, 0);
        }
    }
    return rectangle_shade(ordering, other, 0x60);
}

void car_wash_event(const MENU_EVENT *event)
{
    uint32 value;
    FUNCTION_MARKER(0x80026FB0, "GTMENU.EXE");
    if (event->kind == 3)
    {
        model_info_angle_add(car_wash.rotation);
        if (car_wash.timer > 0)
        {
            if (!(car_wash.timer % 22))
                sound_effect(7);
            value = car_wash.level;
            value -= car_wash.step;
            car_wash.level = value;
            preview_control_set((sint16)value);
            --car_wash.timer;
        }
        else
        {
            car_wash.rotation = 5;
        }
        car_wash_draw(event->ordering);
        {
            scene_draw(event->ordering);
            return;
        }
    }
    if (event->kind == 24)
    {
        if (event->buttons & 0x9000)
        {
            sound_effect(3);
            {
                map_return();
                return;
            }
        }
        if (event->buttons & 0x6000)
        {
            car_wash_activate();
            return;
        }
        return;
    }
}

void car_wash_begin(void)
{
    MENU_EVENT_HANDLER callback;
    CAR_SETUP *record;
    uint32 initial, current;
    sint32 index;
    FUNCTION_MARKER(0x8002712C, "GTMENU.EXE");
    car_wash.preview = current_record_index() >= 0;
    callback = menu_handlers.active;
    car_wash.rotation = 5;
    car_wash.timer = 0;
    menu_handlers.active = car_wash_event;
    menu_handlers.wash = callback;
    index = current_record_index();
    record = record_address(index);
    if (!record)
        return;
    initial = record->rpm;
    current = record->rpm;
    car_wash.level = initial;
    car_wash.step = (sint16)initial / 225;
    preview_control_set(current);
}

uint16 font_code_encode(uint16 code)
{
    uint32 high, low, base;
    FUNCTION_MARKER(0x80034D28, "GTMENU.EXE");
    if (code == 0x2D7F)
        return 0x877F;
    high = code >> 8;
    low = code & 0xFF;
    base = (high + 33) << 7 ^ 0xA000;
    if (high & 1)
        base += 32 - (low < 0x60);
    else
        base -= 2;
    return base + low;
}

uint32 race_info_return(void)
{
    MENU_EVENT_HANDLER callback;
    uint32 category;
    const char *name;
    FUNCTION_MARKER(0x800282B0, "GTMENU.EXE");
    category = menu_preview.championship;
    callback = menu_handlers.race_info;
    menu_page.previous = menu_page.category;
    menu_page.category = (uint16)category;
    menu_handlers.active = callback;
    name = category_name_get((sint16)category);
    return menu_page_open(name);
}

void race_info_callback_restore(void)
{
    MENU_EVENT_HANDLER callback;
    FUNCTION_MARKER(0x8002830C, "GTMENU.EXE");
    callback = menu_handlers.race_info;
    menu_handlers.active = callback;
}

uint32 race_info_activate(void)
{
    FUNCTION_MARKER(0x80028328, "GTMENU.EXE");
    if (menu_handlers.hovered && !strcmp(menu_handlers.hovered, "CARSPEC_BACK"))
    {
        sound_effect(5);
        race_info_return();
        return 1;
    }
    if (ui_default_activate())
    {
        race_info_callback_restore();
        return 1;
    }
    sound_effect(6);
    return 0;
}

uint32 race_info_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x800283A8, "GTMENU.EXE");
    static const char *const tracks[] = {"AutumnRing Mini", "AutumnRing", "Grand Valley East", "Grand Valley SpeedWay", "Trial Mountain", "Deep Forest Racing Way", "High Speed Ring", "Special Stage Route 5", "Special Stage Route 11", "Clubman Stage Route 5", "Test Course", "AutumnRing Mini II", "AutumnRing II", "Grand Valley East II", "Grand Valley SpeedWay II", "Trial Mountain II", "Deep Forest Racing Way II", "High Speed Ring II", "Special Stage Route 5 II", "Special Stage Route 11 II", "Clubman Stage Route 5 II", "Test Course II"};
    const char *const places[] = {shop.pole, shop.first, shop.second, shop.third, shop.fourth, shop.fifth, shop.sixth};

    static const struct
    {
        uint16 category, count;
        uint8 tracks[6];
        uint32 prizes[8];
    } events[] = {

        {14, 3, {0, 6, 2},            {150000, 300000, 100000, 50000, 40000, 30000, 20000, 1500000}          },
        {15, 3, {1, 9, 4},            {250000, 700000, 500000, 200000, 100000, 70000, 50000, 2000000}        },
        {16, 4, {3, 5, 7, 4},         {500000, 1000000, 700000, 300000, 200000, 100000, 50000, 2500000}      },
        {17, 6, {6, 4, 3, 7, 5, 8},   {1000000, 2000000, 1000000, 500000, 300000, 200000, 100000, 5000000}   },
        {20, 5, {11, 13, 20, 16, 8},  {1000000, 5000000, 1000000, 500000, 400000, 200000, 50000, 10000000}   },
        {21, 5, {17, 14, 20, 12, 19}, {1000000, 5000000, 3000000, 2000000, 1000000, 500000, 100000, 10000000}},
        {22, 3, {11, 9, 16},          {200000, 500000, 300000, 250000, 200000, 100000, 50000, 1000000}       },
        {23, 3, {16, 2, 8},           {150000, 500000, 200000, 150000, 100000, 50000, 30000, 1000000}        },
        {24, 3, {13, 5, 14},          {150000, 500000, 200000, 150000, 100000, 50000, 30000, 1000000}        },
        {25, 3, {15, 3, 18},          {150000, 500000, 200000, 150000, 100000, 50000, 30000, 1000000}        },
        {26, 3, {6, 10, 17},          {500000, 1500000, 1000000, 500000, 200000, 100000, 50000, 3000000}     },
        {27, 5, {15, 7, 6, 13, 8},    {300000, 1000000, 700000, 500000, 200000, 100000, 50000, 2000000}      },
        {28, 5, {15, 7, 6, 13, 8},    {300000, 1000000, 700000, 500000, 200000, 100000, 50000, 2000000}      },
        {29, 5, {15, 7, 6, 13, 8},    {300000, 1000000, 700000, 500000, 200000, 100000, 50000, 2000000}      },
    };

    uint32 event = 0, index, y;
    sint32 centered;
    while (event < sizeof(events) / sizeof(events[0]) && events[event].category != menu_preview.championship)
    {
        ++event;
    }
    if (event == sizeof(events) / sizeof(events[0]))
        game_failure("championship page", menu_preview.championship);
    const uint32 *prizes = events[event].prizes;
    text_color_set(0x808080);
    text_font_set(1);
    centered = 640 - (uint32)menu_text_width_measure(1, shop.championship);
    menu_text_draw(ordering, centered / 2, 86, shop.championship);
    text_color_set(0x6580);
    text_font_set(0);
    menu_text_draw(ordering, 82, 150, shop.courses);
    text_color_set(0x808080);
    text_font_set(0);
    y = 170;
    for (index = 0; index < events[event].count; ++index)
    {
        char number[16];
        snprintf(number, sizeof(number), "%d.", (sint32)index + 1);
        menu_text_draw(ordering, 82, y, number);
        menu_text_draw(ordering, 112, y, tracks[events[event].tracks[index]]);
        y += 20;
    }
    text_color_set(0x6580);
    text_font_set(0);
    menu_text_draw(ordering, 402, 150, shop.pole_bonus);
    text_color_set(0x808080);
    text_font_set(0);
    price_draw(ordering, 602, 170, 1, prizes[0]);
    text_color_set(0x6580);
    text_font_set(0);
    menu_text_draw(ordering, 402, 190, shop.champion_bonus);
    text_color_set(0x808080);
    text_font_set(0);
    price_draw(ordering, 602, 210, 1, prizes[7]);
    text_color_set(0x6580);
    text_font_set(0);
    menu_text_draw(ordering, 402, 230, shop.race_bonus);
    y = 250;
    for (index = 1; index < 7; ++index)
    {
        text_color_set(0x808080);
        text_font_set(0);
        menu_text_draw(ordering, 402, y, places[index]);
        text_color_set(0x808080);
        text_font_set(0);
        price_draw(ordering, 602, y, 1, prizes[index]);
        y += 20;
    }
    return menu_text_draw(ordering, 0, 0, "");
}

void race_info_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x800289A4, "GTMENU.EXE");
    if (event->kind == 3)
    {
        race_info_draw(event->ordering);
        {
            scene_draw(event->ordering);
            return;
        }
    }
    if (event->kind == 24)
    {
        if (event->buttons & 0x9000)
        {
            sound_effect(3);
            {
                race_info_return();
                return;
            }
        }
        if (event->buttons & 0x6000)
        {
            race_info_activate();
            return;
        }
        return;
    }
}

uint32 race_info_open(sint16 category)
{
    MENU_EVENT_HANDLER callback;
    uint32 page;
    FUNCTION_MARKER(0x80028A4C, "GTMENU.EXE");
    callback = menu_handlers.active;
    menu_preview.championship = category;
    menu_handlers.race_info = callback;
    car_spec_filter_set(1);
    page = menu_page.category;
    menu_handlers.active = race_info_event;
    menu_page.category = 663;
    menu_page.previous = (uint16)page;
    return menu_page_open("RACE-INFO.HTM");
}

sint32 ui_selection_active(void)
{
    FUNCTION_MARKER(0x8001A8A8, "GTMENU.EXE");
    return (sint8)menu_handlers.selecting;
}

uint32 controller_event_dispatch(const PAD_STATE *input, uint32 mode)
{
    sint32 delay;
    uint32 x, y, held, direction, buttons, active = 0;
    FUNCTION_MARKER(0x80028B18, "GTMENU.EXE");
    delay = (sint8)menu_cursor.delay_frames;
    if (delay)
    {
        menu_cursor.delay_frames = delay - 1;
        return 0;
    }
    if (menu_cursor.moving)
        cursor_step();
    x = (uint16)menu_cursor.x;
    y = (uint16)menu_cursor.y;
    MENU_EVENT event = {.port = mode, .x = (uint16)x, .y = (uint16)y};
    held = input->held;
    buttons = held & 0xF0 | input->pressed & 0xF00;
    if (!menu_cursor.moving && buttons)
    {
        if (!ui_selection_active() && !mode)
        {
            direction = input_direction(buttons);
            if (cursor_move(direction) >= 0)
                sound_effect(0);
        }
        active = 1;
        event.kind = 27;
        event.buttons = held;
    }
    buttons = input->pressed;
    if (buttons)
    {
        active = 1;
        event.kind = 24;
        event.buttons = buttons;
    }
    else
    {
        buttons = input->released;
        if (buttons)
        {
            active = 1;
            event.kind = 25;
            event.buttons = buttons;
        }
        else
        {
            buttons = input->pressed;
            buttons |= input->repeated;
            if (buttons)
            {
                active = 1;
                event.kind = 26;
                event.buttons = buttons;
            }
        }
    }
    if (active)
    {
        event_callback_invoke(&event);
    }
    return active;
}

void pointer_history_store(uint32 x, uint32 y, uint32 by_field)
{
    uint32 offset;
    FUNCTION_MARKER(0x80028F94, "GTMENU.EXE");
    offset = by_field ? gpu_display_status_get() >> 31 ^ 1 : 0;
    menu_cursor.history_x[offset] = (uint16)x;
    menu_cursor.history_y[offset] = (uint16)y;
}

void pointer_frame_draw(uint8 *ordering, sint16 x, sint16 y, uint32 pointer, uint32 enabled)
{
    sint32 field = -1;
    uint32 page, slot;
    FUNCTION_MARKER(0x80028D40, "GTMENU.EXE");
    if (enabled)
        field = gpu_display_status_get() >> 31 ^ 1;
    if (!menu_cursor.visible && pointer)
    {
        pointer_background_capture(ordering, x, y, field);
        menu_cursor.saved_x[0] = menu_cursor.saved_x[1] = x;
        menu_cursor.saved_y[0] = menu_cursor.saved_y[1] = y;
        return;
    }
    if (menu_cursor.preserve)
    {
        page = menu_page.category;
        if (page != 655 && page != 659 && !ui_selection_active())
        {
            page = menu_page.category;
            if (page != 46)
            {
                if ((uint32)menu_page.category - 4 >= 2 && page != 6)
                    pointer_pulse_draw(ordering, x, y);
            }
        }
    }
    if (pointer)
        pointer_background_capture(ordering, x, y, field);
    page_widgets_draw(ordering);
    if (menu_background.visible)
        menu_background_draw(0);
    if (menu_cursor.preserve && pointer)
    {
        slot = field < 0 ? 0 : (uint32)field;
        pointer_background_restore(ordering, menu_cursor.saved_x[slot], menu_cursor.saved_y[slot], field);
    }
    else
    {
        menu_cursor.preserve = 1;
    }
    if (pointer)
    {
        slot = field < 0 ? 0 : (uint32)field;
        menu_cursor.saved_x[slot] = x;
        menu_cursor.saved_y[slot] = y;
    }
}

void navigation_owner_release(MENU_ACTION *owner)
{
    FUNCTION_MARKER(0x8002A39C, "GTMENU.EXE");
    MENU_TARGET *node = owner->head;
    while (node)
    {
        MENU_TARGET *next = node->next;
        free(node);
        node = next;
    }
    owner->head = owner->tail = NULL;
}

void layout_mode_record(const char *name, uint32 mode, MENU_BOX bounds)
{
    FUNCTION_MARKER(0x8002A504, "GTMENU.EXE");
    MENU_TARGET *record = calloc(1, sizeof(*record));
    if (!record || strlen(name) >= sizeof(record->name))
        game_failure("menu target", mode);
    strcpy(record->name, name);
    record->mode = mode;
    record->bounds = bounds;
    layout_mode_append(menu_handlers.last_action, record);
}

const char *pointer_widget_at(sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x8002AE14, "GTMENU.EXE");
    for (MENU_ACTION *owner = menu_handlers.actions; owner; owner = owner->next)
    {
        for (MENU_TARGET *record = owner->head; record; record = record->next)
        {
            if (layout_mode_contains(record, owner->origin, x, y))
                return record->name;
        }
    }
    return NULL;
}

void layout_mode_append(MENU_ACTION *owner, MENU_TARGET *record)
{
    FUNCTION_MARKER(0x8002C688, "GTMENU.EXE");
    if (!owner)
        game_failure("menu target owner", record->mode);
    if (owner->tail)
        owner->tail->next = record;
    else
        owner->head = record;
    owner->tail = record;
}

uint32 layout_mode_contains(const MENU_TARGET *record, uint32 origin, sint16 x, sint16 y)
{
    uint32 radius;
    sint32 base_x, base_y, dx, dy;
    FUNCTION_MARKER(0x8002C860, "GTMENU.EXE");
    if (record->mode == 1)
    {
        base_x = origin & 0xFFFF;
        if (x < base_x + (uint16)record->bounds.left || x >= base_x + (uint16)record->bounds.right)
            return 0;
        base_y = origin >> 16;
        if (y < base_y + (uint16)record->bounds.top)
            return 0;
        return y < base_y + (uint16)record->bounds.bottom;
    }
    if (record->mode == 2)
    {
        dx = (sint16)(x - (origin + ((uint16)record->bounds.right)));
        dy = (sint16)(y - ((origin >> 16) + ((uint16)record->bounds.bottom)));
        radius = (uint16)record->bounds.left;
        return (sint32)(radius * radius) >= (sint32)((uint32)(dx * dx) + (uint32)(dy * dy));
    }
    return 0;
}

uint32 pointer_background_capture(uint8 *ordering, sint16 x, sint16 y, sint32 field)
{
    uint8 *packet;
    uint32 row = 0, offset, value;
    FUNCTION_MARKER(0x8002AF50, "GTMENU.EXE");
    offset = field < 0 ? 0 : (uint32)field;
    do
    {
        packet = menu_frame.cursor;
        menu_frame.cursor = packet + 20;
        AddPrim(ordering, packet);
        packet[3] = (uint8)4;
        ((uint32 *)packet)[1] = 0x80000000;
        ((uint16 *)packet)[4] = x;
        if (field < 0)
        {
            ((uint16 *)packet)[5] = y;
            value = menu_cursor.background_x[offset];
            ((uint16 *)packet)[6] = (uint16)value;
            value = menu_cursor.background_y[offset];
            ((uint16 *)packet)[8] = (uint16)32;
            ((uint16 *)packet)[9] = (uint16)32;
            ((uint16 *)packet)[7] = (uint16)value;
            return 32;
        }
        ((uint16 *)packet)[5] = (uint16)((y & 0xFFFFFFFE) + row + field);
        value = menu_cursor.background_x[offset];
        ((uint16 *)packet)[6] = (uint16)value;
        value = menu_cursor.background_y[offset];
        ((uint16 *)packet)[8] = (uint16)32;
        ((uint16 *)packet)[9] = (uint16)1;
        ((uint16 *)packet)[7] = (uint16)(value + row + field);
        row += 2;
    } while (row < 34);
    return 0;
}

uint32 pointer_background_restore(uint8 *ordering, sint16 x, sint16 y, sint32 field)
{
    uint8 *packet;
    uint32 row = 0, offset, value;
    FUNCTION_MARKER(0x8002B080, "GTMENU.EXE");
    offset = field < 0 ? 0 : (uint32)field;
    do
    {
        packet = menu_frame.cursor;
        menu_frame.cursor = packet + 20;
        AddPrim(ordering, packet);
        packet[3] = (uint8)4;
        ((uint32 *)packet)[1] = 0x80000000;
        if (field < 0)
        {
            value = menu_cursor.background_x[offset];
            ((uint16 *)packet)[4] = (uint16)value;
            value = menu_cursor.background_y[offset];
            ((uint16 *)packet)[6] = x;
            ((uint16 *)packet)[7] = y;
            ((uint16 *)packet)[8] = (uint16)32;
            ((uint16 *)packet)[9] = (uint16)32;
            ((uint16 *)packet)[5] = (uint16)value;
            return 32;
        }
        value = menu_cursor.background_x[offset];
        ((uint16 *)packet)[4] = (uint16)value;
        value = menu_cursor.background_y[offset];
        ((uint16 *)packet)[6] = x;
        ((uint16 *)packet)[7] = (uint16)((y & 0xFFFFFFFE) + row + field);
        ((uint16 *)packet)[8] = (uint16)32;
        ((uint16 *)packet)[9] = (uint16)1;
        ((uint16 *)packet)[5] = (uint16)(value + row + field);
        row += 2;
    } while (row < 34);
    return 0;
}
