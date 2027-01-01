#include <string.h>
#include <stdio.h>

#include "menu_session.h"
#include "archive.h"
#include "game_main.h"
#include "game_state.h"
#include "menu_frames.h"
#include "menu_sound.h"
#include "stream.h"
#include "psx_press.h"
#include "psx_spu.h"

uint32 menu_page_open(const char *page)
{
    FUNCTION_MARKER(0x8001BD48, "GTMENU.EXE");
    uint32 result = frames_flush();
    if (!page)
        return result;
    char key[64];
    if (strlen(page) >= sizeof(key))
        game_failure("menu page name", 0);
    strcpy(key, page);
    page_style_reset();
    background_mode_set(1);
    navigation_nodes_clear();
    if (menu_layout.hitboxes_ready)
        hitboxes_disable();
    if (menu_page.category != 7)
    {
        lists_clear();
        car_category_open(menu_page.category);
    }
    layout_initialize();
    navigation_owners_release();
    page_command_clear();
    uint8 document[512];
    MENU_READER reader = page_resource_load(key, document, sizeof(document));
    if (menu_stream_byte(&reader) != 13)
        game_failure("menu document body", 0);
    page_body_parse(&reader);
    if (menu_stream_byte(&reader) != 47)
        game_failure("menu action map", 0);
    page_action_text_parse(&reader, 0);
    uint8 tag;
    while ((tag = menu_stream_byte(&reader)) == 5)
    {
        page_action_parse(&reader);
    }
    if (tag != 175)
        game_failure("menu map end", tag);
    page_action_text_parse(&reader, 1);
    if (menu_stream_byte(&reader) != 141 || menu_stream_byte(&reader) || reader.cursor != reader.end)
        game_failure("menu document end", 0);
    uint8 visible = menu_cursor.pointer;
    menu_cursor.preserve = 0;
    if (visible)
    {
        pointer_visibility_set(0, 0);
        pointer_delay_reset();
    }
    if (menu_page.category == 655)
        menu_page.timer = 0;
    page_widgets_initialize();
    return input_delay_reset();
}

uint32 menu_initial_page(uint32 state)
{
    uint32 next, previous;
    const char *page;
    sint32 track;
    FUNCTION_MARKER(0x80023520, "GTMENU.EXE");
    track = 3;
    switch (state)
    {
        case 3:
            next = 3;
            page = "loadsave.htm";
            track = 0;
            break;
        case 4:
            next = 1;
            page = "map.htm";
            track = 1;
            break;
        case 5:
            next = 12;
            page = "GTF.HTM";
            break;
        case 7:
            next = 13;
            page = "GTF-GT.HTM";
            break;
        case 8:
            next = 9;
            page = "LICENSE-B.HTM";
            break;
        case 9:
            next = 10;
            page = "LICENSE-A.HTM";
            break;
        case 10:
            next = 11;
            page = "LICENSE-IA.HTM";
            break;
        case 12:
            next = 44;
            page = "GTF-TT.HTM";
            break;
        case 13:
            next = 18;
            page = "GTF-SPECIAL.HTM";
            break;
        case 14:
            next = 33;
            page = "GTF-SPOT.HTM";
            break;
        case 16:
            next = 40;
            page = "TEST.HTM";
            break;
        case 17:
            next = 19;
            page = "GTF-SPECIAL2.HTM";
            break;
        case 18:
            next = 39;
            page = "GTF-HIFI.HTM";
            break;
        default:
            next = 655;
            page = "title.htm";
            track = -1;
            break;
    }
    previous = menu_page.category;
    menu_page.category = (uint16)next;
    menu_page.previous = (uint16)previous;
    if (track >= 0)
        menu_page_music_select(track);
    if (state == 12)
        days_add(1);
    if (state == 17)
    {
        hifi_filter_set(1);
        if (progress_byte(3) == 1)
            hifi_filter_set(0);
    }
    return menu_page_open(page);
}

MENU_RESOURCES menu_resources;
static uint32 menu_raw[294076 / 4 + 1];

ARCHIVE_TABLE menu_directory(const uint8 *data, uint32 available, uint32 size, uint32 count, uint16 flags)
{
    uint16 header[2];
    if (available < 16 || available > size || count > (available - 16) / 12 || memcmp(data, "@(#)GT-ARC", 10))
        game_failure("menu directory", count);
    memcpy(header, data + 12, 4);
    if (header[0] != flags || header[1] != count)
        game_failure("menu directory format", header[1]);
    return (ARCHIVE_TABLE){data + 16, 0, size, count, flags};
}

ARCHIVE_TABLE menu_raw_directory(uint32 index, uint32 count, uint16 flags)
{
    ARCHIVE_SECTION section = archive_section(&menu_resources.raw, index);
    return menu_directory((const uint8 *)menu_raw + section.offset, section.size, section.size, count, flags);
}

void menu_images_open(uint32 language)
{
    FUNCTION_MARKER(0x800174E8, "GTMENU.EXE");
    static uint8 directory[16 + 1043 * 12];
    uint8 header[16 + 6 * 12];
    FILE *file = xport_fopen("DATA/MENU_IMG.ARC", "rb");
    if (!file || xport_fread(header, 1, sizeof(header), file) != sizeof(header))
        game_failure("menu images", language);
    ARCHIVE_TABLE outer = menu_directory(header, sizeof(header), 121237504, 6, 1);
    ARCHIVE_SECTION section = archive_section(&outer, language);
    if (fseek(file, (long)section.offset, SEEK_SET) || xport_fread(directory, 1, sizeof(directory), file) != sizeof(directory))
        game_failure("menu image directory", language);
    fclose(file);
    menu_resources.image_offset = section.offset;
    menu_resources.textures = menu_directory(directory, sizeof(directory), section.size, 1043, 0x8001);
    resource_names_index(menu_resources.images, 1043, 1);
}

uint32 menu_resources_load(void)
{
    FUNCTION_MARKER(0x80018618, "GTMENU.EXE");
    configuration_defaults_initialize();
    size_t size;
    if (!xport_file_read("DATA/MENU_RAW.ARC", menu_raw, sizeof(menu_raw) - 4, &size) || size != sizeof(menu_raw) - 4)
        game_failure("menu raw archive", 0);
    menu_resources.raw = menu_directory((const uint8 *)menu_raw, (uint32)size, (uint32)size, 6, 1);
    offer_archive_bind();
    page_resources_initialize();
    music_resources_initialize();
    menu_images_open(menu_status.language);
    menu_sound_bank_load("gt.ins");
    sound_tick_register();
    resource_archives_clear();
    resource_archive_load();
    VSync(0);
    menu_display_mask_set(0);
    system_textures_load();
    return model_logo_reset();
}

void menu_display_mask_set(uint32 enabled)
{
    FUNCTION_MARKER(0x80032418, "GTMENU.EXE");
    menu_frame.visible = enabled;
    SetDispMask(enabled != 0);
}

MENU_RECT *menu_hitbox_storage(void)
{
    FUNCTION_MARKER(0x80023ABC, "GTMENU.EXE");
    return menu_cursor.rectangles;
}

uint32 menu_catalog_load(void)
{
    FUNCTION_MARKER(0x800308F0, "GTMENU.EXE");
    system_catalog_load();
    menu_file_error = 0;
    return 1;
}

SHOP_MESSAGES shop;

uint32 shop_messages_load(void)
{
    FUNCTION_MARKER(0x8001057C, "GTMENU.EXE");
    uint32 entry[3];
    uint32 language = menu_status.language;
    FILE *file = xport_fopen("DATA/MESSAGES.DAT", "rb");
    if (language >= 6 || !file || fseek(file, 16 + (12 + language) * 12, SEEK_SET) || xport_fread(entry, 1, sizeof(entry), file) != sizeof(entry) || entry[1] != sizeof(shop) || entry[2] != sizeof(shop) || fseek(file, entry[0], SEEK_SET) || xport_fread(&shop, 1, sizeof(shop), file) != sizeof(shop))
        game_failure("shop messages", language);
    fclose(file);
    shop.day[sizeof(shop.day) - 1] = 0;
    const char *day = strchr(shop.day, '%');
    if (!day || strncmp(day, "%4d", 3) || strchr(day + 3, '%'))
        game_failure("day format", language);
    return sizeof(shop);
}

uint32 menu_program_switch(void)
{
    FUNCTION_MARKER(0x80010314, "GTMENU.EXE");
    GAME_PROGRAM next = (menu_page.exit_flags & 3) == 2 ? PROGRAM_RACE : PROGRAM_ARCADE;
    program_status_upload(&menu_status, menu_frame.clock);
    menu_program_shutdown();
    return program_switch(next);
}

uint32 menu_program_run(void)
{
    FUNCTION_MARKER(0x800103AC, "GTMENU.EXE");
    menu_program_initialize();
    if (days_get())
    {
        record_counters_decrement();
        if ((sint32)credits_get() > 2000000000)
            credits_set(2000000000);
    }
    else
    {
        player_state_initialize();
    }
    menu_session_run();
    menu_status.menu_flags |= 0x10C40037;
    record_counters_increment();
    return menu_program_switch();
}

uint32 menu_program_initialize(void)
{
    FUNCTION_MARKER(0x80010204, "GTMENU.EXE");
    ResetCallback();
    CdInit();
    voices_initialize();
    menu_pad_start();
    ResetGraph(3);
    DecDCTReset(0);
    InitGeom();
    menu_vblank_init(1);
    menu_cd_mode_set(2);
    menu_catalog_load();
    program_status_read(&menu_status);
    shop_messages_load();
    return menu_sound_start();
}

sint32 menu_program_shutdown(void)
{
    FUNCTION_MARKER(0x800102CC, "GTMENU.EXE");
    menu_sound_shutdown();
    menu_controllers_stop();
    menu_vblank_stop();
    return StopCallback();
}

const uint8 *menu_tim_block(MENU_READER *reader, PSX_RECT *rect)
{
    uint32 length;
    if (reader->end - reader->cursor < 12)
        game_failure("menu TIM block", 0);
    memcpy(&length, reader->cursor, 4);
    memcpy(rect, reader->cursor + 4, 8);
    if (length < 12 || length > (size_t)(reader->end - reader->cursor) || length & 3 || rect->w <= 0 || rect->h <= 0 || (uint32)rect->w * rect->h * 2 > length - 12)
        game_failure("menu TIM extent", length);
    const uint8 *pixels = reader->cursor + 12;
    reader->cursor += length;
    return pixels;
}

const char *menu_setting(const char *name)
{
    FUNCTION_MARKER(0x8004588C, "GTMENU.EXE");
    uint32 length = (uint32)strlen(name);
    const char *entry = menu_setting_find(name, length);
    return entry ? entry + length + 1 : NULL;
}

const char *menu_setting_field(const char *name, sint32 index, char *destination, uint32 capacity)
{
    FUNCTION_MARKER(0x80045BE4, "GTMENU.EXE");
    const char *source = menu_setting(name);
    return catalog_field(source, index, destination, capacity);
}

const char *menu_setting_find(const char *name, uint32 length)
{
    FUNCTION_MARKER(0x80045E7C, "GTMENU.EXE");
    return catalog_setting(name, length);
}

char *menu_path_resolve(char output[128], const char *path)
{
    uint32 length;
    uint32 seen = 0;
    sint8 character;

    FUNCTION_MARKER(0x80045958, "GTMENU.EXE");
    if (!menu_root_copy(output))
    {
        menu_file_error = 5;
        return NULL;
    }
    length = 1;
    character = (sint8)*path;
    while (character)
    {
        if (ending_path_separator(character))
        {
            if (!seen)
            {
                output[0] = '/';
                length = 1;
            }
            ++path;
        }
        else if (character == 46)
        {
            sint8 next = (sint8)path[1];

            if (!next)
            {
                ++path;
            }
            else if (ending_path_separator(next))
            {
                path += 2u;
            }
            else if (next == 46)
            {
                if (!ending_path_separator((sint8)path[2]))
                {
                    break;
                }
                while ((sint32)length >= 2)
                {
                    --length;
                    if (ending_path_separator((sint8)output[length - 1]))
                    {
                        break;
                    }
                }
                path += 3u;
            }
            else
            {
                goto copy_component;
            }
        }
        else
        {
        copy_component:
            for (;;)
            {
                character = (sint8)*path;
                if (!character)
                {
                    break;
                }
                if ((sint32)length >= 124)
                {
                    menu_file_error = 78;
                    return NULL;
                }
                ++path;
                if (character == 92)
                {
                    character = 47;
                }
                output[length] = character;
                ++length;
                if (character == 47)
                {
                    break;
                }
            }
        }
        character = (sint8)*path;
        seen = 1;
    }
    output[length] = 0;
    menu_file_error = 0;
    return output;
}

char *menu_root_copy(char *destination)
{
    FUNCTION_MARKER(0x80045F1C, "GTMENU.EXE");
    return menu_directory_copy(destination, 124);
}

char *menu_directory_copy(char *destination, sint32 capacity)
{
    FUNCTION_MARKER(0x80046C74, "GTMENU.EXE");
    if (capacity < 2 || !destination)
    {
        menu_file_error = capacity ? 34 : 22;
        return NULL;
    }
    menu_file_error = 0;
    destination[0] = '/';
    destination[1] = 0;
    return destination;
}
