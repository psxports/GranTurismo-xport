#include <string.h>
#include <stdio.h>

#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

PARTS_MENU parts_menu;

void parts_menu_reset(void)
{
    static const PARTS_MENU
        defaults =
            {
                .symbols =
                    {
                              {1, 8, 0, 24, 112 | 16u << 16, 0},
                              {1, 8, 0, 88, 112 | 16u << 16, 0},
                              {1, 8, 112, 88, 144 | 16u << 16, 0},
                              {1, 8, 112, 104, 144 | 16u << 16, 0},
                              {0, 8, 0, 40, 72 | 16u << 16, 0},
                              {0, 8, 112, 24, 80 | 16u << 16, 0},
                              {0, 8, 192, 24, 64 | 16u << 16, 0},
                              {0, 8, 72, 40, 120 | 16u << 16, 0},
                              {0, 8, 192, 40, 8 | 16u << 16, 0},
                              {0, 8, 200, 40, 8 | 16u << 16, 0},
                              {0, 8, 208, 40, 24 | 8u << 16, 0},
                              {0, 8, 208, 48, 24 | 8u << 16, 0},
                              {0, 8, 0, 56, 32 | 16u << 16, 0},
                              {0, 8, 32, 56, 32 | 16u << 16, 0},
                              {0, 8, 0, 72, 32 | 16u << 16, 0},
                              {0, 8, 32, 72, 32 | 16u << 16, 0},
                              {0, 8, 64, 56, 32 | 16u << 16, 0},
                              },
                .digits =
                    {
                              {1, 8, 80, 0, 16 | 24u << 16, 0},
                              {0, 8, 96, 0, 16 | 24u << 16, 0},
                              {0, 8, 112, 0, 16 | 24u << 16, 0},
                              {0, 8, 128, 0, 16 | 24u << 16, 0},
                              {0, 8, 144, 0, 16 | 24u << 16, 0},
                              {0, 8, 160, 0, 16 | 24u << 16, 0},
                              {0, 8, 176, 0, 16 | 24u << 16, 0},
                              {0, 8, 192, 0, 16 | 24u << 16, 0},
                              {0, 8, 208, 0, 16 | 24u << 16, 0},
                              {0, 8, 224, 0, 16 | 24u << 16, 0},
                              {0, 8, 240, 0, 16 | 24u << 16, 0},
                              },
                .categories =
                    {
                              {1, 8, 96, 56, 32 | 32u << 16, 0},
                              {1, 8, 96, 56, 32 | 32u << 16, 0},
                              {1, 8, 128, 56, 32 | 32u << 16, 0},
                              {1, 8, 128, 56, 32 | 32u << 16, 0},
                              {1, 8, 160, 56, 32 | 32u << 16, 0},
                              {1, 8, 160, 56, 32 | 32u << 16, 0},
                              {1, 8, 192, 56, 32 | 32u << 16, 0},
                              {1, 8, 192, 56, 32 | 32u << 16, 0},
                              {1, 8, 224, 56, 32 | 32u << 16, 0},
                              {1, 8, 224, 56, 32 | 32u << 16, 0},
                              },
                .diagrams =
                    {
                              {0, 25, 0, 0, 208 | 64u << 16, 0},    {0, 25, 0, 64, 208 | 88u << 16, 0},  {0, 25, 208, 0, 48 | 64u << 16, 0},  {0, 25, 208, 64, 48 | 64u << 16, 0}, {1, 25, 208, 128, 48 | 48u << 16, 0}, {2, 25, 208, 128, 48 | 48u << 16, 0}, {1, 25, 208, 176, 48 | 48u << 16, 0}, {2, 25, 208, 176, 48 | 48u << 16, 0}, {1, 25, 120, 152, 40 | 48u << 16, 0}, {2, 25, 120, 152, 40 | 48u << 16, 0}, {1, 25, 160, 152, 48 | 56u << 16, 0}, {2, 25, 160, 152, 48 | 56u << 16, 0}, {1, 25, 0, 152, 56 | 88u << 16, 0},   {2, 25, 0, 152, 56 | 88u << 16, 0},   {1, 25, 208, 224, 48 | 32u << 16, 0},
                              {2, 25, 208, 224, 48 | 32u << 16, 0}, {1, 25, 56, 152, 48 | 32u << 16, 0}, {2, 25, 56, 152, 48 | 32u << 16, 0}, {3, 25, 96, 208, 72 | 40u << 16, 0}, {3, 25, 96, 208, 88 | 48u << 16, 0},  {3, 25, 96, 208, 56 | 40u << 16, 0},  {3, 25, 96, 208, 48 | 40u << 16, 0},  {4, 25, 96, 208, 96 | 32u << 16, 0},  {4, 25, 96, 208, 108 | 32u << 16, 0}, {1, 25, 64, 184, 32 | 72u << 16, 0},  {2, 25, 64, 184, 32 | 72u << 16, 0},  {5, 25, 104, 152, 16 | 16u << 16, 0}, {6, 25, 104, 152, 16 | 16u << 16, 0}, {5, 25, 104, 168, 16 | 16u << 16, 0}, {6, 25, 104, 168, 16 | 16u << 16, 0},
                              },
                .adjust =
                    {
                              .count = 3,
                              .spacing = 32,
                              .icons = {{0, 1, 32}, {2, 3, 32}, {4, 5, 32}},
                              .groups =
                            {
                                {race_strings.suspension,
                                 race_strings.front,
                                 race_strings.rear,
                                 6,
                                 0,
                                 {132, 228, 252},
                                 {
                                     {race_strings.spring_rate, 0, .precision = 1, .suffix = 1, .values = {0, 0}},
                                     {race_strings.ride_height, 0, .precision = 0, .suffix = 2, .values = {0, 0}},
                                     {race_strings.damper, 0, .precision = 0, .suffix = 5, .values = {0, 0}},
                                     {race_strings.camber, 0, .precision = 1, .suffix = 3, .values = {1, 0}},
                                     {race_strings.stabilizer, 0, .precision = 0, .suffix = 5, .values = {0, 0}},
                                     {race_strings.brakes, 32, .precision = 0, .suffix = 5, .values = {0, 0}},
                                 }},
                                {race_strings.engine,
                                 "",
                                 "",
                                 2,
                                 0,
                                 {252, 108, 0},
                                 {
                                     {race_strings.boost_pressure, 1, .precision = 0, .suffix = 5, .values = {0}},
                                     {race_strings.gear_ratio, 2, .count = 7, .labels = {race_strings.first, race_strings.second, race_strings.third, race_strings.fourth, race_strings.fifth, race_strings.sixth, race_strings.seventh, race_strings.final_drive}},
                                 }},
                                {race_strings.aerodynamics,
                                 race_strings.front,
                                 race_strings.rear,
                                 1,
                                 0,
                                 {36, 108, 252},
                                 {
                                     {race_strings.downforce, 0, .precision = 2, .suffix = 0, .values = {0, 0}},
                                 }},
                            }, },
                .equip =
                    {
                              .count = 4,
                              .spacing = 32,
                              .icons = {{0, 1, 32}, {2, 3, 32}, {6, 7, 32}, {8, 9, 32}},
                              .groups =
                            {
                                {race_strings.suspension,
                                 "",
                                 "",
                                 6,
                                 0,
                                 {132, 228, 252},
                                 {
                                     {race_strings.tires, 3, .text = ""},
                                     {race_strings.brake_type, 3, .text = ""},
                                     {race_strings.brake_controller, 3, .text = ""},
                                     {race_strings.suspension_type, 3, .text = ""},
                                     {race_strings.front_stabilizer, 3, .text = ""},
                                     {race_strings.rear_stabilizer, 3, .text = ""},
                                 }},
                                {race_strings.engine,
                                 "",
                                 "",
                                 3,
                                 0,
                                 {252, 108, 0},
                                 {
                                     {race_strings.computer, 3, .text = ""},
                                     {race_strings.turbine_type, 3, .text = ""},
                                     {race_strings.na_tuning, 3, .text = ""},
                                 }},
                                {race_strings.drivetrain,
                                 "",
                                 "",
                                 4,
                                 0,
                                 {252, 244, 0},
                                 {
                                     {race_strings.gear_type, 3, .text = ""},
                                     {race_strings.flywheel, 3, .text = ""},
                                     {race_strings.clutch, 3, .text = ""},
                                     {race_strings.drive_shaft, 3, .text = ""},
                                 }},
                                {race_strings.aspiration,
                                 "",
                                 "",
                                 2,
                                 0,
                                 {0, 204, 108},
                                 {
                                     {race_strings.muffler, 3, .text = ""},
                                     {race_strings.intercooler, 3, .text = ""},
                                 }},
                            }, },
                .spring =
                    {
                              {race_strings.front, 200, 600, 200, 0, 1, 1},
                              {race_strings.rear, 200, 600, 200, 0, 1, 1},
                              },
                .height =
                    {
                              {race_strings.front, 200, 600, 200, 0, 0, 2},
                              {race_strings.rear, 200, 600, 200, 0, 0, 2},
                              },
                .damper =
                    {
                              {race_strings.front, 200, 600, 200, 0, 0, 5},
                              {race_strings.rear, 200, 600, 200, 0, 0, 5},
                              },
                .camber =
                    {
                              {race_strings.front, 200, 600, 200, 0, 1, 3},
                              {race_strings.rear, 200, 600, 200, 0, 1, 3},
                              },
                .stabilizer =
                    {
                              {race_strings.front, 200, 600, 200, 0, 0, 5},
                              {race_strings.rear, 200, 600, 200, 0, 0, 5},
                              },
                .brake =
                    {
                              {race_strings.front, 200, 600, 200, 0, 0, 5},
                              {race_strings.rear, 200, 600, 200, 0, 0, 5},
                              },
                .boost =
                    {
                              {race_strings.boost, 200, 600, 200, 0, 0, 5},
                              },
                .gear =
                    {
                              {race_strings.first, 0, 600, 200, 0, 3, 0},
                              {race_strings.second, 200, 600, 200, 0, 3, 0},
                              {race_strings.third, 200, 600, 200, 0, 3, 0},
                              {race_strings.fourth, 200, 600, 200, 0, 3, 0},
                              {race_strings.fifth, 200, 600, 200, 0, 3, 0},
                              {race_strings.sixth, 200, 600, 200, 0, 3, 0},
                              {race_strings.seventh, 200, 600, 200, 0, 3, 0},
                              {race_strings.final_drive, 200, 600, 200, 0, 3, 0},
                              },
                .downforce =
                    {
                              {race_strings.front, 200, 600, 200, 0, 2, 0},
                              {race_strings.rear, 200, 600, 200, 0, 2, 0},
                              },
    };
    parts_menu = defaults;
}

typedef struct
{
    uint16 category;
    PART_ACTION initialize, apply;
} PART_CHANGE;

static const PART_CHANGE changes[] = {
    {33, {parts_suspension_options_initialize, NULL},         {suspension_setup_apply, NULL}     },
    {31, {NULL, parts_front_stabilizer_options_for_category}, {front_stabilizer_apply, NULL}     },
    {32, {parts_rear_stabilizer_options_initialize, NULL},    {parts_rear_stabilizer_apply, NULL}},
    {17, {NULL, parts_brake_options_for_category},            {brake_setup_apply, NULL}          },
    {35, {parts_turbo_options_initialize, NULL},              {turbo_setup_apply, NULL}          },
    {23, {parts_transmission_options_initialize, NULL},       {gear_setup_apply, NULL}           },
    {30, {parts_clutch_options_initialize, NULL},             {parts_clutch_apply, NULL}         },
};

const PART_GROUP part_groups[4] = {
    {6,
     {
         {pit_strings.tires, {{10, 4, race_strings.normal, 0}, {10, 0, race_strings.semi_ss, 0}, {10, 1, race_strings.semi_hs, 0}, {10, 2, race_strings.semi_sh, 0}, {10, 3, race_strings.semi_hh, 0}, {10, 0, race_strings.racing_ss, 0}, {10, 1, race_strings.racing_hs, 0}, {10, 2, race_strings.racing_sh, 0}, {10, 3, race_strings.racing_hh, 0}}, {pit_strings.defaults, pit_strings.semi_tires, pit_strings.semi_tires, pit_strings.semi_tires, pit_strings.semi_tires, pit_strings.racing_tires, pit_strings.racing_tires, pit_strings.racing_tires, pit_strings.racing_tires}, pit_strings.current_tires, 0, 9, 34},
         {pit_strings.brake_parts, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.racing, 0}}, {pit_strings.defaults, pit_strings.carbon_pads}, pit_strings.current_brakes, 1, 2, 16},
         {pit_strings.brakes, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.brake_controller, 0}}, {pit_strings.defaults, pit_strings.brake_balance}, pit_strings.current_pads, 1, 2, 17},
         {pit_strings.suspension, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.sports, 0}, {1, 0, race_strings.semi_racing, 0}, {1, 0, race_strings.racing_support, 0}}, {pit_strings.defaults, pit_strings.street, pit_strings.circuit, pit_strings.customizable}, pit_strings.current_suspension, 2, 4, 33},
         {pit_strings.stabilizer, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.soft, 0}, {1, 0, race_strings.medium, 0}, {1, 0, race_strings.hard, 0}}, {pit_strings.defaults, pit_strings.rolling, pit_strings.rolling, pit_strings.rolling}, pit_strings.current_bars, 3, 4, 31},
         {pit_strings.stabilizer, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.soft, 0}, {1, 0, race_strings.medium, 0}, {1, 0, race_strings.hard, 0}}, {pit_strings.defaults, pit_strings.rolling, pit_strings.rolling, pit_strings.rolling}, pit_strings.current_bars, 3, 4, 32},
     }},
    {3,
     {
         {pit_strings.computer, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.tuned_rom, 0}}, {pit_strings.defaults, pit_strings.sports_computer}, pit_strings.current_computer, 4, 2, 20},
         {pit_strings.turbine, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.spec_one, 0}, {1, 0, race_strings.spec_two, 0}, {1, 0, race_strings.spec_three, 0}, {1, 0, race_strings.spec_four, 0}}, {pit_strings.defaults, pit_strings.light_turbo, pit_strings.racing_turbo, pit_strings.drag_turbo, pit_strings.speed_turbo}, pit_strings.current_turbine, 5, 5, 35},
         {pit_strings.tuning, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.stage_one, 0}, {1, 0, race_strings.stage_two, 0}, {1, 0, race_strings.stage_three, 0}}, {pit_strings.defaults, pit_strings.light_turbo, pit_strings.light_tuning, pit_strings.heavy_tuning}, pit_strings.current_tuning, 5, 4, 27},
     }},
    {4,
     {
         {pit_strings.gear_type, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.close_ratio, 0}, {1, 0, race_strings.super_close, 0}, {1, 0, race_strings.racing_support, 0}}, {pit_strings.defaults, pit_strings.close_ratio, pit_strings.super_close, pit_strings.custom_ratio}, pit_strings.current_transmission, 7, 4, 23},
         {pit_strings.flywheel, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.sports, 0}, {1, 0, race_strings.semi_racing, 0}, {1, 0, race_strings.racing, 0}}, {pit_strings.defaults, pit_strings.response, pit_strings.response, pit_strings.response}, pit_strings.current_flywheel, 6, 4, 22},
         {pit_strings.clutch, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.single, 0}, {1, 0, race_strings.twin, 0}, {1, 0, race_strings.triple, 0}}, {pit_strings.defaults, pit_strings.power_clutch, pit_strings.twin_clutch, pit_strings.triple_clutch}, pit_strings.current_clutch, 8, 4, 18},
         {pit_strings.drive_shaft, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.carbon, 0}}, {pit_strings.defaults, pit_strings.carbon_shaft}, pit_strings.current_shaft, 9, 2, 29},
     }},
    {2,
     {
         {pit_strings.muffler, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.sports, 0}, {1, 0, race_strings.semi_racing, 0}, {1, 0, race_strings.racing, 0}}, {pit_strings.defaults, pit_strings.sports_muffler, pit_strings.competition_muffler, pit_strings.racing_muffler}, pit_strings.current_muffler, 10, 4, 26},
         {pit_strings.intercooler, {{1, 0, race_strings.normal, 0}, {1, 0, race_strings.sports, 0}, {1, 0, race_strings.racing, 0}}, {pit_strings.defaults, pit_strings.high_capacity, pit_strings.high_capacity}, pit_strings.current_intercooler, 11, 3, 24},
     }},
};

uint32 packet_triangle_left(uint8 *ordering, sint32 x, sint32 y, uint32 color)
{
    FUNCTION_MARKER(0x8003B690, "GTMAIN.EXE");
    uint32 coordinates[3] = {(uint16)x | (uint32)y << 16, (uint16)((uint32)x + 6) | ((uint32)y - 6) << 16, (uint16)((uint32)x + 6) | ((uint32)y + 6) << 16};
    return packet_flat_triangle_draw(ordering, coordinates, color);
}

sint32 menu_name_field_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity)
{
    uint32 left, pulse, arrow_x, bottom;
    char prefix[32];
    uint32 color;
    sint16 corners[4];
    FUNCTION_MARKER(0x8003C6C8, "GTMAIN.EXE");
    left = (uint32)x - (request->width >> 1);
    pulse = (uint8)menu_pulse_component(2, intensity);
    memcpy(prefix, request->text, request->cursor);
    prefix[request->cursor] = 0;
    arrow_x = left + font_string_width_measure(2, prefix);
    packet_triangle_up(ordering, arrow_x, (uint32)y + 27, pulse);
    packet_triangle_down(ordering, arrow_x, (uint32)y + 8, pulse);
    bottom = (uint32)y + 26;
    corners[0] = (sint16)left;
    corners[1] = (sint16)bottom;
    corners[3] = (sint16)bottom;
    corners[2] = (sint16)(request->width + left - 1);
    color = menu_gray(intensity >> 2);
    packet_outline_draw(ordering, corners, color);
    text_font(2);
    return font_string_draw(ordering, left, (uint32)y + 8, request->text);
}

sint32 menu_scene_model_draw(uint8 *ordering, sint16 x, sint16 y, sint16 camera_y, sint16 camera_x, sint16 camera_z, sint16 model_y, sint16 model_x, sint16 model_z, uint32 position_x, uint32 position_y, uint32 position_z, uint32 offset_y, const CAR_GEOMETRY *model, uint32 unused, uint16 palette, uint32 command, uint16 page, sint16 projection, uint16 scale_x, uint16 scale_y)
{
    FUNCTION_MARKER(0x8003CF14, "GTMAIN.EXE");
    SCENE_VIEW view = {.right = 320, .bottom = 240, .center_x = x, .center_y = y, .margin_x = 64, .margin_y = 64, .distance = projection};
    view_projection_prepare(&view);
    view_projection_prepare(&view);
    preview_camera_set(&view, camera_x, camera_y, camera_z);
    render_view_copy(&view);
    render_fog_set(0, 256, 0);
    view_projection_bind(&view);
    geometry_workspace.reflection_mask = 0x10000000;
    geometry_workspace.reflection_shift = (sint16)6;
    geometry_workspace.palette_bias = (uint32)palette << 16;
    geometry_workspace.reflection_texture = page | (command | 32) << 16;
    geometry_workspace.attenuation = (sint16)0;
    geometry_workspace.reflection_x = scale_x;
    geometry_workspace.reflection_y = scale_y;
    preview_object_set(model_x, model_y, model_z, position_x, position_y, position_z, offset_y);
    geometry_workspace.winding = (sint16)0;
    geometry_workspace.draw_ordering = ordering;
    return model_transform_draw(model, 1);
}

uint32 menu_draw_callback_invoke(MENU_DRAW_CALLBACK callback, uint8 *ordering, sint32 x, sint32 y, sint32 intensity)
{
    FUNCTION_MARKER(0x8003D8F4, "GTMAIN.EXE");
    return callback(ordering, x, y, intensity);
}

uint32 menu_caption_style(sint32 intensity)
{
    uint32 color;
    FUNCTION_MARKER(0x8003D928, "GTMAIN.EXE");
    text_flags_set(2);
    text_font(2);
    color = menu_gray(intensity >> 1);
    return race_text_color_set(color);
}

uint32 menu_one_line_caption_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 intensity)
{
    sint32 width;
    FUNCTION_MARKER(0x8003D968, "GTMAIN.EXE");
    menu_caption_style(intensity);
    width = menu_caption_width_measure(text);
    return menu_caption_plain_draw(ordering, x - ((uint32)(width >> 1) - 160), (uint32)y + 114, text);
}

uint32 menu_selection_peak_update(PIT_PEAKS *state, const GEAR_SUMMARY *values, const ENGINE_SUMMARY *detail)
{
    uint32 value, changed;
    FUNCTION_MARKER(0x8004D78C, "GTMAIN.EXE");
    value = values->end_rpm[values->count - 1];
    if (state->rpm < (sint32)value)
        state->rpm = value;
    value = detail->peak_power;
    if ((uint32)state->power < value)
        state->power = (uint16)value;
    value = detail->peak_torque;
    changed = (uint32)state->torque < value;
    if (changed)
        state->torque = (uint16)value;
    return changed;
}

uint32 menu_selection_peak_reset(PIT_PEAKS *state)
{
    FUNCTION_MARKER(0x8004D7F8, "GTMAIN.EXE");
    *state = (PIT_PEAKS){1, 1, 1};
    return 1;
}

uint32 menu_parts_parameters_apply(uint32 category)
{
    FUNCTION_MARKER(0x80042C48, "GTMAIN.EXE");
    for (uint32 i = 0; i < sizeof(changes) / sizeof(changes[0]); ++i)
    {
        parts_menu.category = (uint16)category;
        if (changes[i].category == category)
        {
            part_action_run(changes[i].apply);
        }
    }
    return printf("status change ok.\n\n");
}

sint32 parts_parameter_level(sint32 minimum, sint32 maximum, sint32 value, sint32 count)
{
    sint32 width, distance, steps, product, level, restored, interval;
    FUNCTION_MARKER(0x800417AC, "GTMAIN.EXE");
    width = maximum - (uint32)minimum;
    distance = value - (uint32)minimum;
    if (!width)
        return 0;
    steps = (uint32)count - 1;
    product = distance * (uint32)steps;
    if (width == -1 && product == -2147483647 - 1)
        arithmetic_failure(6);
    level = product / width;
    product = level * (uint32)width;
    if (!steps)
        arithmetic_failure(7);
    if (steps == -1 && product == -2147483647 - 1)
        arithmetic_failure(6);
    restored = product / steps;
    if (steps == -1 && width == -2147483647 - 1)
        arithmetic_failure(6);
    interval = width / steps;
    product = interval * (uint32)steps;
    if (restored != distance)
    {
        printf("==================================================================\n");
        printf("  missing param : default <%d>   level<%d>=<%d>\n", value, (sint32)((uint32)level + 1), (sint32)((uint32)minimum + (uint32)restored));
        printf("==================================================================\n");
        product = interval * (uint32)steps;
    }
    if (product != width)
    {
        printf("==================================================================\n");
        printf("  missing level : min<%d> max<%d> levels<%d>\n", minimum, maximum, count);
        printf("==================================================================\n");
    }
    if (level < 0)
        level = 0;
    if (level >= count)
        level = steps;
    return level;
}

uint32 parts_rear_stabilizer_apply(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, part, minimum, maximum, value, count;
    sint32 category, level;
    FUNCTION_MARKER(0x80042598, "GTMAIN.EXE");
    table = parts_table(((sint16)parts_menu.category));
    offset = part_setting_offset_get(((sint16)parts_menu.category));
    part = race_roster.setup[0].equipment[offset / 2];
    if (!part)
        return 0xFFFFFFFF;
    record = part_record(table, part);
    level = parts_parameter_level(record[2], record[3], record[0], record[1]);
    race_roster.setup[0].axle[1].stabilizer_level = (uint8)level;
    value = record[0];
    race_roster.setup[0].axle[1].stabilizer = (uint8)value;
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    count = record[1];
    value = race_roster.setup[0].axle[1].stabilizer;
    printf("     Stabilizer R <%d> level<%d/%d>\n", value, (sint32)((uint32)level + 1), count);
    minimum = record[2];
    maximum = record[3];
    printf("                   min<%d> max<%d>\n", minimum, maximum);
    return 2;
}

uint32 parts_clutch_apply(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, part, value;
    sint32 category;
    FUNCTION_MARKER(0x80042B08, "GTMAIN.EXE");
    table = parts_table(((sint16)parts_menu.category));
    offset = part_setting_offset_get(((sint16)parts_menu.category));
    part = race_roster.setup[0].equipment[offset / 2];
    if (!part)
        return 0xFFFFFFFF;
    record = part_record(table, part);
    value = record[8];
    race_roster.setup[0].axle[0].clutch = (uint8)value;
    value = record[9];
    race_roster.setup[0].axle[1].clutch = (uint8)value;
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    value = race_roster.setup[0].axle[0].clutch;
    printf("          Cl F <%d>\n", value);
    value = race_roster.setup[0].axle[1].clutch;
    printf("             R <%d>\n", value);
    return 5;
}

sint32 parts_parameter_value(sint32 minimum, sint32 maximum, sint32 level, sint32 count)
{
    sint32 product, divisor, result;
    FUNCTION_MARKER(0x800419FC, "GTMAIN.EXE");
    product = level * (maximum - (uint32)minimum);
    divisor = (uint32)count - 1;
    if (!divisor)
        arithmetic_failure(7);
    if (divisor == -1 && product == -2147483647 - 1)
        arithmetic_failure(6);
    result = (uint32)minimum + (uint32)(product / divisor);
    if (result < minimum)
        result = minimum;
    if (maximum < result)
        result = maximum;
    return result;
}

sint32 parts_kind(uint32 category, uint32 selection)
{
    FUNCTION_MARKER(0x8006C0B8, "GTMAIN.EXE");
    static const uint8 offsets[39] = {16, 2, 16, 16, 16, 4, 14, 4, 4, 54, 4, 26, 0, 0, 0, 0, 3, 8, 8, 0, 18, 0, 6, 1, 18, 1, 18, 19, 0, 6, 0, 6, 6, 56, 6, 43, 0, 0, 0};
    const PART_SECTION *table = parts_table(category);
    if (offsets[category] >= table->stride)
        game_failure("part type", category);
    return (sint8)part_record(table, selection)[offsets[category]];
}

uint32 parts_suspension_options_initialize(void)
{
    const uint8 *record;
    uint32 first, second, third, fourth, offset, part;
    uint32 value, front = 0, rear = 0;
    sint32 category, kind;
    FUNCTION_MARKER(0x80041A68, "GTMAIN.EXE");
    first = parts_menu.adjust.groups[0].rows[0].flags;
    parts_menu.adjust.groups[0].rows[0].flags = (uint8)(first | 32);
    second = parts_menu.adjust.groups[0].rows[1].flags;
    third = parts_menu.adjust.groups[0].rows[2].flags;
    parts_menu.adjust.groups[0].rows[1].flags = (uint8)(second | 32);
    fourth = parts_menu.adjust.groups[0].rows[3].flags;
    parts_menu.adjust.groups[0].rows[2].flags = (uint8)(third | 32);
    category = (sint16)parts_menu.category;
    parts_menu.adjust.groups[0].rows[3].flags = (uint8)(fourth | 32);
    offset = part_setting_offset_get(category);
    part = race_roster.setup[0].equipment[offset / 2];
    if (part)
    {
        record = part_record(parts_table(33), part);
        front = (uint32)menu_range_index(record[30], record[31], race_roster.specs[0].suspension[0][5], record[38]) + 1;
        rear = (uint32)menu_range_index(record[45], record[46], race_roster.specs[0].suspension[1][5], record[53]) + 1;
        kind = parts_kind(33, part);
        if (kind == 2)
        {
            first = parts_menu.adjust.groups[0].rows[0].flags;
            parts_menu.adjust.groups[0].rows[0].flags = (uint8)(first & 31);
        }
        if (kind == 1 || kind == 2)
        {
            second = parts_menu.adjust.groups[0].rows[1].flags;
            parts_menu.adjust.groups[0].rows[1].flags = (uint8)(second & 31);
        }
        if (kind == 0 || kind == 1 || kind == 2)
        {
            third = parts_menu.adjust.groups[0].rows[2].flags;
            fourth = parts_menu.adjust.groups[0].rows[3].flags;
            parts_menu.adjust.groups[0].rows[2].flags = (uint8)(third & 31);
            parts_menu.adjust.groups[0].rows[3].flags = (uint8)(fourth & 31);
        }
    }
    value = race_roster.specs[0].suspension[0][0];
    parts_menu.adjust.groups[0].rows[0].values[0] = (sint16)value;
    value = race_roster.specs[0].suspension[1][0];
    parts_menu.adjust.groups[0].rows[0].values[1] = (sint16)value;
    value = race_roster.specs[0].ride_height[0];
    parts_menu.adjust.groups[0].rows[1].values[0] = (sint16)value;
    value = race_roster.specs[0].ride_height[1];
    parts_menu.adjust.groups[0].rows[1].values[1] = (sint16)value;
    value = race_roster.specs[0].camber[0];
    parts_menu.adjust.groups[0].rows[3].values[0] = (sint16)value;
    value = race_roster.specs[0].camber[1];
    parts_menu.adjust.groups[0].rows[2].values[0] = (sint16)front;
    parts_menu.adjust.groups[0].rows[2].values[1] = (sint16)rear;
    parts_menu.adjust.groups[0].rows[3].values[1] = (sint16)value;
    return 0;
}

uint32 parts_front_stabilizer_options_for_category(sint32 category)
{
    const uint8 *record;
    uint32 offset, part, flags, level = 0;
    uint32 index;
    FUNCTION_MARKER(0x80041C88, "GTMAIN.EXE");
    offset = part_setting_offset_get(category);
    part = race_roster.setup[0].equipment[offset / 2];
    if (part)
    {
        record = part_record(parts_table(31), part);
        index = menu_range_index(record[2], record[3], race_roster.specs[0].suspension[0][1], record[1]);
        flags = parts_menu.adjust.groups[0].rows[4].flags;
        level = index + 1;
        parts_menu.adjust.groups[0].rows[4].flags = (uint8)(flags & 31);
    }
    else
    {
        flags = parts_menu.adjust.groups[0].rows[4].flags;
        parts_menu.adjust.groups[0].rows[4].flags = (uint8)(flags | 32);
    }
    parts_menu.adjust.groups[0].rows[4].values[0] = (sint16)level;
    return 1;
}

uint32 parts_rear_stabilizer_options_initialize(void)
{
    FUNCTION_MARKER(0x80041D48, "GTMAIN.EXE");
    return rear_stabilizer_level_read(((sint16)parts_menu.category));
}

uint32 parts_brake_options_for_category(sint32 category)
{
    const uint8 *record;
    uint32 offset, part, flags;
    uint32 index;
    FUNCTION_MARKER(0x80041DFC, "GTMAIN.EXE");
    offset = part_setting_offset_get(category);
    part = race_roster.setup[0].equipment[offset / 2];
    if (part)
    {
        record = part_record(parts_table(17), part);
        index = menu_range_index(record[2], record[3], race_roster.specs[0].brakes[0], record[4]);
        parts_menu.adjust.groups[0].rows[5].values[0] = (sint16)(index + 1);
        index = menu_range_index(record[5], record[6], race_roster.specs[0].brakes[1], record[7]);
        flags = parts_menu.adjust.groups[0].rows[5].flags;
        parts_menu.adjust.groups[0].rows[5].values[1] = (sint16)(index + 1);
        parts_menu.adjust.groups[0].rows[5].flags = (uint8)(flags & 31);
    }
    else
    {
        flags = parts_menu.adjust.groups[0].rows[5].flags;
        parts_menu.adjust.groups[0].rows[5].values[0] = (sint16)0;
        parts_menu.adjust.groups[0].rows[5].values[1] = (sint16)0;
        parts_menu.adjust.groups[0].rows[5].flags = (uint8)(flags | 32);
    }
    return 2;
}

uint32 parts_turbo_options_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, part, flags, level = 0;
    FUNCTION_MARKER(0x80041EFC, "GTMAIN.EXE");
    table = parts_table(35);
    offset = part_setting_offset_get(35);
    part = race_roster.setup[0].equipment[offset / 2];
    if (part)
    {
        flags = parts_menu.adjust.groups[1].rows[0].flags;
        parts_menu.adjust.groups[1].rows[0].flags = (uint8)(flags & 31);
        record = part_record(table, part);
        level = race_roster.setup[0].boost - record[23] + 1;
    }
    else
    {
        flags = parts_menu.adjust.groups[1].rows[0].flags;
        parts_menu.adjust.groups[1].rows[0].flags = (uint8)(flags | 32);
    }
    parts_menu.adjust.groups[1].rows[0].values[0] = (sint16)level;
    return 2;
}

uint32 parts_spring_ranges_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, current, part, value;
    FUNCTION_MARKER(0x80042CB8, "GTMAIN.EXE");
    table = parts_table(33);
    offset = part_setting_offset_get(33);
    current = race_roster.setup[0].axle[0].spring;
    part = race_roster.setup[0].equipment[offset / 2];
    parts_menu.spring[0].value = (sint16)current;
    current = race_roster.setup[0].axle[1].spring;
    parts_menu.spring[1].value = (sint16)current;
    record = part_record(table, part);
    value = record[28];
    parts_menu.spring[0].minimum = (sint16)value;
    value = record[29];
    parts_menu.spring[0].maximum = (sint16)value;
    value = record[43];
    parts_menu.spring[1].minimum = (sint16)value;
    value = record[44];
    parts_menu.spring[1].maximum = (sint16)value;
    return value;
}

uint32 parts_ride_height_ranges_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, current, part, value;
    FUNCTION_MARKER(0x80042D50, "GTMAIN.EXE");
    table = parts_table(33);
    offset = part_setting_offset_get(33);
    current = race_roster.setup[0].axle[0].ride_height;
    part = race_roster.setup[0].equipment[offset / 2];
    parts_menu.height[0].value = (sint16)current;
    current = race_roster.setup[0].axle[1].ride_height;
    parts_menu.height[1].value = (sint16)current;
    record = part_record(table, part);
    value = record[26];
    parts_menu.height[0].minimum = (sint16)value;
    value = record[27];
    parts_menu.height[0].maximum = (sint16)value;
    value = record[41];
    parts_menu.height[1].minimum = (sint16)value;
    value = record[42];
    parts_menu.height[1].maximum = (sint16)value;
    return value;
}

uint32 parts_damper_ranges_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, part, current, value;
    FUNCTION_MARKER(0x80042DE8, "GTMAIN.EXE");
    table = parts_table(33);
    offset = part_setting_offset_get(33);
    part = race_roster.setup[0].equipment[offset / 2];
    current = race_roster.setup[0].axle[0].damper_level;
    parts_menu.damper[0].minimum = (sint16)1;
    parts_menu.damper[0].value = (sint16)(current + 1);
    record = part_record(table, part);
    value = record[38];
    parts_menu.damper[0].maximum = (sint16)value;
    current = race_roster.setup[0].axle[1].damper_level;
    parts_menu.damper[1].minimum = (sint16)1;
    parts_menu.damper[1].value = (sint16)(current + 1);
    value = record[53];
    parts_menu.damper[1].maximum = (sint16)value;
    return value;
}

uint32 parts_turbo_range_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, current, value;
    FUNCTION_MARKER(0x800430BC, "GTMAIN.EXE");
    table = parts_table(35);
    offset = part_setting_offset_get(35);
    current = race_roster.setup[0].boost;
    record = part_record(table, race_roster.setup[0].equipment[offset / 2]);
    parts_menu.boost[0].value = (sint16)current;
    value = record[23];
    parts_menu.boost[0].minimum = (sint16)value;
    parts_menu.boost[0].bias = (sint16)(value - 1);
    value = record[24];
    parts_menu.boost[0].maximum = (sint16)value;
    return value;
}

uint32 parts_gear_ranges_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, part, current, minimum, maximum;
    uint32 index, count;
    PIT_FIELD *descriptor;
    FUNCTION_MARKER(0x80043140, "GTMAIN.EXE");
    table = parts_table(23);
    offset = part_setting_offset_get(23);
    part = race_roster.setup[0].equipment[offset / 2];
    const char *const labels[] = {race_strings.first, race_strings.second, race_strings.third, race_strings.fourth, race_strings.fifth, race_strings.sixth, race_strings.seventh};
    parts_menu.gear[0].label = labels[0];
    current = race_roster.setup[0].gears[0];
    record = part_record(table, part);
    for (index = 0; index < 7; ++index)
    {
        descriptor = &parts_menu.gear[index];
        descriptor->value = (sint16)current;
        minimum = 0;
        memcpy(&minimum, record + 18 + index * 4, 2);
        descriptor->minimum = (sint16)minimum;
        maximum = 0;
        memcpy(&maximum, record + 20 + index * 4, 2);
        if (index < 6)
            descriptor[1].label = labels[index + 1];
        descriptor->maximum = (sint16)maximum;
        if (index < 6)
            current = race_roster.setup[0].gears[index + 1];
    }
    count = record[0];
    if (count < 5 || count > 7)
        game_failure("transmission count", count);
    descriptor = &parts_menu.gear[count];
    parts_menu.selector.count = (sint8)(count + 1);
    descriptor->label = race_strings.final_drive;
    descriptor->value = race_roster.setup[0].gears[7];
    minimum = 0;
    memcpy(&minimum, record + 46, 2);
    descriptor->minimum = (sint16)minimum;
    maximum = 0;
    memcpy(&maximum, record + 48, 2);
    descriptor->maximum = (sint16)maximum;
    return count;
}

/* Unindexed original entry GTMAIN.EXE:80041FB0, frozen inventory unchanged */
uint32 parts_transmission_options_initialize(void)
{
    uint32 offset, flags;
    offset = part_setting_offset_get(((sint16)parts_menu.category));
    flags = parts_menu.adjust.groups[1].rows[1].flags;
    flags = (uint32)race_roster.setup[0].equipment[offset / 2] ? flags & 31 : flags | 32;
    return parts_transmission_options_finish(flags);
}

/* Unindexed original entry GTMAIN.EXE:800420CC, frozen inventory unchanged */
uint32 parts_clutch_options_initialize(void)
{
    uint32 offset, part, flags, value;
    offset = part_setting_offset_get(((sint16)parts_menu.category));
    part = race_roster.setup[0].equipment[offset / 2];
    flags = parts_menu.adjust.groups[2].rows[0].flags;
    parts_menu.adjust.groups[2].rows[0].flags = (uint8)(part ? flags & 31 : flags | 32);
    value = race_roster.specs[0].clutch[0];
    parts_menu.adjust.groups[2].rows[0].values[0] = (sint16)value;
    value = race_roster.specs[0].clutch[1];
    parts_menu.adjust.groups[2].rows[0].values[1] = (sint16)value;
    return 4;
}

sint32 parts_all_options_initialize(void)
{
    FUNCTION_MARKER(0x80042BF8, "GTMAIN.EXE");
    for (uint32 i = 0; i < sizeof(changes) / sizeof(changes[0]); ++i)
    {
        parts_menu.category = changes[i].category;
        part_action_run(changes[i].initialize);
    }
    return -1;
}

uint32 parts_camber_apply(void)
{
    uint32 value;
    FUNCTION_MARKER(0x80043594, "GTMAIN.EXE");
    value = (uint16)parts_menu.camber[0].value;
    race_roster.setup[0].axle[0].camber = (uint8)value;
    value = (uint16)parts_menu.camber[1].value;
    race_roster.setup[0].axle[1].camber = (uint8)value;
    return value;
}

uint32 parts_stabilizer_levels_apply(void)
{
    const uint8 *record;
    const PART_SECTION *front_table, *rear_table;
    uint32 front_offset, rear_offset;
    uint32 front_part, rear_part, result;
    sint32 rear_index, level;
    FUNCTION_MARKER(0x800435C4, "GTMAIN.EXE");
    front_table = parts_table(31);
    rear_table = parts_table(32);
    front_offset = part_setting_offset_get(31);
    rear_offset = part_setting_offset_get(32);
    front_part = race_roster.setup[0].equipment[front_offset / 2];
    rear_part = race_roster.setup[0].equipment[rear_offset / 2];
    rear_index = (sint32)rear_part - 1;
    result = rear_part;
    if ((sint32)front_part - 1 >= 0)
    {
        level = parts_menu.stabilizer[0].value - 1;
        record = part_record(front_table, front_part);
        race_roster.setup[0].axle[0].stabilizer_level = (uint8)level;
        result = parts_parameter_value(record[2], record[3], level, record[1]);
        race_roster.setup[0].axle[0].stabilizer = (uint8)result;
    }
    if (rear_index >= 0)
    {
        level = parts_menu.stabilizer[1].value - 1;
        record = part_record(rear_table, rear_part);
        race_roster.setup[0].axle[1].stabilizer_level = (uint8)level;
        result = parts_parameter_value(record[2], record[3], level, record[1]);
        race_roster.setup[0].axle[1].stabilizer = (uint8)result;
    }
    return result;
}

uint32 parts_brake_levels_apply(void)
{
    const uint8 *record;
    const PART_SECTION *table;
    uint32 offset, part, result;
    sint32 level;
    FUNCTION_MARKER(0x800436D8, "GTMAIN.EXE");
    table = parts_table(17);
    offset = part_setting_offset_get(17);
    level = parts_menu.brake[0].value;
    part = race_roster.setup[0].equipment[offset / 2];
    --level;
    race_roster.setup[0].axle[0].brake_level = (uint8)level;
    record = part_record(table, part);
    result = parts_parameter_value(record[2], record[3], level, record[4]);
    race_roster.setup[0].axle[0].brake = (uint8)result;
    level = parts_menu.brake[1].value;
    --level;
    race_roster.setup[0].axle[1].brake_level = (uint8)level;
    result = parts_parameter_value(record[5], record[6], level, record[7]);
    race_roster.setup[0].axle[1].brake = (uint8)result;
    return result;
}

uint32 parts_turbo_selection_apply(void)
{
    FUNCTION_MARKER(0x80043798, "GTMAIN.EXE");
    return parts_turbo_value_apply(&race_roster.setup[0], ((uint16)parts_menu.boost[0].value));
}

uint32 parts_turbo_value_apply(CAR_SETUP *context, uint32 value)
{
    FUNCTION_MARKER(0x800437A8, "GTMAIN.EXE");
    context->boost = (uint8)value;
    return player_configuration_build();
}

uint32 parts_gear_values_apply(void)
{
    sint32 count;
    uint32 index = 0, value;
    FUNCTION_MARKER(0x800437C8, "GTMAIN.EXE");
    count = parts_menu.selector.count - 1;
    if (count > 0)
    {
        do
        {
            value = (uint16)parts_menu.gear[index].value;
            race_roster.setup[0].gears[index] = (uint16)value;
            ++index;
        } while ((sint32)index < count);
    }
    value = (uint16)parts_menu.gear[count].value;
    race_roster.setup[0].gears[7] = (uint16)value;
    return value;
}

uint32 parts_clutch_values_apply(void)
{
    uint32 value;
    FUNCTION_MARKER(0x80043840, "GTMAIN.EXE");
    value = (uint16)parts_menu.downforce[0].value;
    race_roster.setup[0].axle[0].clutch = (uint8)value;
    value = (uint16)parts_menu.downforce[1].value;
    race_roster.setup[0].axle[1].clutch = (uint8)value;
    return value;
}

uint32 parts_options_select(sint32 group, sint32 selection)
{
    FUNCTION_MARKER(0x80043870, "GTMAIN.EXE");
    part_action_run(pit_adjustment(group, selection)->initialize);
    return 0;
}

uint32 parts_options_apply(sint32 group, sint32 selection)
{
    FUNCTION_MARKER(0x800438EC, "GTMAIN.EXE");
    part_action_run(pit_adjustment(group, selection)->apply);
    player_configuration_build();
    return 0;
}
