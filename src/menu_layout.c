#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "game_state.h"
#include "hd.h"
#include "menu_catalog.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "menu_sound.h"
#include "game_runtime.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 page_command_set(const char *command)
{
    FUNCTION_MARKER(0x80024A80, "GTMENU.EXE");
    size_t size = strlen(command + 3) + 1;
    if (size > sizeof(menu_handlers.back))
        game_failure("menu back command", (uint32)size);
    memcpy(menu_handlers.back, command + 3, size);
    menu_handlers.back_enabled = 1;
    return 1;
}

void page_command_clear(void)
{
    FUNCTION_MARKER(0x80024ADC, "GTMENU.EXE");
    menu_handlers.back_enabled = 0;
}

uint32 page_style_reset(void)
{
    uint32 x, y, right, bottom;
    FUNCTION_MARKER(0x80024C70, "GTMENU.EXE");
    menu_layout.background = 0x00808080;
    menu_layout.body_flag8_color = 128;
    menu_layout.text_color = 0;
    x = menu_defaults.left;
    y = menu_defaults.right;
    right = menu_defaults.top;
    bottom = menu_defaults.bottom;
    menu_layout.link_color = 0x00800000;
    menu_layout.body_flag32_color = 0x00800080;
    menu_layout.color = 0;
    menu_layout.flags = 0;
    menu_layout.columns = menu_layout.rows = 0;
    menu_layout.float_x = menu_layout.float_bottom = 0;
    menu_layout.left = (uint16)x;
    menu_layout.right = (uint16)y;
    menu_layout.top = (uint16)right;
    menu_layout.bottom = (uint16)bottom;
    return 0x00800000;
}

void menu_targets_prepare(void)
{
    FUNCTION_MARKER(0x80024AE8, "GTMENU.EXE");
    if (!menu_layout.hitboxes_ready)
    {
        hitboxes_build();
        cursor_nearest(320, 240);
    }
}

uint32 background_tile_draw(uint8 *ordering, uint32 tile, uint32 position, uint32 size)
{
    uint8 *packet, *mode_packet;
    uint32 vertical, horizontal, mode, palette, result;
    FUNCTION_MARKER(0x80024CE0, "GTMENU.EXE");
    vertical = (tile & 0x10) << 4;
    horizontal = (tile & 15) << 6;
    packet = menu_frame.cursor;
    menu_frame.cursor = packet + 20;
    AddPrim(ordering, packet);
    ((uint16 *)packet)[4] = (uint16)position;
    ((uint16 *)packet)[5] = (uint16)(position >> 16);
    packet[3] = (uint8)4;
    ((uint32 *)packet)[1] = 0x647F7F7F;
    packet[13] = (uint8)vertical;
    packet[12] = (uint8)((horizontal & 63) << (2 - ((uint32)8 & 7) & 31));
    palette = (uint16)menu_background.texture;
    mode_packet = menu_frame.cursor;
    ((uint16 *)packet)[8] = (uint16)size;
    ((uint16 *)packet)[9] = (uint16)(size >> 16);
    ((uint16 *)packet)[7] = (uint16)palette;
    menu_frame.cursor = mode_packet + 8;
    AddPrim(ordering, mode_packet);
    mode_packet[3] = (uint8)1;
    mode = menu_background.texture;
    mode = mode & 0xFFF0FFFF | horizontal << 10;
    mode = mode & 0xFFEFFFFF | (vertical != 0) << 20;
    menu_background.texture = mode;
    result = mode >> 16 | 0xE1000000;
    ((uint32 *)mode_packet)[1] = result;
    return result;
}

void background_mode_set(uint8 mode)
{
    FUNCTION_MARKER(0x80024FA0, "GTMENU.EXE");
    menu_background.visible = 0;
    menu_background.mode = mode;
}

void archive_image_upload(const ARCHIVE_TABLE *archive, uint32 index, uint16 x, uint16 y, uint16 width, uint16 height)
{
    FUNCTION_MARKER(0x80024FB4, "GTMENU.EXE");
    uint32 size = (uint32)width * height * 2;
    if (!size || size > 32768)
        game_failure("menu tile extent", size);
    uint8 *buffer = temp_acquire(size);
    if (archive_entry_unpack(archive, index, buffer, size) != size)
        game_failure("menu tile size", index);
    PSX_RECT rect = {(sint16)x, (sint16)y, (sint16)width, (sint16)height};
    LoadImagePSX(&rect, (uint32 *)buffer);
    DrawSync(0);
    temp_release(buffer);
}

void background_archive_load(const char *name, uint32 clut, uint32 pixels)
{
    FUNCTION_MARKER(0x80025054, "GTMENU.EXE");
    static const PSX_RECT tiles[] = {
        {0,   0,   64, 256},
        {64,  0,   64, 256},
        {128, 0,   32, 256},
        {0,   256, 64, 224},
        {64,  256, 64, 224},
        {128, 256, 32, 224},
    };
    MENU_DATA image = menu_image_read(name);
    ARCHIVE_TABLE archive = menu_directory(image.data, image.size, image.size, 7, 0x8001);
    uint32 x = pixels & 0xFFFF, y = pixels >> 16;
    uint32 clut_x = clut & 0xFFFF, clut_y = clut >> 16;
    archive_image_upload(&archive, 0, (uint16)clut_x, (uint16)clut_y, 16, 1);
    for (uint32 i = 0; i < 6; ++i)
    {
        const PSX_RECT *tile = &tiles[i];
        archive_image_upload(&archive, i + 1, (uint16)(x + tile->x), (uint16)(y + tile->y), tile->w, tile->h);
    }
    free(image.data);
    menu_background = (MENU_BACKGROUND){0};
    menu_background.visible = 1;
    menu_background.countdown = 2;
    menu_background.texture = clut_x >> 4 & 63 | (clut_y & 511) << 6 | (x >> 6 & 15) << 16 | (y >> 8 & 1) << 20 | 0x200000;
}

uint8 *menu_background_ordering(void)
{
    FUNCTION_MARKER(0x8001D95C, "GTMENU.EXE");
    return render_layers.menu_tertiary.current;
}

uint32 menu_background_draw(uint32 vertical_offset)
{
    uint8 *ordering;
    uint32 position, countdown, result = 1;
    FUNCTION_MARKER(0x800252D0, "GTMENU.EXE");
    ordering = menu_background_ordering();
    position = vertical_offset << 16;
    uint8 *start = menu_frame.cursor;
    background_tile_draw(ordering, 10, position, 0x01000100);
    background_tile_draw(ordering, 11, position | 256, 0x01000100);
    background_tile_draw(ordering, 12, position | 512, 0x01000080);
    position = (vertical_offset + 256) << 16;
    background_tile_draw(ordering, 26, position, 0x00E00100);
    background_tile_draw(ordering, 27, position | 256, 0x00E00100);
    background_tile_draw(ordering, 28, position | 512, 0x00E00080);
    hd_background_tiles(start, menu_frame.cursor);
    if (menu_background.mode == 1)
    {
        countdown = menu_background.countdown - 1;
        menu_background.countdown = (uint16)countdown;
        result = countdown << 16;
        if (!result)
            menu_background.visible = 0;
    }
    return result;
}

void navigation_owners_release(void)
{
    FUNCTION_MARKER(0x80025410, "GTMENU.EXE");
    MENU_ACTION *owner = menu_handlers.actions;
    while (owner)
    {
        MENU_ACTION *next = owner->next;
        navigation_owner_release(owner);
        free(owner);
        owner = next;
    }
    menu_handlers.actions = menu_handlers.last_action = NULL;
    menu_handlers.hovered = NULL;
}

void page_action_parse(MENU_READER *reader)
{
    FUNCTION_MARKER(0x80025574, "GTMENU.EXE");
    uint32 mode = menu_stream_byte(reader);
    uint16 count = stream_u16_read(reader);
    MENU_BOX box = {0};
    char name[64];
    if (mode == 1 && count == 4)
    {
        box.left = stream_u16_read(reader);
        box.top = stream_u16_read(reader);
        box.right = stream_u16_read(reader);
        box.bottom = stream_u16_read(reader);
    }
    else if (mode == 2 && count == 3)
    {
        box.right = stream_u16_read(reader);
        box.bottom = stream_u16_read(reader);
        box.left = stream_u16_read(reader);
    }
    else
        game_failure("menu target coordinates", mode);
    stream_string_read(reader, name, sizeof(name));
    if (name[0] == 'B' && name[1] == 'P')
    {
        if (strlen(name) < 3)
            game_failure("menu back command", 0);
        page_command_set(name);
        return;
    }
    uint32 code = page_action_code(name);
    if (code == 56)
    {
        layout_mode_record(name, mode, box);
    }
    else
    {
        MENU_RECT rect = {(uint16)box.left, (uint16)box.top, (uint16)(box.right - box.left), (uint16)(box.bottom - box.top)};
        navigation_append(code, rect);
        if (code - 1 < 10 || code == 14)
            layout_mode_record("LIST_MODE1", mode, box);
        else if (code == 11)
            layout_mode_record("LIST_MODE2", mode, box);
    }
}

uint16 stream_u16_read(MENU_READER *reader)
{
    FUNCTION_MARKER(0x8002A4DC, "GTMENU.EXE");
    uint16 low = menu_stream_byte(reader);
    return (uint16)(low | menu_stream_byte(reader) << 8);
}

uint16 stream_size_read(MENU_READER *reader)
{
    FUNCTION_MARKER(0x8002AD10, "GTMENU.EXE");
    uint16 first = menu_stream_byte(reader);
    if (!(first & 128))
        return first;
    return (uint16)((first & 127) << 8 | menu_stream_byte(reader));
}

void stream_string_read(MENU_READER *reader, char *output, uint32 capacity)
{
    FUNCTION_MARKER(0x800262C4, "GTMENU.EXE");
    uint32 size = stream_size_read(reader);
    if (size >= capacity || (size_t)(reader->end - reader->cursor) < size)
        game_failure("menu document string", size);
    memcpy(output, reader->cursor, size);
    output[size] = 0;
    reader->cursor += size;
}

void page_body_parse(MENU_READER *reader)
{
    FUNCTION_MARKER(0x80025760, "GTMENU.EXE");
    char name[64];
    if (menu_stream_byte(reader) != 2)
        game_failure("menu background flags", 0);
    stream_string_read(reader, name, sizeof(name));
    size_t length = strlen(name);
    if (length < 4 || strcmp(name + length - 4, ".slt"))
        game_failure("menu background format", 0);
    body_background_image_create(name);
}

void body_background_image_create(const char *name)
{
    FUNCTION_MARKER(0x8002A5C0, "GTMENU.EXE");
    background_archive_load(name, menu_defaults.background_clut, menu_defaults.background_pixels);
}

void page_action_text_parse(MENU_READER *reader, uint32 closing)
{
    FUNCTION_MARKER(0x80026240, "GTMENU.EXE");
    if (closing)
    {
        menu_layout.flags &= ~0x1000;
    }
    else
    {
        char name[64];
        menu_layout.flags |= 0x1000;
        stream_string_read(reader, name, sizeof(name));
        named_action_create(name);
    }
}

void named_action_create(const char *name)
{
    FUNCTION_MARKER(0x8002ACB8, "GTMENU.EXE");
    MENU_ACTION *entry = calloc(1, sizeof(*entry));
    if (!entry || strlen(name) >= sizeof(entry->name))
        game_failure("menu action", 0);
    strcpy(entry->name, name);
    named_action_insert(entry);
}

void named_action_insert(MENU_ACTION *entry)
{
    FUNCTION_MARKER(0x8002C7B4, "GTMENU.EXE");
    if (menu_handlers.last_action)
        menu_handlers.last_action->next = entry;
    else
        menu_handlers.actions = entry;
    menu_handlers.last_action = entry;
}

uint32 pointer_delay_reset(void)
{
    uint32 delay;
    FUNCTION_MARKER(0x8002651C, "GTMENU.EXE");
    delay = (uint16)menu_defaults.input_delay;
    menu_page.input_delay = (uint16)delay;
    return delay;
}

void garage_callback_reset(void)
{
    FUNCTION_MARKER(0x800265C4, "GTMENU.EXE");
    menu_preview.selling = 0;
    menu_handlers.active = model_info_actions_event;
}

sint32 record_pointer_index(const CAR_SETUP *record)
{
    sint32 count, index, result = -1;
    FUNCTION_MARKER(0x800265E4, "GTMENU.EXE");
    count = record_count_get();
    for (index = 0; index < count; ++index)
    {
        if (result > 0)
            return result;
        if (record_address(index) == record)
            result = index;
    }
    return result;
}

uint32 sell_price_draw(uint8 *ordering)
{
    char plain[32], grouped[32];
    CAR_SETUP *record;
    uint32 base, bonus = 0;
    sint64 price;
    sint32 index;
    FUNCTION_MARKER(0x80026660, "GTMENU.EXE");
    if (current_record_index() < 0)
    {
        text_color_set(0x808080);
        text_font_set(1);
        return menu_text_draw(ordering, 420, 346, "0");
    }
    index = current_record_index();
    record = record_address(index);
    index = current_record_index();
    base = garage_price(index);
    if (record_matches_make(record, menu_preview.sale_make))
        bonus = base / 10;
    price = (sint64)(base >> 1) + bonus;
    text_color_set(0x808080);
    text_font_set(1);
    price = menu_signed_divide64(price, 100, 0x80026754);
    snprintf(plain, sizeof(plain), "%lld", (long long)price);
    decimal_group(grouped, plain);
    return menu_text_draw(ordering, 420, 346, grouped);
}

uint32 used_sell_activate(void)
{
    sint32 index;
    FUNCTION_MARKER(0x800267B4, "GTMENU.EXE");
    if (menu_handlers.hovered && !strcmp(menu_handlers.hovered, "USED_SELL"))
    {
        if (current_record_index() >= 0)
        {
            index = current_record_index();
            if (garage_price(index))
            {
                sound_effect(5);
                confirmation_open(2, menu_preview.sale_title, menu_page.category, 0);
                return 1;
            }
        }
        sound_effect(6);
        return 0;
    }
    if (!ui_default_activate())
        return 0;
    garage_callback_reset();
    return 1;
}

uint32 confirmation_draw(void)
{
    char buffer[32];
    const char *text;
    MENU_BOX rectangle;
    uint8 *ordering;
    uint32 current;
    uint32 proposed;
    uint32 result = 14;
    sint32 difference;
    sint32 first_power, second_power;
    FUNCTION_MARKER(0x800203E8, "GTMENU.EXE");
    ordering = menu_ordering_get();
    text = menu_preview.confirmation.text;
    if (!menu_preview.confirmation.style)
        model_preview_draw(ordering, 192, 160);
    else if (menu_preview.confirmation.style == 1)
    {
        text_font_set(0);
        text_color_set(0x808080);
        if (text)
        {
            difference = 640u - menu_text_width_measure(0, text);
            menu_text_draw(ordering, (sint16)(difference / 2), 180, text);
        }
    }
    if (menu_preview.confirmation.compare)
    {
        current = car_power_get();
        proposed = proposed_power();
        if (current == proposed)
        {
            rectangle = (MENU_BOX){0, 274, 639, 322};
            rectangle_shade(ordering, rectangle, 255);
        }
        else
        {
            first_power = (sint32)(current * 1000) / 1014;
            second_power = (sint32)(proposed * 1000) / 1014;
            snprintf(buffer, sizeof(buffer), "%d%s", first_power, shop.hp);
            text_color_set(0x347500);
            text_font_set(1);
            menu_text_draw(ordering, 229, 288, buffer);
            snprintf(buffer, sizeof(buffer), "%d%s", second_power, shop.hp);
            text_color_set(0x8080);
            text_font_set(1);
            menu_text_draw(ordering, 352, 288, buffer);
        }
    }
    if (menu_preview.confirmation.kind == 14)
    {
        hud_current_car_draw(ordering);
        hud_credits_draw(ordering);
        result = hud_days_draw(ordering);
    }
    return result;
}

uint32 confirmation_accept(void)
{
    FUNCTION_MARKER(0x80020638, "GTMENU.EXE");
    sound_effect(5);
    return confirmation_restore();
}

uint32 confirmation_cancel(void)
{
    FUNCTION_MARKER(0x80020660, "GTMENU.EXE");
    sound_effect(3);
    return confirmation_restore();
}

uint32 hud_current_car_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x80022AFC, "GTMENU.EXE");
    sint32 index = current_record_index();
    if (index < 0)
        return index;
    const CAR_SETUP *record = record_address(index);
    text_color_set(0x808080);
    text_font_set(0);
    MENU_MODEL model = menu_model_read(record->equipment[0]);
    return menu_text_draw(ordering, 400, 416, menu_label(resource_group(13), model.title));
}

uint32 hud_credits_draw(uint8 *ordering)
{
    sint64 credits;
    FUNCTION_MARKER(0x80022A6C, "GTMENU.EXE");
    credits = (sint64)(sint32)credits_get() * 100;
    text_color_set(credits < 0 ? 0x80 : 0x8080);
    text_font_set(0);
    return price_draw(ordering, 310, 416, 1, credits);
}

uint32 hud_days_draw(uint8 *ordering)
{
    FUNCTION_MARKER(0x80022BDC, "GTMENU.EXE");
    char buffer[32];
    text_color_set(0x808080);
    text_font_set(0);
    snprintf(buffer, sizeof(buffer), shop.day, days_get());
    return menu_text_draw(ordering, 24, 416, buffer);
}

uint32 price_draw(uint8 *ordering, sint32 x, sint16 y, uint32 alignment, sint64 price)
{
    char plain[32], grouped[32];
    const char *cursor;
    uint32 position, result = 2;
    uint8 character;
    sint64 value;
    FUNCTION_MARKER(0x8001B4EC, "GTMENU.EXE");
    value = menu_signed_divide64(price, 100, 0x8001B530);
    snprintf(plain, sizeof(plain), "%lld", (long long)value);
    decimal_group(grouped, plain);
    position = x;
    if (alignment == 1)
    {
        result = text_comma_width_measure(menu_text.font, grouped);
        position -= result;
    }
    else if (alignment == 2)
    {
        result = text_comma_width_measure(menu_text.font, grouped);
        position -= (sint32)result / 2;
    }
    character = (uint8)*grouped;
    cursor = grouped;
    menu_text.primary.x = (sint16)position;
    menu_text.primary.y = y;
    menu_text.primary.offset = (sint16)0;
    menu_text.primary.link = ordering;
    while (character)
    {
        if (character == ',')
            menu_text.primary.offset = (sint16)(menu_text.primary.offset - 6);
        ++cursor;
        result = glyph_draw_numeric(character);
        character = (uint8)*cursor;
    }
    return result;
}

void confirmation_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x80020CC4, "GTMENU.EXE");
    if (event->kind == 3)
    {
        confirmation_draw();
        {
            scene_draw(event->ordering);
            return;
        }
    }
    if (event->kind != 24)
        return;
    if (event->buttons & 0x6000)
    {
        menu_confirmation_activate();
        return;
    }
}

uint32 confirmation_open(uint32 kind, const char *text, sint16 target, sint8 style)
{
    MENU_EVENT_HANDLER callback;
    uint32 category, previous;
    FUNCTION_MARKER(0x80020D4C, "GTMENU.EXE");
    menu_preview.confirmation.text = text;
    callback = menu_handlers.active;
    menu_preview.confirmation.active = 1;
    menu_handlers.active = confirmation_event;
    category = menu_page.kind;
    previous = menu_page.category;
    menu_page.category = 658;
    menu_preview.confirmation.target = target;
    menu_preview.confirmation.style = style;
    menu_preview.confirmation.kind = kind;
    menu_preview.confirmation.compare = 0;
    menu_page.kind = 0;
    menu_preview.confirmation.category = category;
    menu_handlers.confirmation = callback;
    menu_preview.confirmation.category = category;
    menu_page.previous = (uint16)previous;
    if (kind == 9)
        current_car_logo_load();
    else if (kind == 14)
    {
        previous = menu_page.category;
        menu_page.category = 659;
        menu_page.previous = (uint16)previous;
    }
    static const char *const pages[] = {"BUY-CONFIRM.HTM", "buy-parts-conf2.htm", "SELL-CONFIRM.HTM", "CHANGE.HTM", "MACHINE.HTM", "NEED-B.HTM", "NEED-A.HTM", "NEED-IA.HTM", "GET-LICENSE.HTM", "REGURATION.HTM", "", "", "", "", "save-complete.htm", "MORE-MONEY.HTM", "NEED-CHAMP.HTM", "NEED-JA.HTM", "NEED-JB.HTM", "NEED-BA.HTM", "NEED-NORMAL.HTM", "NEED-FF.HTM", "NEED-FR.HTM", "NEED-4WD.HTM", "NEED-LIGHTWEIGHT.HTM", "FALSE-RACING.HTM"};
    if (kind >= sizeof(pages) / sizeof(pages[0]))
        game_failure("confirmation page", kind);
    return menu_page_open(pages[kind]);
}
