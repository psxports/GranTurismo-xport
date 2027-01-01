#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "game_state.h"
#include "replay.h"
#include "arcade_scenes.h"
#include "game_services.h"
#include "race_transitions.h"
#include "game_runtime.h"
#include "xport_trace.h"

DEMO_ARCHIVE demos;

void demo_archive_load(void)
{
    size_t bytes;
    _Static_assert(sizeof(DEMO_ARCHIVE) == 122880, "demo archive");
    if (!xport_file_read("DATA/REPLAY.DAT", &demos, sizeof(demos), &bytes) || bytes != sizeof(demos) || demos.directory.count > 64)
        game_failure("demo archive", sizeof(demos));
}

uint32 demo_read(uint32 index, uint8 *payload, sint32 (*block_at)(const REPLAY_DIRECTORY *, uint32, sint32))
{
    if (index >= demos.directory.count)
        game_failure("demo selection", index);
    const REPLAY_ENTRY *entry = &demos.directory.entries[index];
    if (entry->blocks > 142)
        game_failure("demo blocks", entry->blocks);
    uint32 count = 0;
    for (;;)
    {
        sint32 block = block_at(&demos.directory, index, count);
        printf("%d ", block);
        if (block < 0)
            break;
        if (block >= 913 || count >= entry->blocks)
            game_failure("demo block", block);
        memcpy(payload + count * 128, demos.sectors[block], 128);
        ++count;
    }
    if (count != entry->blocks)
        game_failure("demo length", count);
    return count * 128;
}

uint32 replay_payload_size(const uint8 *source, uint32 available)
{
    if (available < 852)
        game_failure("replay header", available);
    uint16 length;
    memcpy(&length, source + 844, sizeof(length));
    uint32 size = race_record_size(length);
    if (size > sizeof(RACE_REPLAY) || size > available)
        game_failure("replay size", size);
    return size;
}

/* GTMAIN.EXE 80048568 */
sint32 replay_payload_import(const REPLAY_FILE *file, uint32 index, uint32 ghost)
{
    if (index >= 64)
        game_failure("replay entry", index);
    const REPLAY_ENTRY *entry = &file->directory.entries[index];
    uint32 bytes = (uint32)entry->blocks << 7;
    if (bytes > sizeof(file->payload))
        game_failure("replay file size", bytes);
    if (entry->checksum != data_checksum(file->payload, bytes))
    {
        printf("    edc error.\n");
        return -1;
    }
    printf("    edc <%d>\n", (sint32)entry->checksum);
    if (ghost)
    {
        printf("load replay as ------------- Ghost\n");
        race_record_publish(file->payload, bytes);
    }
    else
    {
        printf("load replay as ------------- Replay\n");
        race_records_import(file->payload, bytes);
    }
    return 0;
}

/* GTMAIN.EXE 8004A8E8 */
sint32 replay_header_check(REPLAY_DIRECTORY *directory)
{
    printf("---- replay file all load ----\n");
    uint32 checksum = directory->checksum;
    directory->checksum = 0;
    if (checksum == data_checksum((const uint8 *)directory, sizeof(*directory)))
    {
        directory->checksum = checksum;
        printf("    header edc<%x>\n", checksum);
        return 0;
    }
    printf("    header edc error.\n");
    return -1;
}

_Static_assert(sizeof(REPLAY_ENTRY) == 52 && offsetof(REPLAY_ENTRY, time) == 44, "replay entry");
_Static_assert(offsetof(REPLAY_DIRECTORY, entries) == 520 && offsetof(REPLAY_DIRECTORY, links) == 3848, "replay directory");
_Static_assert(offsetof(REPLAY_DIRECTORY, checksum) == 5896 && sizeof(REPLAY_DIRECTORY) == 6016, "replay header");

static uint32 replay_insert(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry, sint32 (*find_free)(const REPLAY_DIRECTORY *, sint32), void (*save)(uint8 *))
{
    REPLAY_DIRECTORY *directory = &file->directory;
    if ((uint32)index > directory->count || directory->count >= 64 || bytes > sizeof(file->payload))
        game_failure("replay insertion", index);
    uint32 blocks = (bytes + 127) / 128;
    for (sint32 slot = directory->count; slot > index; --slot)
    {
        race_replay_set_entry(directory, slot, &directory->entries[slot - 1]);
    }
    sint32 first = find_free(directory, 0), current = first;
    for (uint32 remaining = blocks; remaining; --remaining)
    {
        if ((uint32)current >= 1024)
            game_failure("replay block", current);
        sint32 next = find_free(directory, current + 1);
        printf("next found %d\n", next);
        directory->links[current] = remaining == 1 ? 0xFFFF : (uint16)next;
        current = next;
    }
    REPLAY_ENTRY *target = &directory->entries[index];
    race_replay_set_entry(directory, index, entry);
    target->first_block = (uint16)first;
    target->blocks = (uint16)blocks;
    target->checksum = 0;
    ++directory->count;
    directory->used += (uint16)blocks;
    save(file->payload);
    target->checksum = data_checksum(file->payload, blocks << 7);
    return target->checksum;
}

static uint32 replay_remove(REPLAY_FILE *file, sint32 index)
{
    REPLAY_DIRECTORY *directory = &file->directory;
    if (index >= directory->count)
        return 0;
    if (index < 0 || directory->count > 64)
        game_failure("replay removal", index);
    REPLAY_ENTRY *entry = &directory->entries[index];
    uint16 removed = entry->blocks, block = entry->first_block;
    do
    {
        if (block >= 1024)
            game_failure("replay chain", block);
        uint16 next = directory->links[block];
        directory->links[block] = 1024;
        block = next;
    } while (block != 0xFFFF);
    for (sint32 slot = index; slot + 1 < directory->count; ++slot)
    {
        race_replay_set_entry(directory, slot, &directory->entries[slot + 1]);
    }
    --directory->count;
    directory->used -= removed;
    return directory->count;
}

uint32 race_replay_insert(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry)
{
    FUNCTION_MARKER(0x8004A364, "GTMAIN.EXE");
    return replay_insert(file, bytes, index, entry, race_replay_free_block, race_records_export);
}

uint32 race_replay_remove(REPLAY_FILE *file, sint32 index)
{
    FUNCTION_MARKER(0x8004A5BC, "GTMAIN.EXE");
    return replay_remove(file, index);
}

uint32 race_replay_replace(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry)
{
    FUNCTION_MARKER(0x8004A74C, "GTMAIN.EXE");
    race_replay_remove(file, index);
    return race_replay_insert(file, bytes, index, entry);
}

uint32 arcade_replay_insert(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry)
{
    FUNCTION_MARKER(0x800135A0, "GTOS.EXE");
    return replay_insert(file, bytes, index, entry, arcade_replay_free_block, arcade_replay_export);
}

uint32 arcade_replay_remove(REPLAY_FILE *file, sint32 index)
{
    FUNCTION_MARKER(0x800137F8, "GTOS.EXE");
    return replay_remove(file, index);
}

uint32 arcade_replay_replace(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry)
{
    FUNCTION_MARKER(0x80013988, "GTOS.EXE");
    arcade_replay_remove(file, index);
    return arcade_replay_insert(file, bytes, index, entry);
}

uint32 arcade_theater_open(void)
{
    FUNCTION_MARKER(0x8001E0DC, "GTOS.EXE");
    menu_selector_reset(&arcade_selectors.theater);
    arcade_page_music_select(6);
    return 0;
}

REPLAY_MENU replay_menu, arcade_replays;
REPLAY_FILE replay_card;

uint32 replay_directory_initialize(uint8 mode)
{
    FUNCTION_MARKER(0x80049898, "GTMAIN.EXE");
    REPLAY_DIRECTORY *directory = &replay_card.directory;
    replay_menu.directory = directory;
    replay_menu.max_blocks = mode;
    replay_menu.blocks = 2;
    directory->used = 0;
    directory->count = 0;
    for (uint32 index = 0; index < 1024; ++index)
    {
        directory->links[index] = 1024;
    }
    return offsetof(REPLAY_DIRECTORY, checksum);
}

uint32 replay_selector_bind(REPLAY_MENU *menu, const REPLAY_DIRECTORY *directory, uint32 bytes, sint32 mode, uint32 exec_mode, uint32 course, uint32 run_mode, VERTICAL_MENU *selector)
{
    uint32 count = directory->count;
    sint32 selected;
    if (count > 64)
        game_failure("replay directory count", count);
    menu->directory = directory;
    menu->caption_mode = 0;
    menu->red_border = 0;
    menu->entry_selection = 0;
    menu->animation = 0;
    menu->required_blocks = (uint16)((bytes + 127 & ~127u) / 128);
    sint32 free_blocks = directory->capacity - directory->used;
    for (uint32 index = 0; index < count; ++index)
    {
        const REPLAY_ENTRY *record = &directory->entries[index];
        uint8 disabled = 1;
        if (mode == 4)
        {
            disabled = record->exec_mode != exec_mode || record->course != course || record->run_mode != run_mode;
            printf(" %d : exec mode %d\n", (sint32)index, record->exec_mode);
            printf("      run mode %d\n", record->run_mode);
            printf("      course %d\n", record->course);
        }
        else if (mode > 0 && mode < 4)
        {
            disabled = 0;
        }
        else if (!mode)
        {
            disabled = free_blocks + record->blocks < (sint16)menu->required_blocks;
        }
        menu->kinds[index] = disabled;
    }
    selected = (sint32)count - 1;
    if (!mode)
    {
        if (count < 64)
        {
            menu->kinds[count++] = free_blocks < (sint16)menu->required_blocks ? 3 : 2;
            ++selected;
        }
    }
    else if (mode == 1 || mode == 2)
    {
        if (menu->name_ready)
            menu->kinds[count++] = 5;
        selected = count;
    }
    else
    {
        selected = 0;
    }
    menu->kinds[count++] = 4;
    selector->count = (sint8)count;
    selector->visible = count < 4 ? (sint8)count : 3;
    selector->rows = NULL;
    menu_selector_reset(selector);
    selector->selected = (sint8)selected;
    return menu_state_capture(selector);
}

uint32 replay_list_build(const REPLAY_DIRECTORY *directory, uint32 bytes, sint32 mode, sint32 exec_mode, uint32 course, uint32 run_mode)
{
    FUNCTION_MARKER(0x800492EC, "GTMAIN.EXE");
    return replay_selector_bind(&replay_menu, directory, bytes, mode, exec_mode, course, run_mode, &race_selectors.replays);
}

uint32 replay_block_count_draw(uint8 *ordering, sint32 x, sint32 y, uint32 unused, sint32 intensity)
{
    char blocks[4] = {0};
    sint32 mode;
    uint32 result = 0;
    uint32 color;
    uint32 centered;

    FUNCTION_MARKER(0x800499C0, "GTMAIN.EXE");
    menu_two_line_caption_draw(ordering, x, y, race_strings.create_replay, race_strings.choose_blocks, intensity);
    mode = (sint8)replay_menu.blocks;
    if (mode >= 10)
    {
        blocks[0] = '1';
        blocks[1] = (char)(mode + 38);
    }
    else
    {
        blocks[0] = (char)(mode + 48);
    }
    text_flags_set(0);
    race_text_color_set(menu_gray(intensity >> 1));
    text_font(2);
    centered = x - ((uint32)(font_string_width_measure(2, blocks) >> 1) - 160);
    font_string_draw(ordering, centered, (uint32)y + 150, blocks);
    if (race_navigation.visible)
    {
        color = menu_palette_color_get(0, intensity);
        if ((sint8)replay_menu.blocks >= 3)
        {
            packet_triangle_left(ordering, (uint32)x + 138, (uint32)y + 158, color);
        }
        if (((sint8)replay_menu.blocks) < ((sint8)replay_menu.max_blocks))
        {
            result = packet_triangle_right(ordering, (uint32)x + 182, (uint32)y + 158, color);
        }
    }
    return result;
}

sint32 race_entry_name_input(const PAD_STATE *controls)
{
    sint32 result;

    FUNCTION_MARKER(0x8004A1F8, "GTMAIN.EXE");
    result = menu_name_edit(&replay_editor, controls);
    if (result == -2)
    {
        return -2;
    }
    if (result)
    {
        return -1;
    }
    replay_menu.name_ready = 1;
    return 0;
}

sint32 race_replay_choice_tick(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x8004E45C, "GTMAIN.EXE");
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    menu_caption_enable();
    selected = menu_entry_type_input(&race_menu_pads[0]);
    if (selected == -1)
        return 0;
    if (selected == -2 || selected == 64)
    {
        menu_sound(selected == -2 ? 2 : 4);
        return 1;
    }
    menu_sound(5);
    uint8 *payload = temp_acquire(18176);
    uint32 bytes = demo_read(selected, payload, race_replay_block);
    if (data_checksum(payload, bytes) != demos.directory.entries[selected].checksum)
    {
        temp_release(payload);
        printf("    edc error.\n");
        return 0;
    }
    race_records_import(payload, bytes);
    temp_release(payload);
    menu_push(&race_pages.record_delay);
    return 3;
}

sint32 race_replay_list_initialize(void)
{
    FUNCTION_MARKER(0x8004E6F8, "GTMAIN.EXE");
    demo_archive_load();
    replay_list_build(&demos.directory, 0, 3, 0, 0, 0);
    return 0;
}

sint32 race_replay_keyboard_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    FUNCTION_MARKER(0x8004A1C0, "GTMAIN.EXE");
    return menu_name_keyboard_draw(ordering, &replay_editor, x + 32u, y + 48u, intensity);
}

uint32 race_theater_open(void)
{
    FUNCTION_MARKER(0x8004E374, "GTMAIN.EXE");
    menu_selector_reset(&race_selectors.theater);
    menu_asset_activate(6);
    return 0;
}

void race_replay_name_set(REPLAY_DIRECTORY *directory, uint32 index, const char *name)
{
    FUNCTION_MARKER(0x8004A328, "GTMAIN.EXE");
    if (index >= 64)
        game_failure("replay slot", index);
    uint32 length = 0;
    while (length < 32 && name[length])
    {
        ++length;
    }
    if (length >= 32)
        game_failure("replay name", length);
    memmove(directory->entries[index].name, name, length + 1);
}

void race_replay_rename(REPLAY_DIRECTORY *directory, const char *name, uint32 index)
{
    FUNCTION_MARKER(0x8004A86C, "GTMAIN.EXE");
    race_replay_name_set(directory, index, name);
}

sint32 race_replay_seal(REPLAY_DIRECTORY *directory)
{
    FUNCTION_MARKER(0x8004A894, "GTMAIN.EXE");
    printf("---- replay file set edc ----\n");
    directory->checksum = 0;
    directory->checksum = data_checksum((const uint8 *)directory, sizeof(*directory));
    return printf("    header edc<%x>\n", directory->checksum);
}

uint32 race_menu_background_draw(uint8 *ordering, uint32 x, uint32 y, uint8 red, uint8 green, uint8 blue)
{
    uint32 top = y << 16;
    uint32 color = red | (uint32)green << 8 | (uint32)blue << 16 | 0x01000000;
    FUNCTION_MARKER(0x8004E3A0, "GTMAIN.EXE");
    packet_sprite_draw(ordering, x & 65535 | top, 0x3FF00000, 0x00F00100, color);
    packet_page_set(ordering, 684);
    packet_sprite_draw(ordering, x + 256 & 65535 | top, 0x3FF00000, 0x00F00040, color);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 686));
}

sint32 race_theater_background(uint8 *ordering, uint32 x, uint32 y, sint32 intensity)
{
    uint8 half = intensity >> 1;
    FUNCTION_MARKER(0x8004E07C, "GTMAIN.EXE");
    race_menu_background_draw(ordering + 8000, x, y, half, half, half);
    return menu_stream_check();
}

uint32 replay_entry_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 entry, uint32 mode)
{
    sint32 width;
    const char *text;
    FUNCTION_MARKER(0x80049234, "GTMAIN.EXE");
    if ((sint8)replay_menu.caption_mode != 0 && mode == 0)
    {
        mode = 1;
    }
    if ((uint32)entry >= 66)
        game_failure("replay caption", entry);
    text = replay_caption(replay_menu.kinds[entry], mode);
    width = font_string_width_measure(2, text) - (uint32)strlen(text);
    if (race_navigation.caption != 1)
        return 1;
    return font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x - (uint32)(width >> 1), (uint32)y + 2, text, 0, 0);
}

uint32 replay_list_draw(uint8 *ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade, uint32 mode, uint32 footer)
{
    MENU_LAYOUT_ROWS output;
    uint32 row = 0, selected, shown = 0, result;
    const char *text = race_strings.delete_pad;
    sint32 entry;
    FUNCTION_MARKER(0x8004965C, "GTMAIN.EXE");
    /* the descriptor callee does not consume the original fifth argument */
    menu_descriptor_draw(ordering, &race_selectors.replays, x + 160u, y + 62u, fade, &output);
    text_flags_set(2);
    while ((entry = output.selected[row]) >= 0)
    {
        selected = 0;
        if (entry == race_selectors.replays.selected)
        {
            selected = 1;
            text_flags_set(2);
            text_font(2);
            race_text_color_set(menu_gray((uint8)(fade >> 1)));
            replay_entry_caption_draw(ordering, x + 160u, y + 210u, entry, mode);
        }
        replay_entry_draw(ordering + 4, output.x[row], output.y[row], output.brightness[row], entry, selected, mode, footer);
        ++row;
    }
    result = (sint8)replay_menu.caption_mode != 1;
    if (mode == 0 && result != 0)
    {
        text_flags_set(0);
        race_text_color_set(menu_gray((uint8)menu_pulse_component(0, fade >> 1)));
        text_font(1);
        if ((race_navigation.packets[0][1] & 0xF0u) == 0x20)
        {
            text = race_strings.delete_twist;
        }
        shown = 1;
        result = font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x + 24u, y + 44u, text, 0, 0);
    }
    if (footer != 0)
    {
        return menu_progress_draw(ordering, x + 160u, y + 190u, fade, race_selectors.replays.selected, shown);
    }
    return result;
}

uint32 replay_browser_draw(uint8 *ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade)
{
    uint8 component;
    FUNCTION_MARKER(0x8004E67C, "GTMAIN.EXE");
    replay_list_draw(ordering, x, y, display_y, fade, 3, 0);
    component = (uint8)(fade >> 1);
    race_menu_background_draw(ordering + 8000, x, y, component, component, component);
    return 0;
}

const char *replay_caption(uint32 kind, uint32 column)
{
    static const char *const labels[6][5] = {
        {race_strings.file_overwrite, race_strings.delete_file, race_strings.change_name, race_strings.play,        race_strings.play       },
        {race_strings.file_space,     race_strings.delete_file, race_strings.change_name, "",                       race_strings.wrong_mode },
        {race_strings.file_new,       "",                       "",                       "",                       ""                      },
        {race_strings.file_space,     "",                       "",                       "",                       ""                      },
        {race_strings.file_cancel,    race_strings.file_cancel, race_strings.file_cancel, race_strings.file_cancel, race_strings.file_cancel},
        {race_strings.execute,        race_strings.execute,     race_strings.execute,     "",                       ""                      },
    };
    if (kind >= 6 || column >= 5)
        game_failure("replay caption index", kind);
    return labels[kind][column];
}

const char *replay_category(const REPLAY_ENTRY *record, const char **event, char formatted[32])
{
    static const char *const modes[] = {"SINGLE RACE", "TIME TRIAL", "2P BATTLE", "CHAMPIONSHIP", "LICENSE", "CHAMPIONSHIP"};
    static const char *const events[] = {race_strings.sunday_cup, race_strings.clubman_cup, race_strings.gt_cup, race_strings.international_cup, race_strings.normal_car, race_strings.tuned_car, race_strings.lightweight, race_strings.ff_cup, race_strings.fr_cup, race_strings.four_wd_cup, race_strings.spot_race, race_strings.spot_race, race_strings.spot_race, race_strings.spot_race, race_strings.spot_race, race_strings.mega_cup, race_strings.japan_us, race_strings.japan_uk, race_strings.us_uk, race_strings.valley, race_strings.all_night_one, race_strings.all_night_two, "", "", "", ""};
    uint32 subtype = record->subtype;
    *event = NULL;
    switch (record->run_mode)
    {
        case 4:
        {
            uint32 group = subtype >> 4;
            const char *format = !group ? race_strings.license_b_format : group == 1 ? race_strings.license_a_format : race_strings.license_ia_format;
            snprintf(formatted, 32, format, (int)(subtype & 15) + 1);
            *event = formatted;
            return race_strings.license;
        }
        case 5:
            *event = race_strings.test_course;
            return !subtype ? race_strings.replay_quarter : subtype == 1 ? race_strings.replay_km : race_strings.replay_speed;
        case 3:
            if (subtype >= 26)
                game_failure("replay event", subtype);
            return events[subtype];
        case 1:
            if (record->exec_mode == 1)
                return race_strings.replay_trial;
            break;
    }
    if (record->run_mode >= 6)
        game_failure("replay mode", record->run_mode);
    return modes[record->run_mode];
}

uint32 replay_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer, uint32 incoming_animation, const REPLAY_ENTRY *records)
{
    char formatted[32], scratch[32], count_text[16];
    const char *title = NULL, *category = NULL, *event = NULL;
    uint32 center = x, top = y, origin_x, origin_y;
    uint32 details = 0;
    sint32 blocks = 0;
    uint32 kind;
    uint32 color;
    sint32 value;
    uint32 width;
    char vehicle_name[32], track[32];
    char time_text[16];
    sint32 background;
    FUNCTION_MARKER(0x80048BA4, "GTMAIN.EXE");
    if (incoming_animation != 0 && (selected & 1) != 0)
    {
        uint32 remaining = 16 - incoming_animation;
        center += remaining << 4;
        intensity -= (uint32)((sint32)(intensity * remaining) / 16);
    }
    if ((uint32)entry >= 66)
        game_failure("replay row", entry);
    kind = replay_menu.kinds[entry];
    background = intensity;
    if ((sint8)replay_menu.entry_selection != 0 ? kind == 2 || kind == 3 : kind == 1 || kind == 3)
    {
        intensity = background >> 1;
        background >>= 2;
    }
    if (kind >= 2 && kind <= 5)
    {
        if (kind == 5)
        {
            title = race_strings.ok_file;
        }
        else if (kind == 4)
        {
            title = race_strings.exit_file;
        }
        else
        {
            title = race_strings.new_file;
        }
        origin_x = center - (font_string_width_measure(2, title) >> 1);
        origin_y = top + 9;
    }
    else
    {
        if ((uint32)entry >= 64)
            game_failure("replay index", entry);
        const REPLAY_ENTRY *record = &records[entry];
        catalog_title_fit(vehicle_name, resource_name_get(record->car), 140);
        category = replay_category(record, &event, formatted);
        if (!event)
            event = menu_name_strip_prefix(course_resource_name_get(record->course));
        origin_x = center - 136;
        origin_y = top;
        blocks = record->blocks;
        details = 1;
        time_string_format(time_text, record->time);
        time_text[5] = 0;
    }
    if (replay_menu.animation == 0 && (selected & 1) != 0)
    {
        value = menu_pulse_component(0, intensity);
        const sint16 corners[4] = {(sint16)(center - 144), (sint16)(top - 1), (sint16)(center + 143), (sint16)(top + 38)};
        if ((sint8)replay_menu.red_border != 0)
        {
            color = 0x022F2F00 | ((sint32)(value * 63u) >> 7) + 127 & 255;
        }
        else
        {
            uint32 green = ((sint32)(value * 127u) >> 7) + 127 & 255;
            color = 0x02000000 | ((sint32)(value * 63u) >> 7) + 127 & 255 | green << 8 | green << 16;
        }
        packet_outline_draw(ordering, corners, color);
    }
    text_flags_set(0);
    race_text_color_set(menu_gray((uint8)intensity));
    text_font(2);
    if (details)
    {
        if (!memchr(records[entry].name, 0, 32))
            game_failure("replay title", entry);
        font_string_draw(ordering, origin_x, origin_y, records[entry].name);
    }
    else
    {
        font_string_draw(ordering, origin_x, origin_y, title);
    }
    if (details != 0)
    {
        race_text_color_set(menu_palette_color_get(7, intensity));
        text_font(1);
        race_replay_fit(scratch, category, 112);
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), origin_x + 16, origin_y + 18, scratch, 0, 0);
        race_replay_fit(track, event, 120);
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), origin_x + 144, origin_y + 18, track, 0, 0);
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), origin_x + 16, origin_y + 28, vehicle_name, 0, 0);
        race_text_color_set(menu_palette_color_get(6, intensity));
        menu_text_digits(ordering, origin_x + 170, origin_y + 28, time_text);
        if (footer != 0)
        {
            snprintf(count_text, sizeof(count_text), "%d", blocks);
            width = font_string_width_measure(1, count_text) - (sint32)strlen(count_text);
            font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), origin_x - (width - 234), origin_y + 28, count_text, 0, 0);
            font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), origin_x + 236, origin_y + 28, race_strings.sector, 0, 0);
        }
    }
    const sint16 bounds[4] = {(sint16)(center - 144), (sint16)top, (sint16)(center + 143), (sint16)(top + 37)};
    if (mode >= 3 && mode < 5)
    {
        color = background * 126u & 0xFF00 | ((sint32)(background * 79u) >> 7 & 255u) << 16;
    }
    else
    {
        color = (sint32)(background * 63u) >> 7 & 255 | background * 62u & 0xFF00;
    }
    packet_rectangle_draw(ordering, bounds, color | 0x02000000);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 544));
}

uint32 replay_entry_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, uint32 mode, uint32 footer)
{
    FUNCTION_MARKER(0x80048B94, "GTMAIN.EXE");
    return replay_row_draw(ordering, x, y, intensity, entry, selected, mode, footer, replay_menu.animation, replay_menu.directory->entries);
}

uint32 race_theater_draw(uint8 *ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade)
{
    sint32 extent;
    const char *text;
    sint32 width;
    uint8 component;
    FUNCTION_MARKER(0x8004E25C, "GTMAIN.EXE");
    extent = menu_list_extent(&race_selectors.theater);
    menu_descriptor_draw(ordering, &race_selectors.theater, x + 76u, y - ((extent >> 1) - 120u), fade, NULL);
    text = theater_hints[race_selectors.theater.selected];
    text_flags_set(0);
    text_font(2);
    component = (uint8)(fade >> 1);
    race_text_color_set(menu_gray(component));
    width = font_string_width_measure(2, text) - (sint32)strlen(text);
    if (race_navigation.caption == 1)
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x - ((width >> 1) - 160u), y + 210u, text, 0, 0);
    race_menu_background_draw(ordering + 8000, x, y, component, component, component);
    return 0;
}
