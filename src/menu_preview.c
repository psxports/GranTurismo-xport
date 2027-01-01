#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "game_state.h"
#include "menu_models.h"
#include "menu_session.h"
#include "menu_versus.h"
#include "game_runtime.h"
#include "game_services.h"
#include "xport_trace.h"

uint32 model_preview_load(uint32 model)
{
    FUNCTION_MARKER(0x8001D96C, "GTMENU.EXE");
    const char *path = menu_car_file();
    uint8 *directory = temp_acquire(20480);
    ARCHIVE_TABLE table = menu_model_directory_load(path, directory, 20480);
    uint32 count = model_color_count_get(model);
    model_groups_load(path, &table, model, count);
    temp_release(directory);
    menu_preview.distance = 900;
    menu_preview.yaw = -100;
    menu_preview.tint = 0x10000000;
    return 0x10000000;
}

uint32 model_preview_bind(const char *model, uint32 mode)
{
    FUNCTION_MARKER(0x8001DA2C, "GTMENU.EXE");
    char name[6];
    memcpy(name, model, sizeof(name));
    if (mode)
        name[4] = 'r';
    printf("CARCODE=%s\n", name);
    sint32 code = car_find(name);
    if (code < 0)
        game_failure("preview model", (uint32)code);
    if (code == menu_preview.loaded)
        return 0;
    menu_preview.loaded = code;
    model_preview_load(code);
    return 1;
}

uint32 model_color_previous(uint32 model)
{
    uint32 count;
    uint16 selection;
    FUNCTION_MARKER(0x8001DC20, "GTMENU.EXE");
    count = model_color_count_get(model);
    selection = menu_preview.selection - 1;
    menu_preview.selection = selection;
    if (selection & 0x8000)
        menu_preview.selection = count;
    return count;
}

void model_preview_pitch_set(sint16 pitch)
{
    FUNCTION_MARKER(0x8001DD34, "GTMENU.EXE");
    menu_preview.pitch = pitch;
}

uint32 model_info_page_restore(void)
{
    MENU_EVENT_HANDLER callback;
    sint32 category;
    FUNCTION_MARKER(0x8001E3C4, "GTMENU.EXE");
    callback = menu_handlers.spec;
    category = menu_preview.detail_category;
    menu_handlers.active = callback;
    return model_info_page_open(category);
}

void model_info_actions_activate(void)
{
    FUNCTION_MARKER(0x8001E3FC, "GTMENU.EXE");
    menu_handlers.active = model_info_actions_event;
}

uint32 model_rotor_count_get(const char *name)
{
    FUNCTION_MARKER(0x8001E414, "GTMENU.EXE");
    static const char codes[][5] = {"acos", "acoe", "afo7", "afd7", "afb7", "afx7", "afa7", "afr7", "afc7", "afn7", "a-a7"};
    static const uint8 rotors[] = {2, 3, 2, 2, 2, 2, 2, 2, 2, 4, 2};
    if (!name)
        return 0;
    for (uint32 i = 0; i < sizeof(rotors); ++i)
    {
        if (!strncmp(name, codes[i], 4))
            return rotors[i];
    }
    return 0;
}

void model_resource_tables_bind(uint32 count)
{
    FUNCTION_MARKER(0x80032E78, "GTMENU.EXE");
    static const uint16 palettes[16] = {0x782C, 0x792C, 0x7A2C, 0x7B2C, 0x7C2C, 0x7D2C, 0x7E2C, 0x7F2C, 0x7830, 0x7930, 0x7A30, 0x7B30, 0x7C30, 0x7D30, 0x7E30, 0x7F30};
    for (uint32 i = 0; i < count; ++i)
    {
        menu_preview.pages[i] = 30;
        menu_preview.cluts[i] = palettes[i];
    }
}

uint32 model_preview_frame_draw(void)
{
    uint8 *ordering;
    uint32 selection, clut, tint;
    uint32 screen_distance, shift, radius_shift;
    uint32 negative_x, negative_y, negative_z;
    uint8 *packet;
    uint32 center, previous, current, angle, tx, ty, tz;
    sint32 x, y, width, height, minimum_y, maximum_y, bits, circle_x, circle_z;
    FUNCTION_MARKER(0x8001DD40, "GTMENU.EXE");
    ordering = secondary_ordering();
    if (!(sint8)menu_preview.ready)
        return gpu_packet_link((uintptr)ordering);
    y = (sint16)menu_preview.bounds.y;
    x = menu_preview.bounds.x;
    width = menu_preview.bounds.width;
    height = menu_preview.bounds.height;
    SCENE_VIEW view = {.left = x, .top = y, .right = x + width, .bottom = y + height, .center_x = x + (sint16)width / 2, .center_y = y + (sint16)height / 2, .distance = menu_preview.distance, .margin_x = 16, .margin_y = 16};
    menu_projection_prepare(&view);
    menu_projection_prepare(&view);
    preview_camera_set(&view, ((sint16)(menu_preview.yaw + 2048)), menu_preview.pitch, 0);
    render_view_copy(&view);
    render_fog_set(0, 256, 0);
    view_projection_bind(&view);
    selection = menu_preview.selection;
    if (selection >= 16)
        game_failure("preview color slot", selection);
    clut = menu_preview.cluts[selection];
    tint = menu_preview.tint;
    geometry_workspace.reflection_texture = 0x003F7968;
    screen_distance = (uint16)menu_preview.control;
    geometry_workspace.reflection_mask = tint;
    geometry_workspace.reflection_shift = (sint16)6;
    geometry_workspace.reflection_x = (sint16)64;
    geometry_workspace.reflection_y = (sint16)64;
    geometry_workspace.attenuation = (sint16)screen_distance;
    geometry_workspace.palette_bias = clut << 16;
    render_context_init(&geometry_workspace.object);
    const CAR_GEOMETRY *geometry = menu_preview.geometry;
    maximum_y = geometry->axle[0].radius;
    minimum_y = geometry->wheel[0][1];
    geometry_workspace.winding = (sint16)0;
    geometry_workspace.draw_ordering = ordering;
    geometry_workspace.object.position[1] = 16 * (maximum_y - minimum_y);
    preview_geometry_transform(geometry, 1);
    selection = menu_preview.selection;
    if (selection >= 16)
        game_failure("preview color slot", selection);
    geometry_workspace.wheel_clut = menu_preview.cluts[selection];
    geometry_workspace.wheel_page = menu_preview.pages[selection];
    preview_geometry_draw(geometry, 0, 0, 0);
    geometry_workspace.object.position[1] = 0;
    preview_mesh_draw(&geometry->shadow);
    preview_camera_set(&view, 0, menu_preview.pitch, 0);
    ordering += 512;
    negative_x = 0 - view.position[0];
    negative_y = 0 - view.position[1];
    negative_z = 0 - view.position[2];
    xport_gte_write_data(30, ((sint32)negative_x < 0 ? 0 - negative_x : negative_x) | ((sint32)negative_y < 0 ? 0 - negative_y : negative_y) | ((sint32)negative_z < 0 ? 0 - negative_z : negative_z));
    bits = 31 - (sint32)xport_gte_read_data(31);
    if (bits < 18)
        bits = 18;
    radius_shift = bits - 18 & 31;
    shift = bits - 12 & 31;
    xport_gte_write_data(0, (uint32)((sint32)negative_x >> shift) & 0xFFFF | (uint32)((sint32)negative_y >> shift) << 16);
    xport_gte_write_data(1, (sint32)negative_z >> shift);
    matrix_bind_negated_axes(&view.inverse);
    xport_gte_execute(0x486012);
    tx = xport_gte_read_data(25);
    ty = xport_gte_read_data(26);
    tz = xport_gte_read_data(27);
    xport_gte_write_control(5, tx);
    xport_gte_write_control(6, ty);
    xport_gte_write_control(7, tz);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    circle_x = angle_sin(0) >> radius_shift;
    circle_z = angle_cos(0) >> radius_shift;
    center = xport_gte_read_data(14);
    xport_gte_write_data(0, circle_x & 0xFFFF);
    xport_gte_write_data(1, circle_z);
    xport_gte_execute(0x180001);
    circle_x = angle_sin(64);
    circle_z = angle_cos(64);
    packet = menu_frame.cursor;
    circle_x >>= radius_shift;
    circle_z >>= radius_shift;
    previous = xport_gte_read_data(14);
    angle = 64;
    do
    {
        xport_gte_write_data(0, circle_x & 0xFFFF);
        xport_gte_write_data(1, circle_z);
        xport_gte_execute(0x180001);
        angle += 64;
        circle_x = angle_sin(angle) >> radius_shift;
        circle_z = angle_cos(angle) >> radius_shift;
        circle_x = (2867 * circle_x) >> 12;
        circle_z = (2867 * circle_z) >> 12;
        current = xport_gte_read_data(14);
        ((uint32 *)packet)[4] = previous;
        ((uint32 *)packet)[0] = 0x06000000;
        ((uint32 *)packet)[1] = 0x32404040;
        ((uint32 *)packet)[2] = center;
        ((uint32 *)packet)[3] = 0;
        ((uint32 *)packet)[5] = 0;
        ((uint32 *)packet)[6] = current;
        AddPrim(ordering, packet);
        packet += 28;
        previous = current;
    } while (angle < 4097);
    menu_frame.cursor = packet;
    return texture_page_draw(ordering, 544);
}

uint32 current_car_preview_bind(MENU_RECT rect)
{
    FUNCTION_MARKER(0x8001E2C4, "GTMENU.EXE");
    sint32 index = current_record_index();
    if (index < 0)
        return index;
    const CAR_SETUP *record = record_address(index);
    const char *model = (const char *)model_from_record_id(record->equipment[0]);
    model_info_bind(model, rect, record->equipment[17] != 0);
    model_info_selection_set(record->equipment[0] >> 12);
    preview_control_set(record->rpm);
    return model_logo_load(model);
}

static char logo_model[6];
static const MENU_LOGO *logo_caption;

uint32 model_logo_load(const char *model)
{
    FUNCTION_MARKER(0x8001FA40, "GTMENU.EXE");
    if (!strcmp(model, logo_model))
        return 0;
    if (strlen(model) != 5)
        game_failure("menu logo model", 0);
    uint32 alternate = !menu_status.language && tolower((uint8)model[0]) == 'h';
    memcpy(logo_model, model, sizeof(logo_model));
    char make[5] = {0};
    memcpy(make, model, 4);
    char filename[10];
    snprintf(filename, sizeof(filename), "%s%s", make, alternate ? "a.tim" : ".tim");
    printf("load logo=%s\n", filename);
    menu_texture_load(filename, 0x01E60280, 0x01D003C0);
    logo_caption = menu_logo_lookup(make, alternate);
    return 1;
}

uint32 installed_parts_draw(const CAR_SETUP *record)
{
    const uint8 fields[18] = {3, 4, 7, 15, 2, 14, 8, 10, 5, 9, 16, 11, 22, 20, 18, 19, 21, 12};
    const char *text;
    MENU_PART node;
    uint8 *ordering;
    uint32 index, field, result = 0;
    sint32 x = 100, y = 100;
    FUNCTION_MARKER(0x8001E4AC, "GTMENU.EXE");
    ordering = menu_ordering_get();
    text_color_set(0x7F7F7F);
    text_font_set(0);
    if (record->equipment[13])
    {
        node.category = 26;
        y = 120;
        node.index = record->equipment[13] - 1;
        text = part_caption(node, 1);
        menu_text_draw(ordering, 100, 100, text);
    }
    for (index = 0; index < 18; ++index)
    {
        if ((index == 14 || index == 16) && y >= 321)
        {
            x = 328;
            y = 100;
        }
        field = fields[index];
        if (!record->equipment[field])
            continue;
        node.category = field + 13;
        node.index = record->equipment[field] - 1;
        text = part_caption(node, 1);
        if (index == 17)
            result = menu_text_draw(ordering, x, y, text);
        else
        {
            menu_text_draw(ordering, x, y, text);
            y += 20;
        }
    }
    return result;
}

sint32 torque_display_value(sint32 value)
{
    FUNCTION_MARKER(0x8001F89C, "GTMENU.EXE");
    if (menu_status.language)
        return value;
    return (sint32)((uint32)value * 72329) / 10000;
}

sint32 mass_display_value(sint32 value)
{
    FUNCTION_MARKER(0x8001F900, "GTMENU.EXE");
    if (menu_status.language)
        return value;
    return (sint32)((uint32)value * 22046) / 10000;
}

sint32 length_display_value(sint32 value)
{
    FUNCTION_MARKER(0x8001F96C, "GTMENU.EXE");
    if (menu_status.language)
        return value;
    return (sint32)((uint32)value * 10) / 254;
}

sint32 displacement_display_value(sint32 value)
{
    FUNCTION_MARKER(0x8001F9BC, "GTMENU.EXE");
    if (menu_status.language)
        return value;
    return (sint32)((uint32)value * 61) / 1000;
}

uint32 model_specifications_draw(const MENU_MODEL *model)
{
    char buffer[256];
    const char *const suspension[] = {shop.strut, shop.twist_beam, shop.wishbone, shop.multilink, shop.parallel_strut, shop.multilink_beam, shop.macpherson, shop.trailing_arm, shop.torque_arm};
    const char *const layout[] = {shop.sohc, shop.dohc, shop.ohv, shop.rotary};
    const char *const cylinders[] = {shop.l4, shop.l6, shop.v6, shop.v8, shop.v10, shop.rotary_engine, shop.boxer4, shop.boxer6};
    const char *const induction[] = {shop.normal, shop.turbo, shop.mechanical};
    const char *const captions[16] = {shop.length, shop.width, shop.height, shop.front_track, shop.rear_track, shop.wheelbase, shop.mass, shop.power, shop.torque, shop.front_suspension, shop.rear_suspension, shop.front_tire, shop.rear_tire, shop.displacement, shop.engine, shop.aspiration};
    const CAR_SPECIFICATION *stats = &menu_preview.model;
    const ENGINE_SUMMARY *peaks = &menu_preview.model_stats;
    const sint16 dimensions[5] = {stats->width, stats->height, stats->track[0], stats->track[1], stats->wheelbase};
    uint8 *ordering;
    uint32 rotors;
    const char *length_unit, *mass_unit, *torque_unit, *displacement_unit;
    MENU_BOX rectangle;
    uint32 index;
    sint32 rpm, first, second, third;
    sint32 value;
    FUNCTION_MARKER(0x8001EB08, "GTMENU.EXE");
    ordering = menu_ordering_get();
    rotors = model_rotor_count_get(model->base.code);
    if (!menu_status.language)
    {
        mass_unit = "lb";
        length_unit = "in";
        torque_unit = "lb.ft";
        displacement_unit = "cu.in";
    }
    else
    {
        mass_unit = "kg";
        length_unit = "mm";
        torque_unit = "kgm";
        displacement_unit = "cc";
    }
    rectangle = (MENU_BOX){96, 58, 495, 379};
    rectangle_outline_draw(ordering, rectangle, 0x8080);
    rectangle = (MENU_BOX){95, 57, 496, 380};
    rectangle_outline_draw(ordering, rectangle, 0x8080);
    rectangle = (MENU_BOX){265, 57, 266, 380};
    rectangle_outline_draw(ordering, rectangle, 0x8080);
    for (index = 1; index < 16; ++index)
    {
        rectangle = (MENU_BOX){96, 58 + 20 * index, 495, 59 + 20 * index};
        rectangle_outline_draw(ordering, rectangle, 0x8080);
    }
    text_color_set(0x7F7F7F);
    text_font_set(0);
    for (index = 0; index < 16; ++index)
    {
        menu_text_draw(ordering, 100, 60 + 20 * index, captions[index]);
    }
    value = length_display_value(model->length);
    snprintf(buffer, sizeof(buffer), "%d%s", value, length_unit);
    menu_text_draw(ordering, 270, 60, buffer);
    for (index = 0; index < 5; ++index)
    {
        value = length_display_value(dimensions[index]);
        snprintf(buffer, sizeof(buffer), "%d%s", value, length_unit);
        menu_text_draw(ordering, 270, 80 + 20 * index, buffer);
    }
    if ((sint8)menu_preview.detail_mode == 2)
    {
        value = mass_display_value(stats->mass);
        snprintf(buffer, sizeof(buffer), "%d%s", value, mass_unit);
        menu_text_draw(ordering, 270, 180, buffer);
        value = power_display_value(peaks->peak_power);
        rpm = peaks->power_rpm;
        snprintf(buffer, sizeof(buffer), "%d%s/%drpm", value, shop.hp, rpm);
        menu_text_draw(ordering, 270, 200, buffer);
        value = torque_display_value(peaks->peak_torque);
        rpm = peaks->torque_rpm;
    }
    else
    {
        value = mass_display_value((uint16)model->base.mass);
        snprintf(buffer, sizeof(buffer), "%d%s", value, mass_unit);
        menu_text_draw(ordering, 270, 180, buffer);
        value = power_display_value(model->power);
        rpm = model->power_rpm;
        snprintf(buffer, sizeof(buffer), "%d%s/%drpm", value, shop.hp, rpm);
        menu_text_draw(ordering, 270, 200, buffer);
        value = torque_display_value(model->torque / 10);
        rpm = model->torque_rpm;
    }
    uint32 magnitude = value < 0 ? 0u - value : (uint32)value;
    snprintf(buffer, sizeof(buffer), "%s%u.%u%s/%drpm", value < 0 ? "-" : "", magnitude / 10, magnitude % 10, torque_unit, rpm);
    menu_text_draw(ordering, 270, 220, buffer);
    snprintf(buffer, sizeof(buffer), "%s", suspension[model->suspension[0]]);
    menu_text_draw(ordering, 270, 240, buffer);
    snprintf(buffer, sizeof(buffer), "%s", suspension[model->suspension[1]]);
    menu_text_draw(ordering, 270, 260, buffer);
    first = 10 * stats->rim[0] + 5;
    second = 5 * stats->aspect[0];
    third = stats->tire_width[0];
    snprintf(buffer, sizeof(buffer), "%d/%d %d", first, second, third);
    menu_text_draw(ordering, 270, 280, buffer);
    first = 10 * stats->rim[1] + 5;
    second = 5 * stats->aspect[1];
    third = stats->tire_width[1];
    snprintf(buffer, sizeof(buffer), "%d/%d %d", first, second, third);
    menu_text_draw(ordering, 270, 300, buffer);
    if (rotors)
    {
        value = displacement_display_value(654);
        snprintf(buffer, sizeof(buffer), "%d%s%c%d", value, displacement_unit, 'x', (sint32)rotors);
    }
    else
    {
        value = displacement_display_value(model->displacement);
        snprintf(buffer, sizeof(buffer), "%d%s", value, displacement_unit);
    }
    menu_text_draw(ordering, 270, 320, buffer);
    first = model->layout;
    second = model->cylinders;
    snprintf(buffer, sizeof(buffer), "%s %s", layout[first], cylinders[second]);
    menu_text_draw(ordering, 270, 340, buffer);
    snprintf(buffer, sizeof(buffer), "%s", induction[model->induction]);
    return menu_text_draw(ordering, 270, 360, buffer);
}

uint32 model_detail_frame_draw(void)
{
    const CAR_SETUP *record;
    MENU_BOX rectangle;
    uint8 *ordering;
    uint32 result = 1;
    char text[64];
    FUNCTION_MARKER(0x8001F450, "GTMENU.EXE");
    ordering = menu_ordering_get();
    record = menu_preview.detail;
    MENU_MODEL model = menu_model_read((record->equipment[0] & 0xFFF) - 1);
    menu_model_title(text, sizeof(text), &model, 0);
    menu_text_draw(ordering, 32, 32, text);
    rectangle = (MENU_BOX){546, 58, 615, 93};
    if ((sint8)menu_preview.detail_mode == 2)
        rectangle_pulse(ordering, rectangle, 0);
    else
        rectangle_shade(ordering, rectangle, 255);
    if (!(sint8)menu_preview.show_parts)
        result = model_specifications_draw(&model);
    else if ((sint8)menu_preview.show_parts == 1)
        result = installed_parts_draw(record);
    return result;
}

uint32 model_detail_activate(void)
{
    const char *action;
    FUNCTION_MARKER(0x8001F5F0, "GTMENU.EXE");
    action = menu_handlers.hovered;
    if (((sint8)menu_preview.detail_mode) == 2)
    {
        if (!strcmp(action ? action : "", "CARSPEC_1"))
        {
            sound_effect(5);
            menu_page_open("CAR-SPEC.HTM");
            menu_preview.show_parts = 0;
            return 1;
        }
        if (!strcmp(action ? action : "", "CARSPEC_2"))
        {
            sound_effect(5);
            menu_page_open("CAR-SPEC2.HTM");
            menu_preview.show_parts = 1;
            return 1;
        }
    }
    if (!strcmp(action ? action : "", "CARSPEC_BACK"))
    {
        sound_effect(5);
        model_info_page_restore();
        return 1;
    }
    if (ui_default_activate())
    {
        model_info_actions_activate();
        return 1;
    }
    sound_effect(6);
    return 0;
}

void model_detail_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x8001F70C, "GTMENU.EXE");
    if (event->kind == 3)
    {
        model_detail_frame_draw();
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
            model_info_page_restore();
            return;
        }
    }
    if (event->buttons & 0x6000)
    {
        model_detail_activate();
        return;
    }
}

uint32 model_spec_open(const CAR_SETUP *record, sint16 category, sint8 mode)
{
    MENU_EVENT_HANDLER previous_callback;
    uint32 previous_page;
    FUNCTION_MARKER(0x8001F7B0, "GTMENU.EXE");
    previous_callback = menu_handlers.active;
    menu_preview.detail_category = category;
    menu_preview.detail = record;
    menu_preview.show_parts = 0;
    menu_preview.detail_mode = mode;
    menu_handlers.spec = previous_callback;
    car_spec_filter_set(mode != 2);
    previous_page = menu_page.category;
    menu_handlers.active = model_detail_event;
    menu_page.category = 660;
    menu_page.previous = (uint16)previous_page;
    return menu_page_open("CAR-SPEC.HTM");
}

uint32 model_logo_reset(void)
{
    FUNCTION_MARKER(0x8001FA08, "GTMENU.EXE");
    logo_model[0] = 0;
    logo_caption = NULL;
    return 0xFFFFFFFF;
}

uint32 current_car_logo_load(void)
{
    FUNCTION_MARKER(0x8001FBC8, "GTMENU.EXE");
    sint32 index = current_record_index();
    if (index < 0)
        return 0;
    const CAR_SETUP *record = record_address(index);
    return model_logo_load((const char *)model_from_record_id(record->equipment[0]));
}

uint32 textured_rectangle_packet(uint8 *ordering, uint32 position, uint32 uv_clut, uint32 size, uint32 color)
{
    uint8 *packet;
    FUNCTION_MARKER(0x80034780, "GTMENU.EXE");
    packet = menu_frame.cursor;
    ((uint32 *)packet)[0] = 0x04000000;
    ((uint32 *)packet)[2] = position;
    ((uint32 *)packet)[3] = uv_clut;
    ((uint32 *)packet)[4] = size;
    ((uint32 *)packet)[1] = color ^ 0x65000000;
    AddPrim(ordering, packet);
    menu_frame.cursor = packet + 20;
    return gpu_packet_link((uintptr)packet);
}

uint32 model_preview_draw(uint8 *ordering, sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x8001FC3C, "GTMENU.EXE");
    uint32 intensity = 89;
    textured_rectangle_packet(ordering, x & 0xFFFF | (uint32)y << 16, 0x79A8D000, 0x00300100, intensity | intensity << 8 | intensity << 16 | 0x01000000);
    texture_page_draw(ordering, 607);
    if (!logo_caption)
        return 0xFFFFFFFF;
    return logo_caption_draw(ordering, (sint16)(x + (uint32)logo_caption->offset), (sint16)y, logo_caption->code);
}

uint32 logo_caption_draw(uint8 *ordering, sint16 x, sint16 y, sint32 code)
{
    FUNCTION_MARKER(0x800241A4, "GTMENU.EXE");
    if ((uint32)code >= 26)
        game_failure("menu icon index", code);
    const MENU_ICON *icon = &menu_icons[code];
    uint32 position = (uint16)x | (uint32)(uint16)y << 16;
    uint32 uv = (icon->x - 0x3C0u) << 2 & 255 | (icon->y & 255u) << 8 | (uint32)(icon->palette_x >> 4 | icon->palette_y << 6) << 16;
    uint32 color = 89;
    color = color | color << 8 | color << 16 | 0x01000000;
    uint32 page = (uint32)code - 24 < 3 ? 13 : 31;
    textured_rectangle_packet(ordering, position, uv, icon->width | (uint32)icon->height << 16, color);
    return texture_page_draw(ordering, page | 0x240);
}

const char *page_back_target(void)
{
    FUNCTION_MARKER(0x80024AB8, "GTMENU.EXE");
    if (!(sint8)menu_handlers.back_enabled)
        return 0;
    return menu_handlers.back;
}

uint32 ui_list_has_entries(uint32 secondary)
{
    FUNCTION_MARKER(0x8001A8C4, "GTMENU.EXE");
    MENU_WIDGET *widget = ui_active_list(secondary);
    return widget && widget->entries->head;
}

void model_info_actions_event(const MENU_EVENT *event)
{
    const char *target;
    FUNCTION_MARKER(0x8001FDA4, "GTMENU.EXE");
    if (event->kind != 24)
    {
        if (event->kind != 3)
            return;
        scene_draw(event->ordering);
        {
            page_timed_action();
            return;
        }
    }
    if (event->buttons & 0x9000)
    {
        if (!page_back_target())
        {
            sound_effect(6);
            return;
        }
        sound_effect(3);
        target = page_back_target();
        page_transition_prepare(target);
        target = page_back_target();
        {
            menu_page_open(target);
            return;
        }
    }
    if (event->buttons & 0x6000)
    {
        ui_default_activate();
        return;
    }
    if (!(event->buttons & 0x20) || (uint32)menu_page.kind != 57)
        return;
    if (ui_list_has_entries(0))
    {
        ui_selection_mode_set(2);
        return;
    }
}

uint32 model_more_restore(void)
{
    MENU_EVENT_HANDLER callback;
    uint32 target;
    FUNCTION_MARKER(0x8001FEBC, "GTMENU.EXE");
    callback = menu_handlers.more;
    menu_handlers.active = callback;
    model_preview_pitch_set(-96);
    target = menu_preview.more_category;
    menu_page.previous = menu_page.category;
    menu_page.category = (uint16)target;
    return model_info_page_open((sint16)target);
}

uint32 model_more_activate(void)
{
    const char *action;
    FUNCTION_MARKER(0x8001FF18, "GTMENU.EXE");
    action = menu_handlers.hovered;
    if (!strcmp(action ? action : "", "INFO_BACK"))
    {
        sound_effect(5);
        model_more_restore();
        return 1;
    }
    if (!menu_compare_folded(action ? action : "", menu_preview.more_pages[0]))
    {
        sound_effect(5);
        menu_page_open(menu_preview.more_pages[0]);
        return 0;
    }
    if (!menu_compare_folded(action ? action : "", menu_preview.more_pages[1]))
    {
        sound_effect(5);
        menu_page_open(menu_preview.more_pages[1]);
        return 0;
    }
    if (!menu_compare_folded(action ? action : "", menu_preview.more_pages[2]))
    {
        sound_effect(5);
        menu_page_open(menu_preview.more_pages[2]);
        return 0;
    }
    if (action)
    {
        sound_effect(5);
        menu_page_open(action);
    }
    else
        sound_effect(6);
    return 0;
}

uint32 model_more_draw(uint8 *ordering)
{
    MENU_BOX rectangle;
    FUNCTION_MARKER(0x8002004C, "GTMENU.EXE");
    rectangle = (MENU_BOX){50, 32, 589, 190};
    model_preview_draw(ordering, 80, 48);
    color_picker_bounds_set(rectangle);
    return model_preview_frame_draw();
}

void model_more_event(const MENU_EVENT *event)
{
    FUNCTION_MARKER(0x800200E4, "GTMENU.EXE");
    if (event->kind == 3)
    {
        model_info_angle_add(5);
        model_more_draw(event->ordering);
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
            model_more_restore();
            return;
        }
    }
    if (event->buttons & 0x6000)
    {
        model_more_activate();
        return;
    }
}

uint32 model_more_open(const CAR_SETUP *record, sint16 category, sint8 mode)
{
    MENU_EVENT_HANDLER callback;
    uint32 previous;
    uint16 index;
    FUNCTION_MARKER(0x800201C0, "GTMENU.EXE");
    index = (record->equipment[0] & 0xFFF) - 1;
    const char *model = (const char *)model_from_record_id(index);
    if (!model_has_more_info(model))
        return 0;
    callback = menu_handlers.active;
    menu_preview.more_category = category;
    menu_preview.more_mode = mode;
    menu_handlers.more = callback;
    snprintf(menu_preview.more_pages[0], 16, "ci%s.htm", model);
    snprintf(menu_preview.more_pages[1], 16, "ci%s2.htm", model);
    snprintf(menu_preview.more_pages[2], 16, "ci%s3.htm", model);
    model_preview_pitch_set(-10);
    previous = menu_page.category;
    menu_handlers.active = model_more_event;
    menu_page.category = 48;
    menu_page.previous = (uint16)previous;
    return menu_page_open(menu_preview.more_pages[0]);
}

uint32 confirmation_restore(void)
{
    MENU_EVENT_HANDLER callback;
    uint32 previous, target, category;
    FUNCTION_MARKER(0x8002037C, "GTMENU.EXE");
    callback = menu_handlers.confirmation;
    previous = menu_page.category;
    target = menu_preview.confirmation.target;
    category = menu_preview.confirmation.category;
    menu_preview.confirmation.active = 0;
    menu_page.category = (uint16)target;
    menu_handlers.active = callback;
    menu_page.previous = (uint16)previous;
    menu_page.kind = (uint16)category;
    return model_info_page_open((sint16)target);
}

uint32 proposed_power(void)
{
    FUNCTION_MARKER(0x8001D684, "GTMENU.EXE");
    return menu_preview.proposed_stats.peak_power;
}
