#include <stdio.h>
#include <string.h>

#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

/* GTMAIN.EXE 80041D50 */
uint32 rear_stabilizer_level_read(sint32 category)
{
    uint32 offset = part_setting_offset_get(category);
    uint32 part = race_roster.setup[0].equipment[offset / 2], level = 0;
    if (part)
    {
        const uint8 *record = part_record(parts_table(32), part);
        uint32 flags;
        uint32 index = menu_range_index(record[2], record[3], race_roster.specs[0].suspension[1][1], record[1]);
        flags = parts_menu.adjust.groups[0].rows[4].flags;
        level = index + 1;
        parts_menu.adjust.groups[0].rows[4].flags = (uint8)(flags & 31);
    }
    parts_menu.adjust.groups[0].rows[4].values[1] = (sint16)level;
    return 1;
}

/* GTMAIN.EXE 80042478 */
uint32 front_stabilizer_apply(void)
{
    const uint8 *record;
    const PART_SECTION *table = parts_table((sint16)parts_menu.category);
    sint32 category;
    uint32 level;
    uint32 offset = part_setting_offset_get(((sint16)parts_menu.category));
    uint32 part = race_roster.setup[0].equipment[offset / 2], minimum, maximum, value, count;
    if (!part)
        return 0xFFFFFFFF;
    record = part_record(table, part);
    level = parts_parameter_level(record[2], record[3], record[0], record[1]);
    race_roster.setup[0].axle[0].stabilizer_level = (uint8)level;
    value = record[0];
    race_roster.setup[0].axle[0].stabilizer = (uint8)value;
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    count = record[1];
    value = race_roster.setup[0].axle[0].stabilizer;
    printf("     Stabilizer F <%d> level<%d/%d>\n", value, (sint32)(level + 1), count);
    minimum = record[2];
    maximum = record[3];
    printf("                   min<%d> max<%d>\n", minimum, maximum);
    return 1;
}

/* GTMAIN.EXE 8004283C */
uint32 turbo_setup_apply(void)
{
    const PART_SECTION *table = parts_table((sint16)parts_menu.category);
    sint32 category;
    uint32 offset = part_setting_offset_get(((sint16)parts_menu.category));
    uint32 part = race_roster.setup[0].equipment[offset / 2], value;
    if (!part)
        return 0xFFFFFFFF;
    value = part_record(table, part)[16];
    race_roster.setup[0].boost = (uint8)value;
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    value = race_roster.setup[0].boost;
    printf("     WasteGate <%d>\n", value);
    return 3;
}

/* GTMAIN.EXE 80042910 */
uint32 gear_setup_apply(void)
{
    const uint8 *record;
    const PART_SECTION *table = parts_table((sint16)parts_menu.category);
    sint32 category;
    uint32 offset = part_setting_offset_get(((sint16)parts_menu.category));
    uint32 part = race_roster.setup[0].equipment[offset / 2], value, index;
    if (!part)
        return 0xFFFFFFFF;
    record = part_record(table, part);
    value = record[0];
    race_roster.setup[0].gear_count = (uint8)value;
    for (index = 0; index < 8; ++index)
    {
        value = 0;
        memcpy(&value, record + 2 + 2 * index, 2);
        race_roster.setup[0].gears[index] = (uint16)value;
    }
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    value = race_roster.setup[0].gear_count;
    printf("          gear <%d>\n", value);
    for (index = 0; index < 8; ++index)
    {
        value = race_roster.setup[0].gears[index];
        static const char *const formats[8] = {"           1st <%d>\n", "           2nd <%d>\n", "           3rd <%d>\n", "           4th <%d>\n", "           5th <%d>\n", "           6th <%d>\n", "           7th <%d>\n", "         final <%d>\n"};
        printf(formats[index], value);
    }
    return 4;
}

/* GTMAIN.EXE 80043410 */
uint32 damper_values_apply(void)
{
    const uint8 *record;
    static const uint8 source_offsets[8] = {30, 34, 32, 36, 45, 49, 47, 51};
    static const uint8 positions[4] = {0, 2, 1, 3};
    const PART_SECTION *table = parts_table(33);
    uint32 offset = part_setting_offset_get(33);
    sint32 level = parts_menu.damper[0].value - 1;
    uint32 part = race_roster.setup[0].equipment[offset / 2], count, result, index;
    race_roster.setup[0].axle[0].damper_level = (uint8)level;
    record = part_record(table, part);
    count = record[38];
    for (index = 0; index < 4; ++index)
    {
        result = parts_parameter_value(record[source_offsets[index]], record[source_offsets[index] + 1], level, count);
        race_roster.setup[0].axle[index / 4].dampers[positions[index % 4]] = (uint8)result;
    }
    level = parts_menu.damper[1].value - 1;
    race_roster.setup[0].axle[1].damper_level = (uint8)level;
    count = record[53];
    for (index = 4; index < 8; ++index)
    {
        result = parts_parameter_value(record[source_offsets[index]], record[source_offsets[index] + 1], level, count);
        race_roster.setup[0].axle[index / 4].dampers[positions[index % 4]] = (uint8)result;
    }
    return result;
}

/* GTMAIN.EXE 80042158 */
uint32 suspension_setup_apply(void)
{
    const uint8 *record;
    static const uint8 initial_sources[6] = {12, 19, 11, 18, 10, 17};
    static const uint8 damper_sources[8] = {13, 15, 14, 16, 20, 22, 21, 23};
    CAR_SETUP *setup = &race_roster.setup[0];
    static const uint8 initial_order[6] = {4, 5, 2, 3, 0, 1};
    uint8 *diagnostic[] = {&setup->axle[0].camber, &setup->axle[1].camber, &setup->axle[0].ride_height, &setup->axle[1].ride_height, &setup->axle[0].spring, &setup->axle[1].spring, &setup->axle[0].dampers[0], &setup->axle[0].dampers[2], &setup->axle[0].dampers[1], &setup->axle[0].dampers[3], &setup->axle[1].dampers[0], &setup->axle[1].dampers[2], &setup->axle[1].dampers[1], &setup->axle[1].dampers[3]};
    static const char *const diagnostic_formats[] = {"     Camber     F <%d>\n", "                R <%d>\n", "     RideHeight F <%d>\n", "                R <%d>\n", "     Spring     F <%d>\n", "                R <%d>\n", "     Damper F1Bump F <%d>\n", "            F2Bump F <%d>\n", "             F1Rev F <%d>\n", "             F2Rev F <%d>\n", "     Damper F1Bump R <%d>\n", "            F2Bump R <%d>\n", "             F1Rev R <%d>\n", "             F2Rev R <%d>\n"};
    const PART_SECTION *table = parts_table((sint16)parts_menu.category);
    sint32 category;
    uint32 offset = part_setting_offset_get(((sint16)parts_menu.category));
    uint32 part = race_roster.setup[0].equipment[offset / 2], index, value, result;
    if (!part)
        return 0xFFFFFFFF;
    record = part_record(table, part);
    for (index = 0; index < 6; ++index)
    {
        value = record[initial_sources[index]];
        *diagnostic[initial_order[index]] = (uint8)value;
    }
    result = parts_parameter_level(record[30], record[31], record[13], record[38]);
    race_roster.setup[0].axle[0].damper_level = (uint8)result;
    result = parts_parameter_level(record[45], record[46], record[20], record[53]);
    race_roster.setup[0].axle[1].damper_level = (uint8)result;
    for (index = 0; index < 8; ++index)
    {
        value = record[damper_sources[index]];
        *diagnostic[index + 6] = (uint8)value;
    }
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    for (index = 0; index < 14; ++index)
    {
        value = *diagnostic[index];
        printf(diagnostic_formats[index], value);
    }
    return 0;
}

/* GTMAIN.EXE 800426B8 */
uint32 brake_setup_apply(void)
{
    const uint8 *record;
    const PART_SECTION *table = parts_table((sint16)parts_menu.category);
    sint32 category;
    uint32 level;
    uint32 offset = part_setting_offset_get(((sint16)parts_menu.category));
    uint32 part = race_roster.setup[0].equipment[offset / 2], minimum, maximum, value, count;
    if (!part)
        return 0xFFFFFFFF;
    printf("---------------- CARINFMODIFY parameter -----------------\n");
    category = (sint16)parts_menu.category;
    printf(" <CARINF___%d> parts No.<%d>  effects  as follows....\n", category, part);
    record = part_record(table, part);
    level = parts_parameter_level(record[2], record[3], record[0], record[4]);
    race_roster.setup[0].axle[0].brake_level = (uint8)level;
    value = record[0];
    race_roster.setup[0].axle[0].brake = (uint8)value;
    count = record[4];
    value = race_roster.setup[0].axle[0].brake;
    printf("     ABS F <%d> level<%d/%d>\n", value, (sint32)(level + 1), count);
    minimum = record[2];
    maximum = record[3];
    printf("                   min<%d> max<%d>\n", minimum, maximum);
    level = parts_parameter_level(record[5], record[6], record[1], record[7]);
    race_roster.setup[0].axle[1].brake_level = (uint8)level;
    value = record[1];
    race_roster.setup[0].axle[1].brake = (uint8)value;
    count = record[7];
    value = race_roster.setup[0].axle[1].brake;
    printf("     ABS R <%d> level<%d/%d>\n", value, (sint32)(level + 1), count);
    minimum = record[5];
    maximum = record[6];
    printf("                   min<%d> max<%d>\n", minimum, maximum);
    return 2;
}

/* GTMAIN.EXE 80043020 */
uint32 brake_ranges_initialize(void)
{
    const uint8 *record;
    const PART_SECTION *table = parts_table(17);
    uint32 offset = part_setting_offset_get(17);
    uint32 part = race_roster.setup[0].equipment[offset / 2], value;
    value = race_roster.setup[0].axle[0].brake_level;
    parts_menu.brake[0].minimum = (sint16)1;
    parts_menu.brake[0].value = (sint16)(value + 1);
    record = part_record(table, part);
    value = record[4];
    parts_menu.brake[0].maximum = (sint16)value;
    value = race_roster.setup[0].axle[1].brake_level;
    parts_menu.brake[1].minimum = (sint16)1;
    parts_menu.brake[1].value = (sint16)(value + 1);
    value = record[7];
    parts_menu.brake[1].maximum = (sint16)value;
    return value;
}

/* GTMAIN.EXE 800433E0 */
uint32 height_values_apply(void)
{
    uint32 value = (uint16)parts_menu.height[0].value;
    race_roster.setup[0].axle[0].ride_height = (uint8)value;
    value = (uint16)parts_menu.height[1].value;
    race_roster.setup[0].axle[1].ride_height = (uint8)value;
    return value;
}

uint32 parts_gearing_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, sint32 graph_x, sint32 graph_y)
{
    sint16 corners[4];
    char text[48];
    static const char *const shifts[] = {race_strings.second, race_strings.third, race_strings.fourth, race_strings.fifth, race_strings.sixth, race_strings.seventh};
    GEAR_SUMMARY summary;
    sint16 scale[4] = {110, 74, 350, 1};
    uint32 argument, length, color;
    uint32 maximum;
    sint32 palette;
    uint32 bottom = (uint32)y + 80;
    sint32 label_y = graph_y;
    sint32 gears, gear, tick, numerator, plot_limit, half = intensity >> 1;
    FUNCTION_MARKER(0x8004C568, "GTMAIN.EXE");
    text_flags_set(1);
    color = menu_gray(intensity - (uint32)(intensity >> 2));
    corners[0] = (sint16)x;
    corners[1] = (sint16)y;
    corners[2] = (sint16)((uint32)x + 1);
    corners[3] = (sint16)((uint32)y + 79);
    packet_rectangle_draw(ordering, corners, color);
    corners[0] = (sint16)x;
    corners[1] = (sint16)((uint32)y + 78);
    corners[2] = (sint16)((uint32)x + 109);
    corners[3] = (sint16)((uint32)y + 79);
    packet_rectangle_draw(ordering, corners, color);
    race_text_color_set(color);
    menu_text_cells_draw(ordering, (uint32)x + 4, (uint32)y - 4, race_strings.rpm, 7, 1);
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 94, (uint32)y + 69, race_strings.mph, 0, 0);
    race_gearing_summary(&race_roster.specs[0], &summary);
    gears = summary.count;
    maximum = summary.end_rpm[gears - 1];
    scale[3] = (sint16)maximum;
    race_text_color_set(menu_palette_color_get(7, half));
    for (gear = 0; gear < gears; ++gear)
    {
        palette = 2;
        if (selection == gear)
        {
            parts_graph_line_draw(ordering, x, bottom, 0, summary.end_rpm[gear], summary.end_speed[gear], summary.end_rpm[gear], scale, 7, half);
            argument = summary.end_rpm[gear];
            snprintf(text, sizeof(text), "%d", (sint32)argument);
            length = (uint32)strlen(text);
            argument = summary.end_rpm[gear];
            if (!maximum)
                game_failure("Original gearing division trap", 0x8004C568);
            menu_text_cells_draw(ordering, x - (length * 7 + 1), (sint32)(bottom - 74 * argument / maximum - 4), text, 7, 1);
            parts_graph_line_draw(ordering, x, bottom, 0, summary.start_rpm[gear], summary.start_speed[gear], summary.start_rpm[gear], scale, 7, half);
            argument = summary.start_rpm[gear];
            snprintf(text, sizeof(text), "%d", (sint32)argument);
            length = (uint32)strlen(text);
            argument = summary.start_rpm[gear];
            if (!maximum)
                game_failure("Original gearing division trap", 0x8004C568);
            menu_text_cells_draw(ordering, x - (length * 7 + 1), (sint32)(bottom - 74 * argument / maximum - 4), text, 7, 1);
            palette = 4;
        }
        parts_graph_line_draw(ordering, x, bottom, summary.start_speed[gear], summary.start_rpm[gear], summary.end_speed[gear], summary.end_rpm[gear], scale, palette, intensity);
    }
    race_text_color_set(menu_palette_color_get(6, intensity >> 2));
    plot_limit = 80 * maximum / 74;
    numerator = 11000;
    for (tick = 100; tick < 400; tick += 100, numerator += 11000)
    {
        parts_graph_line_draw(ordering, x, bottom, tick, 0, tick, plot_limit, scale, 5, half);
        argument = tick;
        snprintf(text, sizeof(text), "%d", (sint32)argument);
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), x + (uint32)(numerator / 350) - 16, bottom, text, 0, 0);
    }
    numerator = 148000;
    for (tick = 2000; tick < (sint32)maximum; tick += 2000, numerator += 148000)
    {
        parts_graph_line_draw(ordering, x, bottom, 0, tick, 350, tick, scale, 5, half);
        argument = tick;
        snprintf(text, sizeof(text), "%d", (sint32)argument);
        length = (uint32)strlen(text);
        menu_text_cells_draw(ordering + 4, x - (length * 7 + 1), (sint32)(bottom - numerator / maximum), text, 7, 1);
    }
    parts_graph_line_draw(ordering, x, bottom, 0, maximum, 350, maximum, scale, 5, half);
    argument = maximum;
    snprintf(text, sizeof(text), "%d", (sint32)argument);
    length = (uint32)strlen(text);
    race_text_color_set(menu_palette_color_get(6, half));
    menu_text_cells_draw(ordering, x - (length * 7 + 1), (uint32)y + 2, text, 7, 1);
    for (gear = 0; gear < (sint32)((uint32)gears - 1); ++gear)
    {
        race_text_color_set(menu_gray(half));
        snprintf(text, sizeof(text), "--%s", shifts[gear]);
        menu_text_cells_draw(ordering, graph_x, label_y, text, 7, 1);
        menu_text_cells_draw(ordering, (uint32)graph_x + 75, label_y, race_strings.mph, 7, 1);
        race_text_color_set(menu_palette_color_get(6, half));
        argument = summary.end_speed[gear];
        snprintf(text, sizeof(text), "%d", (sint32)argument);
        length = (uint32)strlen(text);
        menu_text_cells_draw(ordering, graph_x - (length * 7 - 75), label_y, text, 7, 1);
        label_y = (uint32)label_y + 9;
    }
    race_text_color_set(menu_gray(half));
    argument = summary.end_rpm[0];
    snprintf(text, sizeof(text), race_strings.rpm_value, (sint32)argument);
    return menu_text_cells_draw(ordering, (uint32)graph_x + 47, (uint32)label_y + 2, text, 7, 1);
}

void parts_graph_curve(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 segments, const uint16 *x_values, const uint16 *y_values, const sint16 scale[4], sint32 palette)
{
    uint32 index = 1;
    sint32 more;
    FUNCTION_MARKER(0x8004CD7C, "GTMAIN.EXE");
    if (segments <= 0)
        return;
    do
    {
        parts_graph_line_draw(ordering, x, y, x_values[index - 1], y_values[index - 1], x_values[index], y_values[index], scale, palette, intensity);
        more = (sint32)index < segments;
        ++index;
    } while (more);
}

uint32 parts_peak_label(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 rpm, const char *value_text, const char *unit, sint32 palette, const char *title)
{
    char text[48];
    uint32 length, rpm_x, unit_x;
    FUNCTION_MARKER(0x8004CE54, "GTMAIN.EXE");
    text_flags_set(1);
    race_text_color_set(menu_palette_color_get(palette, intensity >> 1));
    font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x - 112, y, title, 0, 0);
    snprintf(text, sizeof(text), "%d", (sint32)rpm);
    race_text_color_set(menu_gray(intensity >> 2));
    rpm_x = x - ((uint32)strlen(race_strings.rpm)) * 7;
    menu_text_cells_draw(ordering, rpm_x, (uint32)y + 16, race_strings.rpm, 7, 1);
    length = (uint32)strlen(text);
    rpm_x -= length * 7;
    unit_x = rpm_x - ((uint32)strlen(unit)) * 7;
    menu_text_cells_draw(ordering, unit_x, (uint32)y + 16, unit, 7, 1);
    race_text_color_set(menu_palette_color_get(6, intensity >> 1));
    menu_text_cells_draw(ordering, rpm_x, (uint32)y + 16, text, 7, 1);
    text_flags_set(2);
    length = (uint32)strlen(value_text);
    return menu_text_cells_draw(ordering, unit_x - length * 8, (uint32)y + 9, value_text, 8, 2);
}

uint32 parts_detail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, const PIT_PEAKS *peaks, const ENGINE_SUMMARY *summary, sint32 text_intensity, sint32 first_x, sint32 first_y, sint32 second_x, sint32 second_y, uint32 first_flags, uint32 second_flags)
{
    sint16 corners[4];
    char text[48];
    sint16 scale[4] = {95, 100, 1, 1};
    uint32 color, argument, length, result;
    uint32 bottom = (uint32)y + 100;
    sint32 tick;
    sint32 numerator;
    sint32 rpm_limit, power_limit, torque_limit, samples, step, level;
    sint32 half = intensity >> 1;
    FUNCTION_MARKER(0x8004D020, "GTMAIN.EXE");
    color = menu_gray(intensity - (uint32)(intensity >> 2));
    text_flags_set(1);
    race_text_color_set(color);
    if (first_flags)
    {
        menu_text_cells_draw(ordering, (uint32)x - 16, (uint32)y - 4, race_strings.hp, 7, 1);
        menu_text_cells_draw(ordering, (uint32)x + 101, (uint32)y - 4, race_strings.pound_feet, 7, 1);
        font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (uint32)x + 76, (uint32)y + 91, race_strings.rpm_scale, 0, 0);
        corners[0] = (sint16)x;
        corners[1] = (sint16)y;
        corners[2] = (sint16)((uint32)x + 1);
        corners[3] = (sint16)((uint32)y + 99);
        packet_rectangle_draw(ordering, corners, color);
        corners[0] = (sint16)((uint32)x + 99);
        corners[1] = (sint16)y;
        corners[2] = (sint16)((uint32)x + 99);
        corners[3] = (sint16)((uint32)y + 99);
        packet_rectangle_draw(ordering, corners, color);
        corners[0] = (sint16)x;
        corners[1] = (sint16)bottom;
        corners[2] = (sint16)((uint32)x + 99);
        corners[3] = (sint16)((uint32)y + 101);
        packet_rectangle_draw(ordering, corners, color);
    }
    torque_limit = peaks->torque;
    rpm_limit = peaks->rpm;
    power_limit = peaks->power;
    samples = summary->count;
    scale[2] = (sint16)rpm_limit;
    scale[3] = (sint16)power_limit;
    if (first_flags)
    {
        race_text_color_set(menu_palette_color_get(6, intensity >> 2));
        tick = 2000;
        numerator = 190000;
        while (tick < rpm_limit)
        {
            parts_graph_line_draw(ordering, x, bottom, tick, 0, tick, power_limit, scale, 5, half);
            argument = tick / 1000;
            snprintf(text, sizeof(text), "%d", (sint32)argument);
            tick = (uint32)tick + 2000;
            font_render(&race_text, &race_frame.cursor, primitive_texture_page(ordering), (sint32)((uint32)x + (uint32)(numerator / rpm_limit) - 4), bottom + 2, text, 0, 0);
            numerator = (uint32)numerator + 190000;
        }
    }
    scale[1] = (sint16)95;
    parts_graph_curve(ordering, x, bottom, text_intensity, samples - 1, summary->rpm, summary->power, scale, 2);
    if (first_flags)
    {
        scale[0] = (sint16)100;
        race_text_color_set(menu_palette_color_get(2, half));
        step = power_limit >= 601 ? 200 : 100;
        for (level = step; level < power_limit; level += step)
        {
            parts_graph_line_draw(ordering, x, bottom, 0, level, rpm_limit, level, scale, 7, half);
            argument = level;
            snprintf(text, sizeof(text), "%d", (sint32)argument);
            length = (uint32)strlen(text);
            menu_text_cells_draw(ordering + 4, x - (length * 7 + 1), (sint32)(bottom - (95 * level / power_limit + 4)), text, 7, 1);
        }
    }
    scale[0] = (sint16)95;
    scale[1] = (sint16)80;
    scale[3] = (sint16)torque_limit;
    parts_graph_curve(ordering, x, bottom, text_intensity, samples - 1, summary->rpm, summary->torque, scale, 4);
    result = 100;
    if (first_flags)
    {
        scale[0] = (sint16)100;
        race_text_color_set(menu_palette_color_get(4, half));
        step = torque_limit >= 601 ? 200 : 100;
        result = 4 * step;
        for (level = step; level < torque_limit + step; level += step)
        {
            parts_graph_line_draw(ordering, x, bottom, 0, level, rpm_limit, level, scale, 5, half);
            argument = level / 10;
            snprintf(text, sizeof(text), "%d", (sint32)argument);
            menu_text_cells_draw(ordering + 4, (uint32)x + 101, (sint32)(bottom - (80 * level / torque_limit + 4)), text, 7, 1);
            result = 0;
        }
    }
    if (second_flags)
    {
        argument = summary->peak_power;
        snprintf(text, sizeof(text), "%d", (sint32)argument);
        argument = summary->power_rpm;
        parts_peak_label(ordering, first_x, first_y, intensity, argument, text, race_strings.power_unit, 2, race_strings.max_power);
        torque_limit = summary->peak_torque;
        argument = torque_limit / 10;
        snprintf(text, sizeof(text), "%d", (sint32)argument);
        length = (uint32)strlen(text);
        text[length] = '.';
        text[length + 1] = (char)(torque_limit % 10 + 48);
        text[length + 2] = 0;
        argument = summary->torque_rpm;
        result = parts_peak_label(ordering, second_x, second_y, intensity, argument, text, race_strings.torque_unit, 4, race_strings.max_torque);
    }
    return result;
}
