#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game_state.h"
#include "menu_frames.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "menu_versus.h"
#include "game_runtime.h"
#include "game_services.h"
#include "xport_trace.h"

MENU_PAGE menu_page;
MENU_BACKGROUND menu_background;

uint8 menu_stream_byte(MENU_READER *reader)
{
    if (reader->cursor >= reader->end)
        game_failure("menu document end", 0);
    return *reader->cursor++;
}

MENU_DEFAULTS menu_defaults;
MENU_LAYOUT menu_layout;

uint32 text_surface_state_clear(TEXT_SURFACE *state)
{
    FUNCTION_MARKER(0x80034B5C, "GTMENU.EXE");
    memset(state, 0, sizeof(*state));
    state->color = 0x808080;
    state->colors = 15;
    return 15;
}

/* GTMENU.EXE 80034B9C */
/* GTMAIN.EXE 80070FDC */
/* GTOS.EXE 8002BD9C */
uint32 text_surface_bind(TEXT_SURFACE *state, const PSX_RECT *rectangle)
{
    uint32 x = (uint16)rectangle->x, y = (uint16)rectangle->y;
    uint32 width = (uint16)rectangle->w & 0xFFFE;
    if (width != 64 || rectangle->h != 128 && rectangle->h != 256)
        game_failure("menu text area", width);
    state->area = *rectangle;
    state->x = state->y = 0;
    state->right = (sint16)(width * 4);
    state->bottom = rectangle->h;
    state->pitch = (sint16)(width >> 1);
    state->page = state->page & 0xFFE0FFFF | (x >> 6 & 15) << 16 | (y >> 8 & 1) << 20;
    return width * 4;
}

uint32 render_mode_set(uint8 mode)
{
    FUNCTION_MARKER(0x8003491C, "GTMENU.EXE");
    return display_mode_init(mode, &menu_frame, 1);
}

void renderer_reset(void)
{
    FUNCTION_MARKER(0x80034B34, "GTMENU.EXE");
    ResetGraph(1);
    render_environments_bind();
}

void render_display_apply(uint32 alternate)
{
    FUNCTION_MARKER(0x8003EC90, "GTMENU.EXE");
    PutDispEnv(&menu_frame.screens[alternate ? menu_frame.draw : menu_frame.display]);
}

void render_drawing_apply(uint32 alternate)
{
    FUNCTION_MARKER(0x8003ECE4, "GTMENU.EXE");
    frame_draw_apply(alternate, &menu_frame);
}

void render_environments_bind(void)
{
    FUNCTION_MARKER(0x800369C8, "GTMENU.EXE");
    render_display_apply(0);
    render_drawing_apply(1);
}

uint32 license_panel_pulse_draw(uint8 *ordering)
{
    MENU_BOX rectangle, other;
    uint32 page, result = 19;
    FUNCTION_MARKER(0x80022F50, "GTMENU.EXE");
    rectangle = (MENU_BOX){546, 58, 615, 93};
    other = (MENU_BOX){546, 58, 615, 129};
    page = menu_page.category;
    if ((uint32)menu_page.kind - 50 < 2 || page == 18)
        rectangle_pulse(ordering, rectangle, 0);
    if (page == 19)
        result = rectangle_pulse(ordering, other, 0);
    return result;
}

uint32 page_hint_draw(uint8 *ordering, uint32 mode)
{
    MENU_BOX rectangle, other;
    uint32 result = 2;
    FUNCTION_MARKER(0x80023020, "GTMENU.EXE");
    rectangle = (MENU_BOX){546, 90, 611, 122};
    other = (MENU_BOX){549, 60, 610, 90};
    if (!mode)
        result = rectangle_shade(ordering, rectangle, 255);
    else if (mode == 2)
        result = rectangle_pulse(ordering, other, 0);
    return result;
}

uint32 resource_names_find(const char *const *names, uint32 count, const char *name)
{
    FUNCTION_MARKER(0x80023134, "GTMENU.EXE");
    for (uint32 i = 0; i < count; ++i)
    {
        if (!menu_compare_folded(name, names[i]))
            return i;
    }
    game_failure("missing menu resource", count);
    return count;
}

static PAD_STATE menu_pads[2];

PAD_STATE *menu_pad_get(uint32 secondary)
{
    FUNCTION_MARKER(0x80024410, "GTMENU.EXE");
    return &menu_pads[secondary != 0];
}

void input_prefix_clear(PAD_STATE *state)
{
    FUNCTION_MARKER(0x800419A8, "GTMENU.EXE");
    controller_buttons_clear(state);
}

uint32 controller_repeat_initialize(PAD_STATE *state)
{
    FUNCTION_MARKER(0x80041228, "GTMENU.EXE");
    return pad_reset(state, 30, 10);
}

typedef struct
{
    sint16 x, y;
    uint16 flags, left, top, right, bottom;
    uint8 settings[3], enabled;
} MENU_POINTER;

static MENU_POINTER menu_pointer;

uint32 pointer_state_initialize(void)
{
    FUNCTION_MARKER(0x80041288, "GTMENU.EXE");
    menu_pointer = (MENU_POINTER){
        .flags = 15, .settings = {50, 50, 50},
             .enabled = 1
    };
    return 1;
}

uint32 input_initialize(void)
{
    uint32 width, height, clip_width, clip_height, result;
    FUNCTION_MARKER(0x8002325C, "GTMENU.EXE");
    controller_repeat_initialize(menu_pad_get(0));
    controller_repeat_initialize(menu_pad_get(1));
    pointer_state_initialize();
    menu_pointer.x = 320;
    menu_pointer.y = 154;
    width = menu_defaults.pointer_width;
    height = menu_defaults.pointer_height;
    width = width - 32 & 0xFFFF;
    height = height - 32 & 0xFFFF;
    clip_width = menu_defaults.clip_width;
    clip_height = menu_defaults.clip_height;
    menu_page.pointer_width = (uint16)width;
    menu_page.pointer_height = (uint16)height;
    menu_page.clip_width = (uint16)clip_width;
    menu_page.clip_height = (uint16)clip_height;
    menu_pointer.left = 0;
    result = width - 1;
    menu_pointer.top = 0;
    menu_pointer.right = result;
    menu_pointer.bottom = height - 1;
    return result;
}

TEXT_SURFACE *text_surface_address_get(void)
{
    FUNCTION_MARKER(0x8002393C, "GTMENU.EXE");
    static TEXT_SURFACE surface;
    return &surface;
}

void layout_initialize(void)
{
    FUNCTION_MARKER(0x800239D0, "GTMENU.EXE");
    menu_handlers.hovered = NULL;
}

uint32 hitboxes_defaults_initialize(void)
{
    FUNCTION_MARKER(0x80023A20, "GTMENU.EXE");
    memset(menu_cursor.rectangles, 0, sizeof(menu_cursor.rectangles));
    menu_cursor.count = 0;
    return (uint16)menu_cursor.x;
}

void hitboxes_bind(uint32 count)
{
    FUNCTION_MARKER(0x80023A70, "GTMENU.EXE");
    if (count > sizeof(menu_cursor.rectangles) / sizeof(menu_cursor.rectangles[0]))
        game_failure("menu hitbox count", count);
    menu_cursor.count = count;
}

uint32 input_direction(uint32 buttons)
{
    uint32 index, direction;
    FUNCTION_MARKER(0x80023ACC, "GTMENU.EXE");
    index = (buttons & 0x10) != 0;
    if (buttons & 0x40)
        index |= 2;
    if (buttons & 0x80)
        index |= 4;
    if (buttons & 0x20)
        index |= 8;
    static const uint8 directions[2][16] = {
        {5, 8, 2, 5, 4, 7, 1, 4, 6, 9, 3, 6, 5, 8, 2, 5},
        {5, 7, 1, 5, 9, 5, 5, 5, 3, 5, 5, 5, 5, 5, 5, 5},
    };
    direction = directions[0][index];
    if (direction != 5)
        return direction;
    index = (buttons & 0x400) != 0;
    if (buttons & 0x100)
        index |= 2;
    if (buttons & 0x800)
        index |= 4;
    if (buttons & 0x200)
        index |= 8;
    return directions[1][index];
}

sint32 pointer_center_hitbox(uint32 index)
{
    FUNCTION_MARKER(0x80023B7C, "GTMENU.EXE");
    if (index >= menu_cursor.count)
        game_failure("menu hitbox", index);
    const MENU_RECT *entry = &menu_cursor.rectangles[index];
    sint16 x = (sint16)(entry->x + (entry->width >> 1));
    sint16 y = (sint16)(entry->y + (entry->height >> 1));
    menu_pointer.x = x;
    menu_pointer.y = y;
    return cursor_nearest(x, y);
}

sint32 pointer_position_set(sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x80023BE8, "GTMENU.EXE");
    menu_pointer.x = x;
    menu_pointer.y = y;
    return cursor_position(x, y);
}

uint32 layout_rect_count_get(void)
{
    FUNCTION_MARKER(0x80023C74, "GTMENU.EXE");
    uint32 count = 0;
    for (MENU_ACTION *owner = menu_handlers.actions; owner; owner = owner->next)
    {
        for (MENU_TARGET *target = owner->head; target; target = target->next)
        {
            ++count;
        }
    }
    return count;
}

void configuration_defaults_initialize(void)
{
    FUNCTION_MARKER(0x80023D48, "GTMENU.EXE");
    menu_defaults.input_delay = 2;
    menu_defaults.ordering_count = 2049;
    menu_defaults.primitive_count = 0x4000;
    menu_defaults.clip_height = 56;
    menu_defaults.left = 10;
    menu_defaults.right = 630;
    menu_defaults.top = 42;
    menu_defaults.bottom = 470;
    menu_defaults.fonts[5].width = 16;
    menu_defaults.fonts[5].height = 16;
    menu_defaults.line_spacing = 3;
    menu_defaults.glyph_offset = 5;
    menu_defaults.fonts[0].width = 32;
    menu_defaults.fonts[0].height = 32;
    menu_defaults.fonts[1].width = 28;
    menu_defaults.fonts[1].height = 28;
    menu_defaults.fonts[2].width = 24;
    menu_defaults.fonts[2].height = 24;
    menu_defaults.fonts[3].width = 20;
    menu_defaults.fonts[3].height = 20;
    menu_defaults.fonts[4].width = 18;
    menu_defaults.fonts[4].height = 18;
    menu_defaults.rule_height = 4;
    menu_defaults.border = 2;
    menu_defaults.padding = 2;
    menu_defaults.spacing = 2;
    menu_defaults.pointer_width = 624;
    menu_defaults.pointer_height = 448;
    menu_defaults.width = 640;
    menu_defaults.height = 480;
    menu_defaults.clip_width = 640;
    menu_defaults.background_pixels = 640;
    menu_defaults.background_clut = 640 | 481 << 16;
    menu_defaults.text_area = (PSX_RECT){832, 256, 64, 256};
    menu_defaults.text_clut = (PSX_RECT){640, 511, 16, 1};
    menu_defaults.cursor_file = menu_setting("menu.cursor");
    menu_defaults.shortcut_file = menu_setting("menu.shortcut");
}

MENU_READER page_resource_load(const char *name, uint8 *buffer, uint32 capacity)
{
    FUNCTION_MARKER(0x80023FC0, "GTMENU.EXE");
    uint32 index = resource_names_find(menu_resources.pages, 1043, name);
    uint32 size = archive_entry_unpack(&menu_resources.documents, index, buffer, capacity);
    if (size < 16 || memcmp(buffer, "@(#)GTHTML", 10))
        game_failure("menu document", index);
    return (MENU_READER){buffer + 16, buffer + size};
}

uint32 archive_entry_unpack(const ARCHIVE_TABLE *archive, uint32 index, uint8 *output, uint32 capacity)
{
    FUNCTION_MARKER(0x80034C50, "GTMENU.EXE");
    ARCHIVE_SECTION section = archive_section(archive, index);
    if (!section.size || section.size > capacity || !section.compressed_size || section.offset & 3)
        game_failure("menu compressed section", index);
    const uint8 *source = archive->data - 16 + section.offset;
    lz_decode(output, capacity, source, section.compressed_size + 4, section.size);
    return section.size;
}

void page_resources_initialize(void)
{
    FUNCTION_MARKER(0x8002404C, "GTMENU.EXE");
    resource_names_index(menu_resources.pages, 1043, 0);
    menu_resources.documents = menu_raw_directory(5, 1043, 0x8001);
}

void system_textures_load(void)
{
    FUNCTION_MARKER(0x800240A0, "GTMENU.EXE");
    MENU_DATA image = menu_image_read("system.tim");
    MENU_READER reader = {image.data, image.data + image.size};
    for (uint32 i = 0; i < sizeof(menu_icons) / sizeof(menu_icons[0]); ++i)
    {
        const MENU_ICON *icon = &menu_icons[i];
        menu_tim_upload(&reader, icon->palette_x | (uint32)icon->palette_y << 16, icon->x | (uint32)icon->y << 16);
    }
    if (reader.cursor != reader.end)
        game_failure("menu system textures", image.size);
    free(image.data);
}

uint32 pointer_pulse_draw(uint8 *ordering, uint16 x, uint16 y)
{
    uint32 direction;
    uint32 uv_clut, value;
    FUNCTION_MARKER(0x800242DC, "GTMENU.EXE");
    direction = menu_cursor.glow_direction;
    uv_clut = 96 & 255;
    uv_clut |= (uint32)128 << 8;
    uv_clut |= ((sint16)640 >> 4 | (uint32)480 << 6) << 16;
    textured_rectangle_packet(ordering, x | (uint32)y << 16, uv_clut, 32 | (uint32)32 << 16, 0x03000080 | (uint32)((uint8)menu_cursor.glow) << 8);
    texture_page_draw(ordering, 607);
    value = menu_cursor.glow + ((sint16)(direction * 40));
    menu_cursor.glow = value;
    if ((sint32)value >= 256)
    {
        menu_cursor.glow_direction = 0xFFFFFFFF;
        menu_cursor.glow = 255;
    }
    if ((sint32)menu_cursor.glow < 0)
    {
        menu_cursor.glow_direction = 1;
        menu_cursor.glow = 0;
    }
    return 1;
}

void secondary_input_enable(uint32 enabled)
{
    FUNCTION_MARKER(0x80024430, "GTMENU.EXE");
    menu_cursor.secondary = enabled != 0;
}

uint32 controller_is_mouse(uint32 port)
{
    FUNCTION_MARKER(0x80024450, "GTMENU.EXE");
    if (port >= 8)
        game_failure("mouse port", port);
    return (pad_bus.snapshot[port >> 2][1] & 0xF0) == 0x10;
}

uint32 input_delay_reset(void)
{
    FUNCTION_MARKER(0x80024478, "GTMENU.EXE");
    menu_cursor.delay = 4;
    return 4;
}

void input_update(void)
{
    uint8 *ordering;
    uint32 pointer, enabled = 1, x, y;
    sint32 timer;
    FUNCTION_MARKER(0x80024488, "GTMENU.EXE");
    ordering = menu_ordering_get();
    pointer = menu_cursor.pointer;
    if (menu_cursor.first_port)
    {
        menu_cursor.first_port = 0;
        controller_repeat_initialize(&menu_pads[0]);
    }
    if (menu_cursor.second_port != 4)
    {
        menu_cursor.second_port = 4;
        controller_repeat_initialize(&menu_pads[1]);
    }
    if (!controller_is_mouse(0))
        menu_pad_decode(&menu_pads[0], pad_packet(0));
    if (!controller_is_mouse(4))
        menu_pad_decode(&menu_pads[1], pad_packet(4));
    if (menu_cursor.delay)
    {
        menu_cursor.delay -= 1;
    }
    else
    {
        controller_event_dispatch(&menu_pads[0], 0);
        if (menu_cursor.secondary)
            controller_event_dispatch(&menu_pads[1], 1);
        pointer_hover_update();
    }
    pointer_frame_draw(ordering, ((sint16)menu_cursor.x), ((sint16)menu_cursor.y), pointer, enabled);
    x = (uint16)menu_cursor.x;
    y = (uint16)menu_cursor.y;
    MENU_EVENT event = {.kind = 3, .ordering = ordering, .x = (uint16)x, .y = (uint16)y};
    event_callback_invoke(&event);
    pointer_history_store(menu_cursor.x, menu_cursor.y, 1);
    if (pointer)
    {
        timer = (sint16)menu_page.input_delay;
        if (timer > 0)
        {
            menu_page.input_delay = (uint16)(timer - 1);
            menu_cursor.restore = 1;
        }
        else
        {
            if (menu_cursor.restore)
            {
                pointer_visibility_set(1, 0);
                menu_cursor.restore = 0;
            }
        }
    }
}

uint32 pointer_hover_update(void)
{
    const char *widget;
    FUNCTION_MARKER(0x80028CE0, "GTMENU.EXE");
    navigation_select_point(((sint16)menu_cursor.target_x), ((sint16)menu_cursor.target_y));
    widget = pointer_widget_at(((sint16)menu_cursor.target_x), ((sint16)menu_cursor.target_y));
    menu_handlers.hovered = widget;
    return 0;
}

void pointer_visibility_set(uint32 enabled, uint32 preserve)
{
    FUNCTION_MARKER(0x80026500, "GTMENU.EXE");
    menu_cursor.visible = enabled != 0;
    menu_cursor.preserve = preserve != 0;
}

void menu_tim_upload(MENU_READER *reader, uint32 clut_position, uint32 pixel_position)
{
    FUNCTION_MARKER(0x80032244, "GTMENU.EXE");
    uint32 header[2];
    if (reader->end - reader->cursor < 8)
        game_failure("menu TIM header", 0);
    memcpy(header, reader->cursor, sizeof(header));
    if (header[0] != 16 || !(header[1] & 8))
        game_failure("menu TIM flags", header[1]);
    reader->cursor += 8;
    menu_tim_block_upload(reader, clut_position);
    menu_tim_block_upload(reader, pixel_position);
}

void menu_tim_block_upload(MENU_READER *reader, uint32 position)
{
    FUNCTION_MARKER(0x80034C90, "GTMENU.EXE");
    PSX_RECT rect;
    const uint8 *pixels = menu_tim_block(reader, &rect);
    rect.x = (sint16)position;
    rect.y = (sint16)(position >> 16);
    DrawSync(0);
    const sint16 width = 1024, height = 512;
    if (rect.w > width)
        rect.w = width;
    if (rect.h > height)
        rect.h = height;
    if (rect.w > 0 && rect.h > 0)
        LoadImagePSX(&rect, (uint32 *)pixels);
    DrawSync(0);
}

uint32 race_request(uint32 kind, uint32 option, const CAR_SETUP *first_record, const CAR_SETUP *second_record, uint32 selection)
{
    uint32 result, first_count, second_count;
    FUNCTION_MARKER(0x800246CC, "GTMENU.EXE");
    debug_message("\ngame mode=");
    menu_status.launch.run_mode = (uint8)kind;
    menu_status.launch.exec_mode = (uint8)2;
    switch (kind)
    {
        case 0xFFFFFFFF:
            result = debug_message("SAVE & LOAD\n");
            menu_status.launch.variant = (uint8)option;
            return result;
        case 0:
            return debug_message("ARCADE\n");
        case 1:
            result = debug_integer("T.T. COURSE=%d\n", selection);
            menu_status.launch.variant = (uint8)selection;
            return result;
        case 2:
            debug_message("2PBATTLE\n");
            menu_status.launch.variant = (uint8)0;
            menu_status.launch.event = (uint8)selection;
            menu_status.launch.choices.garage[0] = *first_record;
            menu_status.launch.choices.garage[1] = *second_record;
            first_count = menu_status.launch.choices.garage[0].equipment[0];
            second_count = menu_status.launch.choices.garage[1].equipment[0];
            menu_status.launch.choices.garage[0].equipment[0] = (uint16)(first_count + 1);
            menu_status.launch.choices.garage[1].equipment[0] = (uint16)(second_count + 1);
            return days_add(1);
        case 3:
            result = debug_message("CHAMPIONSHIP\n");
            menu_status.launch.event = (uint8)option;
            return result;
        case 4:
            result = debug_message("LICENSE\n");
            menu_status.launch.event = (uint8)option;
            menu_status.launch.race = (uint8)selection;
            return result;
        case 5:
            result = debug_message("SPECIAL_EVENT\n");
            menu_status.launch.variant = (uint8)selection;
            return result;
        case 6:
            result = debug_integer("Hifi. COURSE=%d\n", selection);
            menu_status.launch.variant = (uint8)selection;
            return result;
        default:
            return 0;
    }
}
