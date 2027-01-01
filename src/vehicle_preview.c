#include <string.h>
#include <stdio.h>

#include "arcade_interface.h"
#include "replay.h"
#include "game_state.h"
#include "xport_trace.h"
#include "game_runtime.h"
#include "game_services.h"

static uint32 menu_model_gte_read(uint32 index)
{
    return xport_gte_read_data(index);
}

static void menu_model_gte_write(uint32 index, uint32 value)
{
    xport_gte_write_data(index, value);
}

static void menu_model_gte_control(uint32 index, uint32 value)
{
    xport_gte_write_control(index, value);
}

static void menu_model_gte_command(uint32 command)
{
    xport_gte_execute(command);
}

/* GTMAIN.EXE 8003A27C */
uint32 menu_asset_activate(uint32 index)
{
    uint32 entry;
    FUNCTION_MARKER(0x8003A27C, "GTMAIN.EXE");
    if (menu_effects.asset_active)
        menu_asset_release();
    menu_effects.asset_active = 1;
    entry = stream_entry_find(index);
    return stream_entry_prepare(entry, 1);
}

uint32 menu_scaled_sprite(const MENU_SPRITE *descriptor, uint8 *ordering, sint16 x, sint16 y, uint8 intensity, sint32 scale)
{
    uint8 *packet;
    uint32 width;
    uint32 uv;
    uint32 height;
    sint32 product_x;
    sint32 product_y;
    uint32 u;
    uint32 v;
    uint32 result;
    uint32 clut;
    FUNCTION_MARKER(0x8003ADC0, "GTMAIN.EXE");
    uv = descriptor->uv;
    product_x = scale * (uint32)descriptor->width;
    height = descriptor->height;
    packet = race_frame.cursor;
    ((uint32 *)packet)[0] = 0x09000000;
    ((uint32 *)packet)[1] = intensity * 0x010101 | 0x2C000000;
    ((uint16 *)packet)[4] = x;
    product_y = scale * height;
    ((uint16 *)packet)[5] = y;
    ((uint16 *)packet)[9] = y;
    ((uint16 *)packet)[12] = x;
    ((uint32 *)packet)[3] = uv;
    ((uint16 *)packet)[8] = (uint16)(x + (product_x >> 7));
    ((uint16 *)packet)[16] = (uint16)(x + (product_x >> 7));
    u = uv & 255;
    v = uv >> 8 & 255;
    ((uint16 *)packet)[13] = (uint16)(y + (product_y >> 7));
    ((uint16 *)packet)[17] = (uint16)(y + (product_y >> 7));
    width = descriptor->width;
    clut = descriptor->page;
    ((uint32 *)packet)[5] = u + width - 1 & 255 | v << 8 | clut << 16;
    height = descriptor->height;
    ((uint32 *)packet)[7] = u | (v + height - 1 & 255) << 8;
    width = descriptor->width;
    height = descriptor->height;
    ((uint32 *)packet)[9] = u + width - 1 & 255 | (v + height - 1 & 255) << 8;
    result = packet_insert_previous(ordering, packet);
    race_frame.cursor = packet + 40;
    return result;
}

/* GTMAIN.EXE 8003D354 */
uint32 menu_model_draw(uint8 *ordering, sint16 x, sint16 y, sint16 phase, const CAR_GEOMETRY *model, uint16 depth, uint16 palette, uint32 command, uint16 page, sint32 projection, uint32 flags)
{
    static const sint16 full_screen[4] = {0, 0, 320, 240};
    uint32 difference, result;
    SCENE_VIEW view = {.right = 320, .bottom = 240, .center_x = x, .center_y = y, .margin_x = 64, .margin_y = 64, .distance = projection};
    view_projection_prepare(&view);
    view_projection_prepare(&view);
    preview_camera_set(&view, (sint16)(phase + 2048), -96, 0);
    render_view_copy(&view);
    render_fog_set(0, 256, 0);
    view_projection_bind(&view);
    geometry_workspace.reflection_texture = page | (command | 32) << 16;
    geometry_workspace.reflection_x = (sint16)64;
    geometry_workspace.reflection_y = (sint16)64;
    geometry_workspace.attenuation = (sint16)0;
    geometry_workspace.palette_bias = (uint32)palette << 16;
    geometry_workspace.reflection_mask = 0x10000000;
    geometry_workspace.reflection_shift = (sint16)6;
    render_context_init(&geometry_workspace.object);
    {
        difference = (model->axle[0].radius - ((uint32)model->wheel[0][1])) << 4;
    }
    geometry_workspace.winding = (sint16)0;
    geometry_workspace.draw_ordering = ordering;
    geometry_workspace.object.position[1] = difference;
    model_transform_draw(model, 1);
    {
        geometry_workspace.wheel_clut = palette;
        geometry_workspace.wheel_page = depth;
        car_wheels_draw(model, 0, 0, 0);
    }
    geometry_workspace.object.position[1] = 0;
    model_shadow_draw(&model->shadow);
    if (flags & 1)
    {
        geometry_workspace.object.position[1] = 0 - difference;
        matrix_negate_axes(&geometry_workspace.object.rotation, &geometry_workspace.object.rotation);
        geometry_workspace.winding = -1;
        geometry_workspace.draw_ordering = ordering + 8192;
        model_transform_draw(model, 1);
        {
            geometry_workspace.wheel_clut = palette;
            geometry_workspace.wheel_page = depth;
            car_wheels_draw(model, 0, 0, 0);
        }
    }
    result = flags & 2;
    if (result)
    {
        uint32 vx, vy, vz, bits, shift, table_shift, center, previous, angle = 64;
        uint8 *current, *packet;
        preview_camera_set(&view, 0, -96, 0);
        vx = 0 - view.position[0];
        vy = 0 - view.position[1];
        vz = 0 - view.position[2];
        menu_model_gte_write(30, ((sint32)vx < 0 ? 0 - vx : vx) | ((sint32)vy < 0 ? 0 - vy : vy) | ((sint32)vz < 0 ? 0 - vz : vz));
        bits = 31 - menu_model_gte_read(31);
        if ((sint32)bits < 18)
            bits = 18;
        table_shift = bits - 18;
        shift = bits - 12;
        if ((sint32)shift < 0)
            shift = 0;
        vx = (sint32)vx >> (shift & 31);
        vy = (sint32)vy >> (shift & 31);
        vz = (sint32)vz >> (shift & 31);
        menu_model_gte_write(0, vx & 65535 | vy << 16);
        menu_model_gte_write(1, vz);
        /* Orientation writes the matrix at camera offset160 */
        matrix_bind_negated_axes(&view.inverse);
        menu_model_gte_command(0x486012);
        vx = menu_model_gte_read(25);
        vy = menu_model_gte_read(26);
        vz = menu_model_gte_read(27);
        menu_model_gte_control(5, vx);
        menu_model_gte_control(6, vy);
        menu_model_gte_control(7, vz);
        menu_model_gte_write(0, 0);
        menu_model_gte_write(1, 0);
        menu_model_gte_command(0x180001);
        vx = angle_sin(0) >> (table_shift & 31);
        vz = angle_cos(0) >> (table_shift & 31);
        center = menu_model_gte_read(14);
        menu_model_gte_write(0, vx & 65535);
        menu_model_gte_write(1, vz);
        menu_model_gte_command(0x180001);
        packet = race_frame.cursor;
        vx = angle_sin(64) >> (table_shift & 31);
        vz = angle_cos(64) >> (table_shift & 31);
        previous = menu_model_gte_read(14);
        do
        {
            uint32 index;
            uint32 old;
            sint32 table_x;
            sint32 table_z;
            menu_model_gte_write(0, vx & 65535);
            menu_model_gte_write(1, vz);
            menu_model_gte_command(0x180001);
            angle += 64;
            index = angle & 4095;
            table_x = angle_sin(index);
            table_z = angle_cos(index);
            vx = table_x >> (table_shift & 31);
            vz = table_z >> (table_shift & 31);
            old = previous;
            previous = menu_model_gte_read(14);
            current = packet;
            ((uint32 *)current)[0] = 0x06000000;
            ((uint32 *)current)[4] = old;
            ((uint32 *)current)[1] = 0x32404040;
            ((uint32 *)current)[2] = center;
            ((uint32 *)current)[3] = 0;
            ((uint32 *)current)[5] = 0;
            ((uint32 *)current)[6] = previous;
            AddPrim(ordering + 4096, current);
            packet += 28u;
        } while ((sint32)angle < 4097);
        race_frame.cursor = packet;
        packet_page_set(ordering + 4096, 544);
        if (!(flags & 4))
        {
            packet_rectangle_draw(ordering + 4096, full_screen, 0x02000000);
            packet_page_set(ordering + 4096, 512);
        }
        result = gpu_packet_link((uintptr)packet_page_set(ordering + 4096, 576));
    }
    return result;
}

/* GTMAIN.EXE 80036350 */
sint32 menu_race_selection_tick(void)
{
    VERTICAL_MENU *selector;
    RACE_PAGE *descriptor;
    sint32 selected, mode;
    menu_stream_check();
    menu_angle_tick();
    if (!race_navigation.enabled)
        return 0;
    selector = race_menu.selector;
    race_menu.indicator = (uint8)1;
    selected = menu_selector_input(selector, &race_menu_pads[0]);
    if (selected == -2)
    {
        if ((sint8)race_menu.style == 6)
        {
            menu_sound(6);
            return 0;
        }
        menu_sound(2);
        race_menu.result = (uint8)255;
        descriptor = &race_pages.exit_delay;
    }
    else
    {
        if (selected == -1)
            return 0;
        if (!race_menu.actions || (uint32)selected >= race_menu.actions->count)
            game_failure("race action", selected);
        switch (race_menu.actions->items[selected])
        {
            case 0:
                menu_sound(4);
                race_menu.result = (uint8)255;
                descriptor = &race_pages.exit_delay;
                break;
            case 2:
                if (!(sint8)race_menu.enabled)
                {
                    menu_sound(6);
                    return 0;
                }
                menu_sound(4);
                race_menu.result = (uint8)0;
                descriptor = &race_pages.exit_delay;
                break;
            case 3:
                race_menu.result = (uint8)1;
                menu_sound(4);
                descriptor = &race_pages.exit_delay;
                break;
            case 4:
                menu_sound(5);
                race_status.profile.options.hud ^= 1;
                return 0;
            case 5:
                race_menu.indicator = (uint8)0;
                menu_sound(4);
                menu_sound(race_replay_save() > 0 ? 5 : 6);
                return 0;
            case 6:
                race_menu.indicator = (uint8)0;
                menu_sound(4);
                descriptor = &race_pages.grid;
                break;
            case 7:
                mode = (sint8)race_menu.style;
                menu_push(mode == 7 || mode == 9 ? &race_pages.details : &race_pages.records);
                menu_sound(4);
                return 3;
            case 8:
            {
                uint32 run_mode, exec_mode, course;
                race_menu.indicator = (uint8)0;
                menu_sound(4);
                run_mode = race_status.launch.run_mode;
                exec_mode = race_status.launch.exec_mode;
                course = race_session.course;
                menu_sound(race_replay_load_ghost(exec_mode, course, run_mode) > 0 ? 5 : 6);
                return 0;
            }
            case 9:
                menu_sound(4);
                descriptor = &race_pages.challenge_records;
                break;
            default:
                return 0;
        }
    }
    menu_push(descriptor);
    return 3;
}

const char *race_ordinal(uint32 place)
{
    static const char *const labels[] = {race_strings.first, race_strings.second, race_strings.third, race_strings.fourth, race_strings.fifth, race_strings.sixth};
    if (place >= 6)
        game_failure("race position", place);
    return labels[place];
}

/* GTMAIN.EXE 80030DE4 */
uint32 texture_workspace_size(uint32 count)
{
    if (count > 0xFFFFFFFF / sizeof(TEXTURE_ENTRY))
        game_failure("texture count", count);
    return count * (uint32)sizeof(TEXTURE_ENTRY);
}

/* GTMAIN.EXE 8002ADDC */
uint32 race_resources_load(void)
{
    uint32 course = race_session.course;
    uint32 camera = course_entry(course)->camera_flags & 127;
    stream_mode_set(128);
    camera_resource_load(camera);
    race_track_load(course);
    race_cars_load();
    return race_car_palettes(course);
}

/* GTMAIN.EXE 80029B7C */
void race_message_flags_reset(void)
{
    race_session.license.line = 0;
    race_session.license.offset = 0;
    race_session.license.velocity = 0;
}

/* GTMAIN.EXE 80029CA4 */
uint32 race_message_tables_prepare(void)
{
    race_message_flags_reset();
    /* titles now belong to the lessons loaded before race setup */
    return 104;
}

/* GTMAIN.EXE 8002AE40 */
uint32 race_configuration_snapshot(void)
{
    if (race_session.replay)
        return race_session.replay;
    REPLAY_CONFIG *config = &race_status.records[0].config;
    race_status.records[0].times = (REPLAY_TIMES){0};
    config->course = race_session.course;
    roster_save_selections();
    config->car_id[0] = race_session.players[0].car_id;
    config->car_id[1] = race_session.players[1].car_id;
    memcpy(config->setup, race_roster.setup, sizeof(config->setup));
    config->event = race_status.launch.event;
    config->race = race_status.launch.race;
    config->choices = race_status.launch.choices;
    config->assists = race_status.launch.exec_mode == 1 ? race_status.profile.options.arcade : race_status.profile.options.simulation;
    config->frame_interval = (uint8)race_session.frame_interval;
    config->exec_mode = race_status.launch.exec_mode;
    config->run_mode = race_status.launch.run_mode;
    config->variant = race_status.launch.variant;
    config->race_number = race_status.launch.race;
    config->grid_position = race_session.players[0].grid_pos;
    config->car_count = race_roster.configured_count;
    config->laps = (uint8)race_session.laps;
    return config->frame_interval;
}

/* GTMAIN.EXE 80029E3C */
uint32 race_driver_mode_finalize(void)
{
    if (race_status.launch.run_mode != 4)
        return 4;
    if (race_session.replay == 1)
        return 1;
    return driver_mode_set(&race_session.cameras[0], 3);
}

/* GTMAIN.EXE 8001DF84 */
uint32 race_view_initialize(RACE_CAMERA *view, RACE_VEHICLE *car)
{
    uint32 value;
    *view = (RACE_CAMERA){0};
    view->pose = (SCENE_VIEW){.right = 320, .center_x = 160, .distance = 164, .margin_x = 48, .margin_y = 32};
    view->pose.bottom = race_status.launch.run_mode == 2 ? 120 : 240;
    view->pose.center_y = race_status.launch.run_mode == 2 ? 52 : 104;
    view_projection_prepare(&view->pose);
    view->car = car;
    view->projection = 214;
    view->preference = race_status.profile.options.camera;
    value = race_status.profile.options.camera;
    view->follow = (uint16)value;
    return value;
}

/* GTMAIN.EXE 8002C74C */
/* GTMAIN.EXE 8002E3C4 */
uint8 *race_hud_tim_block(uint8 *image, uint32 capacity, sint32 xy)
{
    uint32 offset = 8, next;
    if (!image || capacity < 12)
        game_failure("Native HUD TIM header extent", 0x8002C74C);
    if ((*(uint32 *)memcpy(&(uint32){0}, (image + 4), sizeof(uint32))) & 8)
        offset += (*(uint32 *)memcpy(&(uint32){0}, (image + 8), sizeof(uint32)));
    if (offset < 8 || offset > capacity)
        game_failure("Native HUD TIM block extent", 0x8002C74C);
    tim_block_upload(image + offset, capacity - offset, xy, -1);
    next = (*(uint32 *)memcpy(&(uint32){0}, (image + offset), sizeof(uint32)));
    if (next > capacity - offset)
        game_failure("Native HUD TIM next pointer extent", 0x8002C74C);
    return image + offset + next;
}

/* GTMAIN.EXE 8002C894 */
uint32 race_icons_load(void)
{
    uint32 *workspace = temp_acquire(8192), result;
    texture_decode((uint8 *)workspace, 8192, &race_icons);
    result = tim_upload((uint8 *)workspace, 8192, 0x007C01A0, -1, 0x006201A0, -1, 0);
    temp_release(workspace);
    return result;
}

/* GTMAIN.EXE 8002C7A4 */
uint32 race_hud_textures_load(void)
{
    uint32 *workspace = temp_acquire(8192), result;
    uint8 *image = (uint8 *)workspace;
    texture_decode(image, 8192, &race_hud);
    race_hud_tim_block(image, 8192, 0x00E70140);
    tim_block_upload(image + 8, 8184, 0x00FF0140, -1);
    result = race_icons_load();
    temp_release(workspace);
    return result;
}

/* GTMAIN.EXE 8002E41C */
void race_overlay_textures_load(void)
{
    uint32 *workspace = temp_acquire(8192);
    uint8 *image = (uint8 *)workspace, *next;
    texture_decode(image, 8192, &race_overlay);
    next = race_hud_tim_block(image, 8192, 416);
    next = race_hud_tim_block(next, 8192u - (uint32)(next - image), 420);
    next = race_hud_tim_block(next, 8192u - (uint32)(next - image), 424);
    race_hud_tim_block(next, 8192u - (uint32)(next - image), 428);
    tim_block_upload(image + 8, 8184, 0x01FF0000, -1);
    race_effect_state_clear();
    temp_release(workspace);
}

/* GTMAIN.EXE 80038248 */
uint32 menu_backdrop_draw(uint8 *ordering_link, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue)
{
    uint32 vertical = y << 16;
    uint32 color = red & 255 | (green & 255) << 8 | (blue & 255) << 16 | 0x01000000;
    packet_sprite_draw(ordering_link, x & 65535 | vertical, 0x7FD80000, 0x00F00100, color);
    packet_page_set(ordering_link, 695);
    packet_sprite_draw(ordering_link, x + 256 & 65535 | vertical, 0x7FD80000, 0x00F00040, color);
    return gpu_packet_link((uintptr)packet_page_set(ordering_link, 697));
}

/* GTMAIN.EXE 8002A8B4 */
uint32 race_scene_nodes_bind(void)
{
    uint32 restarted;
    sint32 driver_mode = 2;
    FUNCTION_MARKER(0x8002A8B4, "GTMAIN.EXE");
    render_layers.race_tiles = (ORDERING_LAYER){.priority = 1, .count = 1};
    race_ordering_node_insert(&render_layers.race_tiles);
    render_layers.race_hud = (ORDERING_LAYER){.priority = 2, .count = 2};
    race_ordering_node_insert(&render_layers.race_hud);
    render_layers.race_secondary = (ORDERING_LAYER){.priority = 4, .count = 4194};
    race_ordering_node_insert(&render_layers.race_secondary);
    render_layers.race_course = (ORDERING_LAYER){.priority = 5, .count = 4192};
    race_ordering_node_insert(&render_layers.race_course);
    render_layers.race_viewport = (ORDERING_LAYER){.priority = 6, .count = 2};
    race_ordering_node_insert(&render_layers.race_viewport);
    race_frame_prepare(2);
    race_frame_reset(5);
    race_hud_textures_load();
    restarted = race_session.replay;
    race_session.split_screen = 0;
    race_session.demo_overlay = 1;
    race_session.assist = 0;
    if (restarted)
        goto Reload;
    if ((uint32)race_status.launch.run_mode == 2)
    {
        race_session.split_screen = 1;
        goto Reload;
    }
    if ((uint32)race_status.launch.run_mode >= 3)
    {
        if ((uint32)race_status.launch.run_mode == 5)
            goto Setup;
        goto Reload;
    }
    if ((uint32)race_status.launch.run_mode != 1)
        goto Flags;
    if (race_status.launch.exec_mode == 1)
        goto Reload;
Setup:
    race_session.assist = 1;
    race_choice_initialize();
Reload:;
Flags:
    if ((uint32)race_status.launch.run_mode == 2 || (uint32)race_status.launch.run_mode == 4 || (uint32)race_status.launch.run_mode == 5 || (uint32)race_status.launch.run_mode == 1 && (sint32)race_session.frame_interval < 2)
        race_session.demo_overlay = 0;
    race_view_initialize(&race_session.cameras[0], race_session.vehicles);
    race_view_initialize(&race_session.cameras[1], &race_session.vehicles[1]);
    if (race_session.replay)
    {
        if (race_status.launch.run_mode != 2)
        {
            race_session.cameras[0].hide_hud = 1;
            race_session.cameras[1].hide_hud = 1;
        }
        driver_mode = 1;
    }
    driver_mode_set(&race_session.cameras[0], driver_mode);
    driver_mode_set(&race_session.cameras[1], driver_mode);
    return race_driver_mode_finalize();
}

/* GTMAIN.EXE 80024BDC */
uint32 course_depth_table(uint32 course)
{
    const COURSE_LIGHTING *metadata = course_entry(course);
    uint32 index = 0, value = 0;
    uint32 start = metadata->depth_start, end = metadata->depth_end;
    uint32 curve = metadata->camera_flags & 128, strength = metadata->depth_strength;
    start = (start * 131) >> 7;
    end = (end * 131) >> 7;
    while (index < start)
    {
        race_resources.depth_cue[index] = 0;
        ++index;
    }
    if (index <= end)
    {
        do
        {
            uint32 inverse = 4096u - (start == end ? 4096u : ((index - start) << 12) / (end - start));
            value = curve ? 4096u - ((sint32)(inverse * inverse) >> 12) : 0;
            value = (sint32)(strength * value) >> 12;
            race_resources.depth_cue[index] = (uint16)value;
            ++index;
        } while (index <= end);
    }
    while (index < 4192)
    {
        race_resources.depth_cue[index] = (uint16)value;
        ++index;
    }
    return index * 2;
}

/* GTMAIN.EXE 8002A85C */
uint32 race_buffers_bind(void)
{
    static uint32 tables[2 * 8392], packets[2 * 32768];
    frame_tables_bind(tables, 8392);
    packet_buffers(packets, 131072);
    return course_depth_table(race_session.course);
}

/* GTMAIN.EXE 80028AB4 */
sint32 race_pad_contexts_reset(void)
{
    uint32 mode = race_status.launch.run_mode, first, second;
    race_session.second_pad = 255;
    race_session.first_pad = 0;
    if (mode == 2)
        race_session.second_pad = 4;
    frame_defaults(&race_status.profile.options.controls[0]);
    frame_defaults(&race_status.profile.options.controls[1]);
    race_pad_reset(&driver_pads[0]);
    race_pad_reset(&driver_pads[1]);
    race_pad_reset(&playback_pad);
    first = race_session.first_pad;
    playback_pad.port = 65535;
    second = race_session.second_pad;
    driver_pads[0].port = ((sint8)first);
    driver_pads[1].port = ((sint8)second);
    return (sint8)second;
}

/* TODO Complete the independent general formatter 8007C014 */
/* GTMAIN.EXE 8002F998 */
uint32 race_header_update(uint32 session)
{
    const char *course = course_resource_name_get(race_session.course);
    if (!strncmp(course, "ARCADE ", 7))
        course += 7;
    else if (!strncmp(course, "2P ", 3))
        course += 3;
    snprintf(race_captions.session, sizeof(race_captions.session), "%s %s", race_ordinal(session), race_messages.session);
    const char *model = resource_name_get(race_session.standings[0].model);
    memcpy(race_captions.car, model, strlen(model) + 1);
    return course_caption_copy(course);
}

/* GTMAIN.EXE 8003619C */
sint32 menu_angle_tick(void)
{
    uint16 next = (uint16)(race_menu.angle + 10);
    sint32 result = race_menu.angle - 4086;
    race_menu.angle = next;
    if ((sint16)next >= 4096)
        race_menu.angle = (uint16)result;
    return result;
}

/* GTMAIN.EXE 8002CB3C */
uint32 race_records_size(void)
{
    uint32 first = race_record_size(race_status.records[0].input.length), second = 0;
    if (race_status.records[0].config.run_mode == 2)
        second = race_record_size(race_status.records[1].input.length);
    return first + second;
}

/* GTMAIN.EXE 8003D334 */
void menu_model_bundle_relocate(CAR_GEOMETRY *bundle, uint32 size, uint32 page)
{
    model_bundle_relocate(bundle, size, page);
}

/* GTMAIN.EXE 8003D1E0 */
sint32 menu_model_pose_tick(MENU_MODEL_POSE *pose, uint32 rotate)
{
    sint32 result = (sint16)pose->remaining;
    if (result > 0)
    {
        pose->angle_y = pose->angle_y + 24 & 4095;
        pose->angle_x = pose->angle_x + 20 & 4095;
        pose->angle_z &= 4095;
        --pose->remaining;
        pose->y -= 100;
        pose->z += 7200;
        result = pose->y;
    }
    else if (rotate)
    {
        pose->angle_x = pose->angle_x + 12 & 4095;
        result = pose->angle_x;
    }
    return result;
}

/* GTMAIN.EXE 8002CC2C */
void race_records_import(const uint8 *source, uint32 bytes)
{
    uint32 size = replay_payload_size(source, bytes), second;
    race_record_copy(&race_status.records[0], source, size);
    if (race_status.records[0].config.run_mode != 2)
        return;
    source += size;
    second = replay_payload_size(source, bytes - size);
    race_record_copy(&race_status.records[1], source, second);
}
