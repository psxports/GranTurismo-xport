#include <stdio.h>
#include <string.h>

#include "game_services.h"
#include "game_state.h"
#include "xport_trace.h"
#include "race_transitions.h"
#include "game_main.h"

/* TODO Resolve unspecified call arguments during integration */

uint32 license_accept(void)
{
    sint32 state, selected;
    FUNCTION_MARKER(0x80029B98, "GTMAIN.EXE");
    race_message_flags_reset();
    state = (sint16)race_session.phase;
    race_session.license.limit = 0;
    if (state == 1)
    {
        selected = (sint8)race_session.license.selected;
        race_session.phase = 2;
        race_selector_set(selected != 0);
        return race_mode_vehicle_prepare();
    }
    if (state == 2)
    {
        selected = (sint8)race_session.license.selected;
        race_session.phase = 1;
        if (selected)
            return race_mode_vehicle_prepare();
    }
    return 1;
}

/* GTMAIN.EXE 8002AB48 */
sint32 race_music_pause_pending(void)
{
    sint32 result = race_status.profile.options.music;
    if (!result)
        return result;
    result = (sint8)race_session.stream_pending;
    if (!result)
        return result;
    if (!race_stream.repeat)
    {
        result = race_stream.complete;
        if (result)
        {
            race_session.stream_pending = 0;
            return result;
        }
    }
    return stream_pause_if_loaded();
}

/* GTMAIN.EXE 8002AC8C */
uint32 race_stream_prepare(void)
{
    race_sound_banks_update();
    uint32 sound = (uint32)race_status.launch.run_mode < 4 ? 10 : ((uint32)race_status.launch.run_mode == 5 ? 11 : 255);
    PLAYLIST *table = &race_status.playlists[race_session.replay == 1];
    race_session.stream_entry = sound;
    race_session.stream_parameter = 0;
    race_session.music_track = stream_playlist_next(table);
    race_session.stream_pending = 0;
    return reverb_depth_set(6553, 6553);
}

/* GTMAIN.EXE 80043320 */
uint32 downforce_ranges_initialize(void)
{
    const PART_SECTION *table = parts_table(30);
    uint32 offset = part_setting_offset_get(30);
    uint32 index = race_roster.setup[0].equipment[offset / 2];
    uint32 first = race_roster.setup[0].axle[0].clutch;
    const uint8 *item = part_record(table, index);
    uint32 result;
    parts_menu.downforce[0].value = (sint16)first;
    parts_menu.downforce[0].minimum = item[10];
    parts_menu.downforce[0].maximum = item[11];
    parts_menu.downforce[1].value = race_roster.setup[0].axle[1].clutch;
    parts_menu.downforce[1].minimum = item[12];
    result = item[13];
    parts_menu.downforce[1].maximum = (sint16)result;
    return result;
}

/* GTMAIN.EXE 8002A7EC */
uint32 race_display_clear(void)
{
    VSync(0);
    race_display_mask_set(0);
    race_frame_draw_apply(0);
    ClearImage(&(PSX_RECT){0, 0, 320, 240}, 0, 0, 0);
    DrawSync(0);
    ClearImage(&(PSX_RECT){0, 240, 320, 240}, 0, 0, 0);
    return DrawSync(0);
}

/* GTMAIN.EXE 8004A804 */
sint32 race_replay_block(const REPLAY_DIRECTORY *directory, uint32 entry, sint32 ordinal)
{
    if (entry >= 64)
        game_failure("replay entry", entry);
    sint32 block = directory->entries[entry].first_block;
    for (sint32 i = 0; i < ordinal; ++i)
    {
        if ((uint32)block >= 1024)
            game_failure("replay block", block);
        block = (sint16)directory->links[block];
        if (block == -1)
            break;
    }
    return block;
}

/* GTMAIN.EXE 80049FD4 */
sint32 menu_entry_type_input(const PAD_STATE *input)
{
    sint32 candidate, choice;
    replay_menu.caption_mode = 0;
    replay_menu.red_border = 0;
    replay_menu.entry_selection = 1;
    candidate = menu_selector_input(&race_selectors.replays, input);
    if (candidate == -2)
        return -2;
    if (candidate == -1)
        return -1;
    if ((uint32)candidate >= 66)
        game_failure("replay choice", candidate);
    choice = 64;
    if (replay_menu.kinds[candidate] < 2)
        choice = candidate;
    printf("select %d\n", choice);
    return choice;
}

/* GTMAIN.EXE 800462AC */
uint32 menu_device_selection_input(void)
{
    sint32 result;
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    race_menu_flags_set(1);
    result = parts_field_input(&parts_menu.selector, &race_menu_pads[0]);
    if (result == -2)
    {
        menu_sound(2);
        return 1;
    }
    if (result == -3)
    {
        menu_sound(4);
        parts_options_apply(parts_menu.adjust.selected, ((sint8)parts_menu.selected_option));
        return 1;
    }
    return 0;
}

/* GTMAIN.EXE 80042E84 */
uint32 camber_ranges_initialize(void)
{
    const PART_SECTION *table = parts_table(33);
    uint32 offset = part_setting_offset_get(33);
    uint32 first = race_roster.setup[0].axle[0].camber;
    uint32 index = race_roster.setup[0].equipment[offset / 2];
    const uint8 *item;
    uint32 result;
    parts_menu.camber[0].value = (sint16)first;
    parts_menu.camber[1].value = race_roster.setup[0].axle[1].camber;
    item = part_record(table, index);
    parts_menu.camber[0].minimum = item[24];
    parts_menu.camber[0].maximum = item[25];
    parts_menu.camber[1].minimum = item[39];
    result = item[40];
    parts_menu.camber[1].maximum = (sint16)result;
    return result;
}

/* GTMAIN.EXE 8004AAB8 */
uint32 menu_settings_masks_update(void)
{
    uint32 result;
    result = menu_settings_mask(part_groups[0].options, part_groups[0].count);
    parts_menu.masks[0] = (uint8)result;
    result = menu_settings_mask(part_groups[1].options, part_groups[1].count);
    parts_menu.masks[1] = (uint8)result;
    result = menu_settings_mask(part_groups[2].options, part_groups[2].count);
    parts_menu.masks[2] = (uint8)result;
    result = menu_settings_mask(part_groups[3].options, part_groups[3].count);
    parts_menu.masks[3] = (uint8)result;
    return result;
}

/* TODO Resolve unspecified outgoing argument carriers during integration */

static void menu_status_asset_cleanup(void)
{
    menu_asset_release();
}

/* GTMAIN.EXE 8003CC54 */
uint32 menu_status_input(void)
{
    menu_stream_check();
    if (!race_navigation.enabled)
        return 0;
    MACHINE_REQUEST *request = menu_effects.machine_request;
    request->highlight = request->highlight + 1 & 1;
    if (request->phase != 60)
    {
        ++request->phase;
        return 0;
    }
    if (!(race_menu_pads[0].pressed & 0xFF0F))
        return 0;
    menu_sound(4);
    menu_push(menu_effects.machine_request->target);
    if (menu_effects.machine_request->release_asset)
        menu_status_asset_cleanup();
    return 3;
}

uint32 parts_transmission_options_finish(uint32 flags)
{
    static const char *const gears[] = {race_strings.first, race_strings.second, race_strings.third, race_strings.fourth, race_strings.fifth, race_strings.sixth, race_strings.seventh};
    PIT_ROW *row = &parts_menu.adjust.groups[1].rows[1];
    uint32 count, index, value;
    parts_menu.adjust.groups[1].rows[1].flags = (uint8)flags;
    count = race_roster.specs[0].gear_count;
    if (count > 7)
        game_failure("gear ratio display", count);
    row->count = (sint8)(count + 1);
    for (index = 0; index < count; ++index)
    {
        row->labels[index] = gears[index];
        value = (uint16)race_roster.specs[0].gears[index + 1];
        row->values[index] = (sint16)value;
    }
    row->labels[index] = race_strings.final_drive;
    value = (uint16)race_roster.specs[0].final_drive;
    row->values[index] = (sint16)value;
    return 3;
}

/* GTMAIN.EXE 80042F1C */
uint32 stabilizer_ranges_initialize(void)
{
    const PART_SECTION *first = parts_table(31);
    const PART_SECTION *second = parts_table(32);
    uint32 first_offset = part_setting_offset_get(31);
    uint32 second_offset = part_setting_offset_get(32);
    sint32 first_index = race_roster.setup[0].equipment[first_offset / 2] - 1;
    sint32 second_index = race_roster.setup[0].equipment[second_offset / 2] - 1;
    uint32 selected = 0, value = 0, installed = 0;
    if (first_index >= 0)
    {
        selected = race_roster.setup[0].axle[0].stabilizer_level + 1;
        value = part_record(first, first_index + 1)[1];
        installed = 1;
    }
    parts_menu.stabilizer[0].value = (sint16)selected;
    parts_menu.stabilizer[0].minimum = (sint16)installed;
    parts_menu.stabilizer[0].maximum = (sint16)value;
    selected = 0;
    value = 0;
    installed = 0;
    if (second_index >= 0)
    {
        value = part_record(second, second_index + 1)[1];
        selected = race_roster.setup[0].axle[1].stabilizer_level + 1;
        installed = 1;
    }
    parts_menu.stabilizer[1].value = (sint16)selected;
    parts_menu.stabilizer[1].minimum = (sint16)installed;
    parts_menu.stabilizer[1].maximum = (sint16)value;
    return selected;
}

/* GTMAIN.EXE 8002F6EC */
void course_scenery_draw(uint32 mask)
{
    uint32 i;
    sint32 value;
    geometry_workspace.draw_ordering = render_layers.race_course.current;
    geometry_workspace.draw_cursor = race_frame.cursor;
    value = angle_sin(race_session.view_camera->pose.angles[1] & 0xFFF);
    geometry_workspace.billboard_sin = (uint16)(value / 2);
    value = angle_cos(race_session.view_camera->pose.angles[1] & 0xFFF);
    geometry_workspace.billboard_cos = (uint16)(value / 2);
    for (i = 0; i < 32; ++i, mask >>= 1)
    {
        if (mask & 1)
            course_objects_draw(&course_track.objects[i]);
    }
    course_objects_draw(&course_track.objects[32]);
    race_frame.cursor = geometry_workspace.draw_cursor;
}

RACE_CHOICES race_choices;
ARCADE_CHOICES arcade_choices;

void race_choices_reset(void)
{
    race_choices = (RACE_CHOICES){
        .slot = {"",                           race_strings.slot_one,    race_strings.slot_two   },
        .change = {"",                           race_strings.change_slot, race_strings.exit_menu  },
        .retry = {"",                           race_strings.yes,         race_strings.change_slot},
        .confirm = {"",                           race_strings.yes,         race_strings.no         },
        .transmission = {race_strings.transmission,    race_strings.automatic,   race_strings.manual     },
        .start = {race_strings.confirm_qualify, race_strings.race_yes,    race_strings.race_no    },
        .leave = {race_strings.skip_qualify,    race_strings.race_yes,    race_strings.race_no    },
    };
}

void arcade_choices_reset(void)
{
    arcade_choices = (ARCADE_CHOICES){
        .style[0] = {arcade_strings.style,        arcade_strings.standard,  arcade_strings.drift },
        .transmission[0] = {arcade_strings.transmission, arcade_strings.automatic, arcade_strings.manual},
        .style[1] = {arcade_strings.style,        arcade_strings.standard,  arcade_strings.drift },
        .transmission[1] = {arcade_strings.transmission, arcade_strings.automatic, arcade_strings.manual},
    };
}

/* TODO Resolve unused call argument carriers during integration */

/* GTMAIN.EXE 8001D4AC */
uint32 camera_config_pose_prepare(RACE_CAMERA *camera)
{
    const CAMERA_INTERVAL *config = race_session.camera_interval;
    return camera_pose_prepare(camera, config->relative.preset, config->relative.projection);
}

/* GTMAIN.EXE 8001A098 */
uint32 race_program_exit(void)
{
    race_shutdown();
    course_release();
    return program_switch(race_resources.next_program);
}

/* GTMAIN.EXE 8001A008 */
uint32 race_status_save_and_stop(void)
{
    race_sound_callbacks_stopped();
    program_status_upload(&race_status, race_frame.clock);
    frame_events_disable();
    bios_card_stop();
    input_stop_when_ready();
    sound_shutdown();
    frame_shutdown();
    return StopCallback();
}

sint32 race_replay_free_block(const REPLAY_DIRECTORY *directory, sint32 index)
{
    FUNCTION_MARKER(0x8004A260, "GTMAIN.EXE");
    for (; (uint32)index < 1024; ++index)
    {
        if (directory->links[index] == 1024)
            return index;
    }
    return -1;
}

/* GTMAIN.EXE 8004A998 */
uint32 record_delay_begin(void)
{
    replay_menu.delay_started = 1;
    replay_menu.delay = 24;
    return 0;
}

/* GTMAIN.EXE 8004635C */
uint32 menu_table_sprite_draw(uint8 *ordering, uint32 x, uint32 y, uint32 index, uint32 color)
{
    if (index >= 30)
        game_failure("pit table image", index);
    const PIT_SPRITE *table = &parts_menu.diagrams[index];
    return packet_sprite_draw(ordering, x & 0xFFFF | y << 16, table->uv, table->dimensions, color);
}

/* GTMAIN.EXE 80029DE4 */
uint32 license_menu_initialize(void)
{
    if (race_status.launch.run_mode == 4 && race_session.replay != 1)
    {
        race_session.phase = 1;
        race_session.license.pulse = 7;
        race_session.license.selected = 0;
        race_session.license.count = 2;
        return 2;
    }
    return 1;
}

/* GTMAIN.EXE 8002AC58 */
uint32 race_finish_music_start(void)
{
    return race_stream_start(race_session.standings[0].place ? 13 : 12, 0);
}

/* GTMAIN.EXE 800433B0 */
uint32 spring_values_apply(void)
{
    uint32 value = (uint16)parts_menu.spring[0].value;
    race_roster.setup[0].axle[0].spring = (uint8)value;
    value = (uint16)parts_menu.spring[1].value;
    race_roster.setup[0].axle[1].spring = (uint8)value;
    return value;
}

uint32 license_cancel(void)
{
    sint32 mode;
    FUNCTION_MARKER(0x80029C28, "GTMAIN.EXE");
    mode = (sint16)race_session.phase;
    if (mode == 1)
    {
        race_session.action = 6;
        return 6;
    }
    if (mode == 2)
        race_session.phase = 1;
    return 1;
}

/* GTMAIN.EXE 80046AC4 */
/* GTOS.EXE 8001F21C */
uint32 choice_enter_left(MENU_CHOICE *descriptor)
{
    descriptor->selected = 0;
    descriptor->step = 12;
    return 12;
}

/* GTMAIN.EXE 8002A390 */
uint32 license_test_count_get(void)
{
    uint32 group = race_status.launch.event;
    if (group >= 3)
        game_failure("license count group", group);
    return 8;
}

/* GTMAIN.EXE 8002A3CC */
DRIVER_TIME *license_time_records(void)
{
    uint32 group = race_status.launch.event, test = race_status.launch.race;
    if (group >= 3 || test >= 8)
        game_failure("license results", test);
    return race_status.profile.results.license[group][test];
}

uint32 race_route_label_refresh(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7)
{
    return course_route_caption_update();
}

/* GTMAIN.EXE 8002F8B4 */
void course_sprites_read(COURSE_READER *reader, COURSE_MODEL *model)
{
    memcpy(&model->sprite_count, course_take(reader, 1, 4), 4);
    model->sprites = course_take(reader, model->sprite_count, 16);
}

/* GTMAIN.EXE 8003DBF4 */
uint32 record_cancel_enable(void)
{
    race_choices.cancel_enabled = 1;
    return 1;
}

static uint32 assist_activation_missing(uint32 enabled)
{
    return race_selector_set(enabled);
}

/* GTMAIN.EXE 8001EE00 */
uint32 pit_transmission_select(uint32 enabled)
{
    return assist_activation_missing(enabled != 0);
}

/* GTMAIN.EXE 80022BFC */
uint32 event_best_times_load(uint32 alternate)
{
    const DRIVER_TIME *object = event_result_record();
    uint32 result = object[alternate ? 2 : 1].time;
    uint32 other = object->time;
    race_session.timing.best_split = result;
    race_session.timing.best_lap = other;
    return result;
}
