#include <string.h>
#include <stddef.h>
#include <stdio.h>

#include "game_state.h"
#include "game_services.h"
#include "vehicle_setup.h"
#include "arcade_scenes.h"

/* GTMAIN.EXE 8001ECDC */
sint32 race_selected_vehicle_initialize(void)
{
    uint32 start_segment;
    sint32 x;
    sint32 z;
    sint32 s;
    sint32 c;
    uint32 segment, angle_cosine;
    uint8 body, variant, transmission;
    model_marker(race_session.models[0], &race_roster.specs[0]);
    start_segment = course_start_segment();
    car_grid_place(race_session.vehicles, race_roster.cars[0].grid_pos, start_segment);
    body = race_roster.setup[0].body;
    variant = race_roster.setup[0].variant;
    transmission = race_roster.setup[0].transmission;
    race_session.vehicles[0].dynamics = (VEHICLE_DYNAMICS){0};
    segment = race_session.vehicles[0].segment;
    z = (sint32)race_session.visibility[0].pose.position[2] >> 4;
    x = (sint32)race_session.visibility[0].pose.position[0] >> 4;
    angle_cosine = (uint16)race_session.visibility[0].pose.angles[1];
    s = angle_sin(((uint16)race_session.visibility[0].pose.angles[1]));
    c = angle_cos(angle_cosine);
    race_vehicle_initialize(&race_session.vehicles[0].dynamics, &race_roster.specs[0], segment, x, z, s, c, body, variant, 0, transmission);
    return race_vehicle_initialization_finish();
}

typedef enum
{
    CONFIG_END,
    CONFIG_COPY,
    CONFIG_SCALE,
    CONFIG_TIRE,
    CONFIG_SIZE
} CONFIG_OPERATION;

struct CONFIG_FIELD
{
    CONFIG_OPERATION operation;
    uint16 destination, source, size;
};

static const CONFIG_FIELD rules_0[] = {
    {CONFIG_COPY, 87, 0, 1},
    {CONFIG_COPY, 136, 1, 1},
    {CONFIG_COPY, 137, 2, 1},
    {CONFIG_COPY, 69, 3, 12},
    {CONFIG_COPY, 280, 15, 1},
    {CONFIG_COPY, 124, 16, 1},
    {0},
};
static const CONFIG_FIELD rules_1[] = {
    {CONFIG_SCALE, 318, 0, 2},
    {CONFIG_SCALE, 320, 1, 2},
    {CONFIG_SCALE, 322, 2, 2},
    {CONFIG_SCALE, 324, 3, 2},
    {CONFIG_SCALE, 326, 4, 2},
    {CONFIG_SCALE, 328, 5, 2},
    {CONFIG_SCALE, 330, 6, 2},
    {CONFIG_SCALE, 332, 7, 2},
    {CONFIG_SCALE, 334, 8, 2},
    {CONFIG_SCALE, 336, 9, 2},
    {CONFIG_SCALE, 338, 10, 2},
    {CONFIG_SCALE, 340, 11, 2},
    {CONFIG_SCALE, 342, 12, 2},
    {CONFIG_SCALE, 344, 13, 2},
    {CONFIG_SCALE, 346, 14, 2},
    {CONFIG_SCALE, 348, 15, 2},
    {0},
};
static const CONFIG_FIELD rules_2[] = {
    {CONFIG_COPY, 96, 0, 1},
    {CONFIG_COPY, 97, 1, 1},
    {CONFIG_COPY, 99, 2, 1},
    {0},
};
static const CONFIG_FIELD rules_3[] = {
    {CONFIG_SCALE, 43, 0, 1},
    {CONFIG_SCALE, 44, 1, 1},
    {CONFIG_SCALE, 100, 2, 1},
    {CONFIG_SCALE, 101, 3, 1},
    {CONFIG_COPY, 51, 4, 1},
    {CONFIG_COPY, 139, 5, 1},
    {0},
};
static const CONFIG_FIELD rules_4[] = {
    {CONFIG_SCALE, 43, 0, 1},
    {CONFIG_SCALE, 44, 1, 1},
    {CONFIG_SCALE, 100, 2, 1},
    {CONFIG_SCALE, 101, 3, 1},
    {0},
};
static const CONFIG_FIELD rules_5[] = {
    {CONFIG_COPY, 42, 0, 1},
    {0},
};
static const CONFIG_FIELD rules_6[] = {
    {CONFIG_SCALE, 90, 0, 2},
    {0},
};
static const CONFIG_FIELD rules_7[] = {
    {CONFIG_SCALE, 44, 0, 1},
    {CONFIG_SCALE, 100, 1, 1},
    {CONFIG_SCALE, 101, 2, 1},
    {0},
};
static const CONFIG_FIELD rules_8[] = {
    {CONFIG_COPY, 20, 0, 2},
    {CONFIG_COPY, 22, 2, 2},
    {CONFIG_COPY, 12, 4, 2},
    {CONFIG_SCALE, 90, 7, 2},
    {CONFIG_COPY, 98, 6, 1},
    {0},
};
static const CONFIG_FIELD rules_9[] = {
    {CONFIG_COPY, 114, 0, 1},
    {CONFIG_COPY, 118, 1, 1},
    {CONFIG_COPY, 116, 2, 1},
    {CONFIG_COPY, 120, 3, 1},
    {CONFIG_COPY, 112, 4, 1},
    {CONFIG_COPY, 126, 5, 1},
    {CONFIG_COPY, 130, 6, 1},
    {CONFIG_COPY, 128, 7, 1},
    {CONFIG_COPY, 132, 8, 1},
    {CONFIG_COPY, 124, 9, 1},
    {0},
};
static const CONFIG_FIELD rules_10[] = {
    {CONFIG_TIRE, 134, 0, 2},
    {CONFIG_TIRE, 135, 0, 2},
    {CONFIG_SIZE, 106, 2, 2},
    {CONFIG_SIZE, 107, 2, 2},
    {0},
};
static const CONFIG_FIELD rules_tire[] = {
    {CONFIG_COPY, 140, 0, 1},
    {CONFIG_COPY, 134, 1, 1},
    {CONFIG_COPY, 142, 20, 17},
    {CONFIG_COPY, 176, 37, 19},
    {CONFIG_COPY, 195, 56, 19},
    {CONFIG_COPY, 252, 75, 13},
    {CONFIG_COPY, 350, 88, 6},
    {CONFIG_COPY, 356, 94, 6},
    {CONFIG_COPY, 141, 100, 1},
    {CONFIG_COPY, 135, 101, 1},
    {CONFIG_COPY, 159, 120, 17},
    {CONFIG_COPY, 214, 137, 19},
    {CONFIG_COPY, 233, 156, 19},
    {CONFIG_COPY, 265, 175, 13},
    {CONFIG_COPY, 362, 188, 6},
    {CONFIG_COPY, 368, 194, 6},
    {0},
};
static const CONFIG_FIELD rules_size[] = {
    {CONFIG_COPY, 106, 0, 1},
    {CONFIG_COPY, 102, 1, 1},
    {CONFIG_COPY, 104, 2, 1},
    {CONFIG_COPY, 107, 3, 1},
    {CONFIG_COPY, 103, 4, 1},
    {CONFIG_COPY, 105, 5, 1},
    {0},
};
static const CONFIG_FIELD rules_boost[] = {
    {CONFIG_COPY, 376, 17, 1},
    {CONFIG_COPY, 377, 18, 1},
    {CONFIG_COPY, 378, 19, 1},
    {CONFIG_COPY, 379, 20, 1},
    {CONFIG_COPY, 380, 21, 1},
    {CONFIG_COPY, 381, 22, 1},
    {0},
};

static const struct
{
    uint8 type, section;
    const CONFIG_FIELD *fields;
} config_parts[23] = {
    {2,  13, NULL    },
    {1,  14, rules_0 },
    {3,  15, rules_1 },
    {1,  16, rules_2 },
    {4,  17, NULL    },
    {1,  18, rules_3 },
    {1,  19, rules_1 },
    {1,  20, rules_1 },
    {1,  21, rules_1 },
    {1,  22, rules_4 },
    {5,  23, rules_5 },
    {1,  24, rules_1 },
    {1,  25, rules_6 },
    {6,  26, rules_1 },
    {7,  27, rules_1 },
    {1,  28, rules_1 },
    {1,  29, rules_7 },
    {8,  30, rules_8 },
    {9,  31, NULL    },
    {10, 32, NULL    },
    {11, 33, rules_9 },
    {1,  34, rules_10},
    {12, 35, rules_1 },
};

_Static_assert(sizeof(CAR_SPECIFICATION) == 386 && offsetof(CAR_SPECIFICATION, torque) == 318, "car specification layout");
_Static_assert(sizeof(CAR_SETUP) == 96 && offsetof(CAR_SETUP, axle) == 64, "car setup layout");

/* GTMAIN.EXE 8006B668 */
const char *race_car_name_get(uint32 index)
{
    return catalog_model(index)->code;
}

/* GTMAIN.EXE 8006B688 */
sint32 race_car_record_find(const char *name, uint32 section, uint32 require_alternate)
{
    if (section >= 13)
        game_failure("car setup section", section);
    const PART_SECTION *setups = &car_info.sections[section];
    for (uint32 i = 0; i < setups->count; ++i)
    {
        const uint8 *record = part_record(setups, i + 1);
        uint16 id, alternate;
        memcpy(&id, record, 2);
        memcpy(&alternate, record + 34, 2);
        if (id && !strcmp(car_model_code(id), name) && (!require_alternate || alternate))
            return i;
    }
    return -1;
}

/* GTMAIN.EXE 8006B828 */
sint32 car_find(const char *name)
{
    for (uint32 index = 0; index < system_catalog.model_count; ++index)
    {
        if (!strcmp(name, race_car_name_get(index)))
            return index;
    }
    return -1;
}

/* GTMAIN.EXE 8006B898 */
void race_car_config_copy(CAR_SPECIFICATION *spec, const uint8 *record)
{
    memcpy(spec, record, sizeof(*spec));
}

/* GTMAIN.EXE 8006B8B8 */
void race_car_config_fields(CAR_SPECIFICATION *spec, const uint8 *record, const CONFIG_FIELD *field)
{
    for (; field->operation != CONFIG_END; ++field)
    {
        uint8 *output = (uint8 *)spec + field->destination;
        const uint8 *input = record + field->source;
        if (field->operation == CONFIG_COPY)
        {
            memcpy(output, input, field->size);
        }
        else if (field->operation == CONFIG_SCALE)
        {
            if (field->size == 1)
            {
                *output = (uint8)(*output * *input / 100u);
            }
            else
            {
                uint16 value;
                memcpy(&value, output, 2);
                value = (uint16)(value * *input / 100u);
                memcpy(output, &value, 2);
            }
        }
        else
        {
            uint16 id;
            memcpy(&id, input, 2);
            uint32 section = field->operation == CONFIG_TIRE ? 36 : 37;
            race_car_config_fields(spec, part_record(&car_info.sections[section], id), section == 36 ? rules_tire : rules_size);
        }
    }
}

/* GTMAIN.EXE 8006BAD4 */
uint32 car_config_build(CAR_SPECIFICATION *spec, const CAR_SETUP *setup)
{
    for (uint32 i = 0; i < 23; ++i)
    {
        uint32 id = setup->equipment[i];
        if (!id)
            continue;
        if (!i)
            id &= 4095;
        const uint8 *record = part_record(&car_info.sections[config_parts[i].section], id);
        switch (config_parts[i].type)
        {
            case 2:
                race_car_config_copy(spec, record);
                continue;
            case 3:
            case 7:
                for (uint32 j = 0; j < 16; ++j)
                {
                    spec->rpm[j] += record[18];
                }
                spec->cutoff += record[18];
                spec->redline += record[18];
                break;
            case 4:
                spec->brakes[0] = setup->axle[0].brake;
                spec->brakes[1] = setup->axle[1].brake;
                continue;
            case 5:
                memcpy(spec->gears, setup->gears, 16);
                break;
            case 6:
                memcpy(&spec->exhaust_sound, record + 20, 2);
                break;
            case 8:
                spec->clutch[0] = setup->axle[0].clutch;
                spec->clutch[1] = setup->axle[1].clutch;
                break;
            case 9:
            case 10:
            {
                uint32 axle = config_parts[i].type - 9;
                spec->suspension[axle][1] = setup->axle[axle].stabilizer;
                continue;
            }
            case 11:
                for (uint32 axle = 0; axle < 2; ++axle)
                {
                    const AXLE_SETUP *settings = &setup->axle[axle];
                    spec->ride_height[axle] = settings->ride_height;
                    spec->camber[axle] = settings->camber;
                    spec->suspension[axle][0] = settings->spring;
                    for (uint32 j = 0; j < 4; ++j)
                    {
                        static const uint8 positions[] = {5, 9, 7, 11};
                        spec->suspension[axle][positions[j]] = settings->dampers[j];
                    }
                }
                break;
            case 12:
                spec->boost = setup->boost;
                race_car_config_fields(spec, record, rules_boost);
                break;
        }
        race_car_config_fields(spec, record, config_parts[i].fields);
    }
    return 0;
}

/* GTMAIN.EXE 8006C31C */
/* GTOS.EXE 8002A72C */
/* SCUS_941.94 80011E48 */
uint32 random_step(uint32 *state)
{
    *state = *state * 17 + 17u;
    return *state;
}

/* GTMAIN.EXE 8006C3DC */
uint32 car_resources_bind(const char *path, uint32 preview)
{
    static const uint16 pages[] = {7, 8, 9, 23, 24, 25};
    static const uint16 palettes[] = {0x4014, 0x5014, 0x6014, 0x7014, 0x4018, 0x5018, 0x6018, 0x7018, 0x001C, 0x0020, 0x0024, 0x401C, 0x4020, 0x4024};
    race_resources.car_path = path;
    race_resources.pages = preview ? pages + 1 : pages;
    race_resources.palettes = preview ? palettes + 1 : palettes;
    race_resources.page_count = preview ? 2 : 6;
    race_resources.palette_count = preview ? 4 : 14;
    return race_resources.palette_count;
}

/* GTMAIN.EXE 8001E600 */
uint32 race_driver_selection(uint32 index)
{
    if (index >= 2)
        game_failure("arcade driver", index);
    const DRIVER_CHOICE *input = &race_status.launch.choices.arcade[index];
    CAR_SETUP *setup = &race_roster.setup[index];
    race_session.players[index].car_id = input->car_id;
    *setup = car_selected_record(input->car_id, input->transmission ? 2 : 1);
    setup->equipment[0] |= input->model_variant << 12;
    setup->body = input->body;
    setup->variant = input->variant;
    setup->transmission = input->transmission;
    return input->transmission;
}

/* GTMAIN.EXE 8001E988 */
uint32 race_driver_configurations(uint32 kind, uint32 mode, uint32 section)
{
    uint32 count = 1, i = 0;
    race_status.records[0].config.section = (uint8)section;
    car_archive_records_load();
    opponent_configurations(section);
    if (mode == 1)
    {
        car_selection_copy(1, &race_status.records[1].config.setup[0]);
        count = 2;
    }
    else if (mode == 2)
    {
        if (kind == 1)
        {
            race_driver_selection(0);
            race_driver_selection(1);
        }
        else if (kind == 2)
        {
            car_selection_copy(0, &race_status.launch.choices.garage[0]);
            car_selection_copy(1, &race_status.launch.choices.garage[1]);
        }
        count = 2;
        goto Build;
    }
    if (kind == 1)
        race_driver_selection(0);
    else if (kind == 2)
        car_saved_selection_load(0, race_status.profile.career.selected);
Build:
    do
    {
        car_config_build(&race_roster.specs[i], &race_roster.setup[i]);
        ++i;
    } while (i < count);
    return 0;
}

/* GTMAIN.EXE 80022310 */
uint32 car_palette_tint(uint8 *output, const uint8 *input, const COURSE_TINT *tint, const uint16 *masks)
{
    uint32 percent = tint->percent, first = tint->red, second = tint->green;
    uint32 color = first >> 3 | (second >> 3) << 5;
    uint32 row, column;
    sint16 weight = (sint16)((percent << 12) / 100);
    color |= (tint->blue >> 3) << 10;
    for (row = 0; row < 16; ++row)
    {
        uint32 mask = masks[row];
        for (column = 0; column < 16; ++column)
        {
            uint32 offset = row * 32 + column * 2;
            uint16 value = (*(uint16 *)memcpy(&(uint16){0}, input + offset, sizeof(uint16)));
            if (value & 32767)
            {
                if (!(mask & 1u << column))
                    value = color555_blend(value, (uint16)color, weight);
                if (!value)
                    value |= 32768;
            }
            memcpy(output + offset, &value, sizeof(value));
        }
    }
    return 512;
}

/* GTMAIN.EXE 8001C14C */
const char *camera_resource_path_get(void)
{
    return environment_value_get("sky.file");
}

/* GTMAIN.EXE 80051C88 */
uint32 race_simulation_configure(void)
{
    race_speed_percent(race_status.launch.exec_mode == 1 ? 125 : 100);
    uint32 mode = race_status.launch.run_mode;
    switch (mode)
    {
        case 0:
        case 4:
            race_balance_config(mode == 0 ? 1 : 0);
            race_assist_preset(0);
            break;
        case 1:
            race_balance_config(0);
            break;
        case 2:
        case 3:
        case 5:
            race_balance_config(1);
            break;
        default:
            break;
    }
    return race_tuning_initialize();
}

/* GTMAIN.EXE 8002D3C4 */
void race_controls_initialize(REPLAY_INPUT *controls, uint32 preserve_history)
{
    if (!controls)
        return;
    if (preserve_history)
    {
        controls->header = controls->flags = controls->buttons = 0;
        controls->steering = controls->pedals = 0;
        controls->stopped = controls->cursor = 0;
        controls->remaining = controls->frames;
    }
    else
    {
        memset(controls, 0, sizeof(*controls));
    }
    controls->duration = 0xFFFFFFFF;
}

/* GTMAIN.EXE 80020610 */
sint32 race_points_print(const char *label)
{
    uint32 i;
    printf("%s - point:", label);
    for (i = 0; i < ROSTER_CAPACITY; ++i)
    {
        printf(" %d", race_roster.points[i]);
    }
    return printf("\n");
}

/* GTMAIN.EXE 80020740 */
sint32 race_points_apply(void)
{
    sint32 count = race_roster.slot_count;
    if (count > ROSTER_CAPACITY)
        game_failure("race points count", (uint32)count);
    for (sint32 i = 0; i < count; ++i)
    {
        race_session.standings[i].points = race_roster.points[i];
    }
    return race_points_print("Load");
}

/* GTMAIN.EXE 8004EF48 */
uint32 race_vehicle_variant_set(VEHICLE_DYNAMICS *car, sint8 variant)
{
    sint32 mode = (sint8)car->mode;
    if (mode == 2)
    {
        car->parameters.gearbox.variant = 0;
        return 2;
    }
    if (mode < 3)
    {
        if (!mode)
            car->parameters.gearbox.variant = variant;
        return 1;
    }
    if (mode == 4)
        car->parameters.gearbox.variant = 0;
    return 4;
}

/* GTMAIN.EXE 80053AC8 */
uint32 race_ai_default(uint32 offset)
{
    return course_track.routes[4].count ? offset + 3 : 0;
}

/* GTMAIN.EXE 80051498 */
uint32 race_vehicle_grid_initialize(VEHICLE_DYNAMICS *car, uint32 segment, sint32 x, sint32 z, sint32 sine, sint32 cosine)
{
    uint32 height = collision_height_query(x, z, 409600, &segment);
    car->segment = segment;
    uint32 suspension = (sint16)car->parameters.ground_clearance;
    car->body.position[0] = x;
    car->body.position[1] = z;
    car->tilt[0] = 0;
    car->tilt[1] = 0;
    car->body.position[2] = height + suspension;
    car->yaw = (uint16)angle_atan_wide(0u - sine, cosine);
    const uint32 position[3] = {(uint32)x << 4, height << 4, (uint32)z << 4};
    uint32 progress = course_progress(segment, position);
    sint32 first_angle = (sint16)car->tilt[0];
    sint32 second_angle = (sint16)car->tilt[1];
    car->progress = progress;
    race_basis_set(&car->body, first_angle, second_angle, ((sint16)car->yaw));
    if ((sint8)car->mode == 4)
    {
        race_course_projection_set(&car->body);
    }
    race_wheel_pose(car);
    uint32 flags = 0;
    GROUND_QUERY query;
    for (uint32 i = 0; i < 4; ++i)
    {
        WHEEL_STATE *wheel = &car->wheels[i];
        query.position[0] = (((sint16)wheel->offset[0]) + car->body.position[0]) << 4;
        query.position[1] = (((sint16)wheel->offset[2]) + car->body.position[2]) << 4;
        query.position[2] = (((sint16)wheel->offset[1]) + car->body.position[1]) << 4;
        query.segment = (uint16)segment;
        uint32 ground = collision_query(&query);
        if (ground == 0x7fffffff)
        {
            uint32 offset = (sint16)wheel->offset[2];
            wheel->material = 0;
            wheel->surface = 0;
            wheel->height = height + offset;
        }
        else
        {
            wheel->height = (sint32)ground >> 4;
            wheel->material = query.material;
            wheel->surface = query.surface;
            flags += query.flags & 2;
        }
    }
    car->lap_flags = (uint8)(flags ? car->lap_flags | 16 : car->lap_flags & 239);
    for (uint32 i = 0; i < 4; ++i)
    {
        WHEEL_STATE *wheel = &car->wheels[i];
        uint32 value = ((sint32)car->parameters.axle_weight[i / 2]) / 2 + car->parameters.spring[i / 2].weight;
        wheel->load = value;
        uint32 readback = wheel->load;
        wheel->grip = value;
        wheel->lateral_load = readback;
        wheel->hub_height = car->parameters.spring[i / 2].hub_height;
        wheel->compression = car->parameters.spring[i / 2].compression;
    }
    car->bounds_index = 1;
    race_vehicle_bounds_update(car);
    race_vehicle_bounds_copy(car);
    race_vehicle_pose_update(car);
    uint16 pitch = car->road_pitch, roll = car->road_roll;
    car->tilt[1] = roll;
    car->tilt[0] = pitch;
    race_basis_set(&car->body, ((sint16)car->tilt[0]), (sint16)roll, ((sint16)car->yaw));
    race_wheel_pose(car);
    return 0;
}

/* GTMAIN.EXE 80051A80 */
void race_vehicle_initialize(VEHICLE_DYNAMICS *car, CAR_SPECIFICATION *specification, uint32 segment, sint32 x, sint32 z, sint32 sine, sint32 cosine, uint32 body, uint8 variant, uint8 mode, uint32 transmission)
{
    race_car_mode_set(car, (sint8)body);
    race_specification_initialize(&car->parameters, specification, (sint8)car->mode, 1, (uint8)transmission);
    car->lap_flags = 0;
    race_vehicle_grid_initialize(car, segment, x, z, sine, cosine);
    race_gear_reset(car);
    race_vehicle_reset(car);
    race_wheel_surface_reset(car);
    race_speed_apply(car);
    car->throttle_limit = (uint16)(body ? 65535 : 4096);
    race_vehicle_variant_set(car, variant);
    car->ghost = mode;
    car->lap = 0;
    if (car->progress < course_track.length >> 1)
        car->lap = 1;
    car->lap_start = 0;
    car->sector = 0;
    car->split_index = 0;
    car->recovery = 0;
    car->countdown = 0;
    car->control_delay = 0;
    car->finished = 0;
    car->wear = 0;
    car->event = 0;
    car->event_ticks = 0;
    car->target_speed = car->parameters.top_speed;
    uint32 value = car->parameters.top_speed;
    car->slot = 0;
    car->next_speed = value;
    car->pit_slot = (uint8)race_ai_default(0);
    car->rank = 1;
    race_ai_mode_set(car, (uint8)race_ai_mode_select(6));
}

uint32 setup_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, sint32 disabled, uint32 highlight, uint32 alternate)
{
    sint16 corners[4];
    char number[32] = "";
    uint32 center = x, top = y, title_x, title_y;
    const char *model, *title = NULL;
    uint32 color, green;
    sint32 active = intensity;
    uint32 background = intensity;
    sint32 slide;
    sint32 pulse;
    FUNCTION_MARKER(0x800473D4, "GTMAIN.EXE");
    if (disabled < 0)
    {
        active = intensity >> 1;
        background = intensity >> 2;
    }
    slide = race_settings_menu.countdown;
    if (slide && highlight & 1)
    {
        slide = 16 - slide;
        center += (uint32)slide * 16;
        active -= (uint32)(((sint32)(active * (uint32)slide)) / 16);
    }
    if (entry == -2 || entry == -1)
    {
        title = entry == -2 ? race_strings.exit_file : race_strings.new_file;
        model = "";
        title_x = center - (font_string_width_measure(2, title) >> 1);
        title_y = top + 4;
    }
    else
    {
        title_x = center - 136;
        if ((uint32)entry >= 120)
            game_failure("setup entry", entry);
        title_y = top;
        model = parts_car_name_get(race_settings_menu.file.entries[entry].setup.equipment[0] & 0xFFF);
        snprintf(number, sizeof(number), race_strings.file_number, entry + 1);
    }
    if (highlight)
    {
        pulse = menu_pulse_component(0, active);
        corners[0] = (sint16)(center - 144);
        corners[1] = (sint16)(top - 1);
        corners[2] = (sint16)(center + 143);
        corners[3] = (sint16)(top + 28);
        green = ((sint32)((uint32)pulse * 127) >> 7) + 127;
        packet_outline_draw(ordering, corners, ((sint32)((uint32)pulse * 63) >> 7) + 127 & 255 | (green & 255) << 8 | (green & 255) << 16 | 0x02000000);
    }
    race_text_color_set(menu_gray(active));
    text_font(2);
    if (entry < 0)
        font_string_draw(ordering, title_x, title_y, title);
    else
    {
        const SAVED_SETUP *setup = &race_settings_menu.file.entries[entry];
        if (!memchr(setup->name, 0, sizeof(setup->name)))
            game_failure("setup name", entry);
        font_string_draw(ordering, title_x, title_y, setup->name);
    }
    text_font(1);
    font_string_draw(ordering, title_x + 4, top + 18, number);
    color = (uint32)active << 7 & 0xFF00;
    if (alternate)
    {
        color |= active & 255 | ((uint32)(active >> 2) & 255) << 16;
    }
    else
    {
        color |= active >> 2 & 255 | ((uint32)active & 255) << 16;
    }
    race_text_color_set(color);
    font_string_draw(ordering, title_x + 52, top + 18, model);
    corners[0] = (sint16)(center - 144);
    corners[1] = (sint16)top;
    corners[2] = (sint16)(center + 143);
    corners[3] = (sint16)(top + 27);
    if (alternate)
    {
        color = (sint32)(background * 79) >> 7 & 255;
        color |= background * 94 & 0xFF00;
    }
    else
    {
        color = background * 158 & 0xFF00;
        color |= ((uint32)((sint32)(background * 95) >> 7) & 255) << 16;
    }
    packet_rectangle_draw(ordering, corners, color | 0x02000000);
    return gpu_packet_link((uintptr)packet_page_set(ordering, 544));
}

uint32 race_setup_list_build(uint32 owner)
{
    FUNCTION_MARKER(0x800477E0, "GTMAIN.EXE");
    return settings_roster_build(owner, &race_settings_menu, &race_selectors.setups, &race_roster.setup[0], &race_status.profile.career);
}

uint32 race_setup_save_list_build(uint32 owner)
{
    FUNCTION_MARKER(0x80047CA0, "GTMAIN.EXE");
    return settings_save_roster_build(owner, &race_settings_menu, &race_selectors.setups);
}

_Static_assert(sizeof(SETTINGS_FILE) == 14436 && sizeof(SAVED_SETUP) == 116, "settings layout");
SETTINGS_MENU race_settings_menu, arcade_settings_menu;

/* shared settings-list algorithm with explicit image storage and parts check */
uint32 settings_roster_build(uint32 owner, SETTINGS_MENU *menu, VERTICAL_MENU *selector, const CAR_SETUP *current, const CAREER *career)
{
    uint32 count = 0, rows = owner + 0x4000;
    menu->deleting = 0;
    menu->countdown = 0;
    printf("\nFILE ALL SIZE = 0x%x\n", (uint32)sizeof(menu->file));
    printf("SETTING DATA TOP : 0x%x\n", owner + 512);
    printf("LIST DATA TOP    : 0x%x (LIST1=%d, all=%d)\n", rows, 8, 120);
    printf("FLAG DATA TOP    : 0x%x\n\n", owner + 0x43E0);
    for (sint32 index = 0; index < 120; ++index)
    {
        const SAVED_SETUP *entry = &menu->file.entries[index];
        if (!entry->active)
            continue;
        printf("LIST %d : car<%-3.3d> setting <%.18s> --------------\n", index, entry->setup.equipment[0], entry->name);
        menu->slots[count] = index;
        sint32 available = menu_parts_check(&entry->setup, current, career);
        if (available == -1)
        {
            printf("\t<  ---- other car data >\n");
            menu->flags[count] = -1;
        }
        else if (available)
        {
            printf("\t<  ---- need other parts. >\n");
            menu->flags[count] = -2;
        }
        else
        {
            printf("\t<  oooo ENABLE DATA>\n");
            menu->flags[count] = 0;
        }
        ++count;
    }
    menu->slots[count] = -2;
    menu->flags[count++] = 2;
    selector->count = (sint8)count;
    selector->visible = (sint8)(count < 5 ? count : 4);
    selector->rows = NULL;
    menu_selector_reset(selector);
    return 4;
}

uint32 arcade_settings_list_build(uint32 owner, const CAR_SETUP *current, const CAREER *career)
{
    FUNCTION_MARKER(0x8001FF38, "GTOS.EXE");
    return settings_roster_build(owner, &arcade_settings_menu, &arcade_selectors.setups, current, career);
}

/* shared logical settings-save list with explicit image storage */
uint32 settings_save_roster_build(uint32 owner, SETTINGS_MENU *menu, VERTICAL_MENU *selector)
{
    uint32 count = 0, rows = owner + 0x4000;
    sint32 first_empty = -1;
    menu->deleting = 0;
    menu->countdown = 0;
    printf("\nFILE ALL SIZE = %x\n", (uint32)sizeof(menu->file));
    printf("SETTING DATA TOP : %x\n", owner + 512);
    printf("LIST DATA TOP    : %x\n", rows);
    printf("FLAG DATA TOP    : %x\n\n", owner + 0x43E0);
    for (sint32 index = 0; index < 120; ++index)
    {
        const SAVED_SETUP *entry = &menu->file.entries[index];
        if (entry->active)
        {
            printf("%d : car<%-3.3d> setting <%.18s>.\n", index, entry->setup.equipment[0], entry->name);
            menu->slots[count] = index;
            menu->flags[count++] = 1;
        }
        else if (first_empty < 0)
        {
            first_empty = index;
        }
    }
    uint32 selected = count;
    menu->can_add = first_empty >= 0;
    menu->new_slot = -1;
    if (menu->can_add)
    {
        menu->new_slot = (sint16)selected;
        printf("%d : new setting\n", first_empty);
        menu->slots[count] = first_empty;
        menu->flags[count++] = 3;
    }
    menu->slots[count] = -2;
    menu->flags[count++] = 2;
    selector->count = (sint8)count;
    selector->visible = (sint8)(count < 5 ? count : 4);
    selector->rows = NULL;
    menu_selector_reset(selector);
    selector->selected = (sint8)selected;
    return menu_state_capture(selector);
}

uint32 arcade_setup_save_list_build(uint32 owner)
{
    FUNCTION_MARKER(0x800203F8, "GTOS.EXE");
    return settings_save_roster_build(owner, &arcade_settings_menu, &arcade_selectors.setups);
}

/* the original sound arguments are the nonnegative constants zero, one and six */
static uint32 saved_entry_sound(sint32 effect)
{
    return arcade_ui_effect_play(effect);
}

sint32 arcade_saved_entry_input(uint32 owner, const PAD_STATE *input)
{
    FUNCTION_MARKER(0x8002065C, "GTOS.EXE");
    return settings_saved_entry_input(owner, input, &arcade_settings_menu, &arcade_selectors.setups, saved_entry_sound, arcade_selector_input, arcade_setup_save_list_build);
}
