#ifndef GAME_STATE_H
#define GAME_STATE_H
#include "psx.h"
#include "disc_files.h"
#include "cd.h"
#include "xport_trace.h"
#include "ending.h"
#include "frame.h"
#include "game_runtime.h"

typedef enum
{
    PROGRAM_RACE,
    PROGRAM_ARCADE,
    PROGRAM_MENU,
    PROGRAM_ENDING
} GAME_PROGRAM;

uint32 program_switch(GAME_PROGRAM program);

typedef struct
{
    uint32 position[3];

    union
    {
        uint16 offset[4];
        uint32 packed[2];
    };

    uint16 radius, scale;
} DISPLAY_WHEEL;

typedef struct
{
    uint32 position[3];
    uint16 forward[3], lateral[3], up[3];
} VEHICLE_POSE;

typedef struct
{
    uint32 x, z;
} VEHICLE_CORNER;

typedef struct
{
    uint8 active, effect, intensity, slip_level;
    uint16 compression, rotation, offset[3], hub_height;
    uint32 height, load, grip, lateral_load;
    uint16 slip_magnitude, lateral_slip;
    uint32 wear;
    uint16 grip_scale;
    uint8 wear_delta, wear_meter, material, surface;
    uint16 speed_scale, slip, slip_limit, slope_response, effect_phase;
    uint32 compression_velocity, spring_force, damping;
} WHEEL_STATE;

typedef struct
{
    uint16 count, x[12], y[12];
} CURVE16;

typedef struct
{
    uint16 count;
    uint32 x[16], y[16];
} CURVE32;

typedef struct
{
    CURVE32 torque;
    uint16 cutoff, idle, center[2], amplitude[2], boost;
    uint32 drag, response[2], curvature[2];
} ENGINE_PARAMETERS;

typedef struct
{
    uint8 drive, variant, count, rear_drive;
    uint32 split;
    uint16 launch_rpm, shift_rpm[13];
    uint32 ratio[8], speed_ratio[8], inverse_inertia[8];
    uint16 radius[2], inverse_radius[2], rim[2];
    uint32 inverse_loss;
    uint16 torque_limit, peak_torque, inertia[2], rotating_mass[2];
} GEARBOX;

typedef struct
{
    uint16 minimum, maximum, hub_height, compression;
    uint32 stiffness, speed[2], damping[2], rate[2], limit[2], peak[2], slope[2];
    uint32 anti_roll, quadratic, mass, weight;
} SPRING_PARAMETERS;

typedef struct
{
    CURVE16 grip;
    uint16 slip_limit[12], drag[12], drive_peak, brake_peak;
} TRACTION_PARAMETERS;

typedef struct
{
    uint32 front, rear;
    uint16 width, height, front_distance, rear_distance, wheelbase, track;
    uint16 rear_share, front_share, half_track[2];
    uint8 kind;
    uint16 roll_transfer, pitch_transfer, ground_clearance, ride_height[2];
    uint32 mass, inverse_mass, inverse_sprung_mass;
    uint16 alignment[2], steering_peak, axle_angle;
    uint32 yaw_inertia, inertia[2][2];
    ENGINE_PARAMETERS engine;
    SPRING_PARAMETERS spring[2];
    uint32 top_speed;
    CURVE16 steering, cornering[2], slip[2], damping[2];
    CURVE32 response[2];
    TRACTION_PARAMETERS traction[2];
    uint32 grip_acceleration, tire_acceleration, center_shift;
    uint16 camber[2];
    GEARBOX gearbox;
    uint32 braking[2], handbrake, stopping_scale, brake_assist[2];
    uint32 weight, axle_weight[2], aero[3];
    uint16 lateral_wear[2], longitudinal_wear[2];
} VEHICLE_PARAMETERS;

typedef struct
{
    VEHICLE_PARAMETERS parameters;
    WHEEL_STATE wheels[4];
    VEHICLE_POSE body, ground;
    VEHICLE_CORNER bounds[2][4];
    uint8 slot, contact_impulse;
    uint16 peak_impact;
    uint32 time_step, inverse_step;
    uint16 control_delay, steering, throttle, drive_throttle, brake, front_brake, rear_brake, steering_velocity;
    uint8 gear, contact_mask;
    uint16 impact_ticks, speed, rpm, yaw_error, impact;
    uint32 lap_start;
    uint16 boost_rpm, boost_latch, steer_negative, steer_positive, lap;
    uint8 lap_flags, sector;
    uint16 filtered_yaw, filtered_yaw_velocity;
    uint32 engine_torque, engine_drag;
    uint8 countdown, mode, motion_locked, shift_mode;
    uint16 handbrake;
    uint8 ground_mask, pit_slot, behavior, rank, collision_flags, shift_delay;
    uint16 throttle_limit, speed_scale, speed_adjustment;
    uint8 contact_flags, launch_throttle;
    uint8 recovery, split_index, rumble_large, rumble_small;
    uint32 progress, braking_distance;
    uint16 wake, wake_blend;
    uint32 engine_speed, segment;
    uint16 drag, brake_scale, road_pitch, road_roll;
    uint32 front_downforce, rear_downforce;
    uint8 route, route_segment, current_speed_mode, next_speed_mode;
    uint32 target_speed, next_speed;
    uint8 finished, bounds_index, rev_limit, ghost, event, event_ticks, pedal_display, pit_approach;
    uint32 wear;
    uint32 velocity[3], forward_speed, lateral_speed, axle_speed[2];
    uint16 slip_angle[2], slip_scale[2];
    uint32 lateral_force[2], lateral_drag[2], drive_force[2], brake_force[2];
    uint8 axle_flags[2], proximity[8];
    uint16 tilt[2], yaw;
    uint32 yaw_velocity, tilt_velocity[2];
    uint32 forward_acceleration, lateral_acceleration, axle_lateral[2];
    uint32 traction[2], lateral_impulse;
    uint16 boost_drive, boost_torque, turbine[2], contact_normal[2];
    uint32 collision_impulse[2];
} VEHICLE_DYNAMICS;

typedef struct
{
    uint32 flags, segment;
    uint16 slot, controller, clut, tpage;
    VEHICLE_DYNAMICS dynamics;
    DISPLAY_WHEEL wheels[4];
} RACE_VEHICLE;

typedef struct
{
    char text[32];
    uint16 width, capacity;
    uint8 cursor, length, column, row;
} NAME_EDITOR;

extern NAME_EDITOR license_editor, result_editor, setup_editor, replay_editor;

typedef struct
{
    char name[32];
    uint16 first_block, blocks, car;
    uint8 exec_mode, subtype, run_mode, course, reserved[2];
    uint32 time, checksum;
} REPLAY_ENTRY;

typedef struct
{
    uint8 header[512], count, reserved;
    uint16 used, capacity, extra;
    REPLAY_ENTRY entries[64];
    uint16 links[1024];
    uint32 checksum;
    uint8 padding[116];
} REPLAY_DIRECTORY;

typedef struct
{
    REPLAY_DIRECTORY directory;
    uint8 payload[18176];
} REPLAY_FILE;

typedef struct
{
    REPLAY_DIRECTORY directory;
    uint8 sectors[913][128];
} DEMO_ARCHIVE;

extern DEMO_ARCHIVE demos;
void demo_archive_load(void);
uint32 demo_read(uint32 index, uint8 *payload, sint32 (*block_at)(const REPLAY_DIRECTORY *, uint32, sint32));
sint32 race_replay_block(const REPLAY_DIRECTORY *directory, uint32 entry, sint32 ordinal);
uint32 replay_payload_size(const uint8 *source, uint32 available);

typedef struct
{
    char name[4];
    uint32 time;
    uint16 car;
    uint8 reserved[10];
} ARCADE_TIME;

typedef struct
{
    char name[12];
    uint32 time;
    uint16 car;
    uint8 reserved[10];
} DRIVER_TIME;

typedef struct
{
    ARCADE_TIME lap, totals[8];
} ARCADE_RANKING;

typedef struct
{
    DRIVER_TIME license[3][8][8];
    uint8 places[24];
    DRIVER_TIME events[64][3], trials[21][2], alternate[6][2], rankings[3][20];
    ARCADE_TIME best[8][2];
    ARCADE_RANKING arcade[8], hifi[3];
} PROFILE_RESULTS;

DRIVER_TIME *license_time_records(void);

typedef struct
{
    ARCADE_TIME *lap, *totals;
    DRIVER_TIME *first, *second;
} RESULT_RECORDS;

typedef struct
{
    sint16 scroll;
    sint8 selected[24];
    uint8 brightness[24];
    sint16 x[24], y[24];
} MENU_LAYOUT_ROWS;

typedef struct
{
    uint8 *ordering;
    uint32 kind, port, buttons;
    uint16 x, y;
} MENU_EVENT;

typedef struct MENU_ITEM
{
    struct MENU_ITEM *next;
    uint32 price;
    uint16 index, model;
    uint8 kind, category, color, unavailable;
} MENU_ITEM;

typedef struct
{
    MENU_ITEM *head, *tail;
    uint32 count;
} MENU_ITEMS;

typedef struct
{
    uint16 x, y, width, height;
} MENU_RECT;

typedef struct
{
    sint16 left, top, right, bottom;
} MENU_BOX;

typedef struct
{
    uint8 step, intensity;
    sint16 direction;
} MENU_PULSE;

typedef struct
{
    MENU_RECT rect;
    MENU_ITEMS *entries;
    sint16 selection, top;
} MENU_WIDGET;

typedef struct MENU_CONTROL
{
    struct MENU_CONTROL *next;
    MENU_WIDGET *widget;
    MENU_RECT rect;
    uint32 kind;
} MENU_CONTROL;

typedef struct MENU_ACTION MENU_ACTION;
typedef struct MENU_TARGET MENU_TARGET;

struct MENU_TARGET
{
    MENU_TARGET *next;
    char name[64];
    uint32 mode;
    MENU_BOX bounds;
};

struct MENU_ACTION
{
    MENU_ACTION *next;
    MENU_TARGET *head, *tail;
    char name[64];
    uint32 origin;
};

typedef void (*MENU_EVENT_HANDLER)(const MENU_EVENT *event);

typedef struct
{
    MENU_EVENT_HANDLER active, wash, race_info, selection, confirmation, catalog, spec, more, trade;
    MENU_WIDGET *widgets[2];
    MENU_CONTROL *head, *tail, *selected;
    MENU_ACTION *actions, *last_action;
    const char *hovered;
    char back[64];
    uint32 blink;
    uint8 filter_specs, filter_hifi;
    uint16 selection_index;
    uint8 list_style, selecting, selection_mode, back_enabled;
} MENU_HANDLERS;

typedef struct
{
    uint32 x, y, target_x, target_y, selected, moving;
    MENU_RECT rectangles[50];
    uint32 count;
    uint32 glow_direction, glow, highlight_direction, highlight;
    uint32 first_port, second_port, delay, restore;
    sint16 saved_x[2], saved_y[2];
    uint16 history_x[2], history_y[2];
    uint16 background_x[2], background_y[2];
    sint16 progress_age;
    uint8 secondary, delay_frames, visible, preserve, pointer;
} MENU_CURSOR;

extern MENU_HANDLERS menu_handlers;
extern MENU_CURSOR menu_cursor;
void menu_input_reset(void);

typedef struct
{
    char distance_one[9];
    char distance_two[9];
    char distance_three[9];
    char distance_four[9];
    char distance_five[9];
    char distance_six[9];
    char distance_seven[9];
    char distance_eight[9];
    char distance_nine[9];
    char distance_ten[9];
    char distance_eleven[9];
    char demonstration[14];
    char demo_progress[18];
    char load_replay[19];
    char edit_title[25];
    char delete_replay[21];
    char loading[22];
    char editing[32];
    char deleting[24];
    char watch[20];
    char rename[30];
    char erase[30];
    char end[7];
    char play_demo[23];
    char mode[16];
    char manufacturer[16];
    char car[18];
    char course[17];
    char items[22];
    char lineup[20];
    char theater[15];
    char options[9];
    char bonus[15];
    char class_label[7];
    char speed[14];
    char acceleration[13];
    char handling[12];
    char style[17];
    char drift[10];
    char standard[9];
    char transmission[15];
    char automatic[13];
    char manual[9];
    char change_color[22];
    char grand_valley[13];
    char east_section[28];
    char east[20];
    char autumn_ring[12];
    char special_eleven[23];
    char special_five[22];
    char clubman_five[22];
    char special_short[17];
    char clubman_short[17];
    char high_speed[16];
    char forest[12];
    char mountain[15];
    char total[14];
    char fastest[14];
    char first_player[16];
    char second_player[16];
    char empty[22];
    char honda[12];
    char subaru[7];
    char toyota[7];
    char nissan[7];
    char mazda[6];
    char mitsubishi[11];
    char aston[13];
    char chevrolet[10];
    char chrysler[9];
    char tvr[4];
    char config[15];
    char config_one[17];
    char car_status[19];
    char tire_damage[16];
    char laps[8];
    char handicap[9];
    char music_effects[23];
    char music[8];
    char effects[13];
    char dual_shock[11];
    char vibration[11];
    char config_two[17];
    char view_status[17];
    char view_position[17];
    char chase_view[19];
    char course_map[15];
    char angle[16];
    char wide[7];
    char narrow[8];
    char normal_angle[8];
    char normal_view[8];
    char tight[10];
    char loose[9];
    char chase_one[14];
    char chase_two[14];
    char none_view[8];
    char none_map[8];
    char slow[7];
    char fast[7];
    char low[8];
    char high[5];
    char driver[10];
    char change_views[15];
    char hold_start[50];
    char defaults[15];
    char player_one[5];
    char player_two[5];
    char digital[9];
    char response[31];
    char center[8];
    char idle[14];
    char minimum[5];
    char maximum[5];
    char steering[10];
    char rear_view[17];
    char reverse[15];
    char emergency_brake[19];
    char shift_up[15];
    char shift_down[15];
    char config_three[18];
    char analog_one[23];
    char analog_two[23];
    char set_position[49];
    char unavailable[15];
    char right[36];
    char left[38];
    char steering_center[36];
    char steering_idle[45];
    char steering_max[47];
    char throttle_idle[45];
    char throttle_max[48];
    char brake_idle[39];
    char brake_max[50];
    char exit_menu[10];
    char unknown[2];
    char ending[25];
    char hi_res[20];
    char cancel[37];
    char lap_one[9];
    char lap_two[10];
    char lap_three[10];
    char lap_five[10];
    char lap_seven[10];
    char lap_ten[11];
    char lap_fifteen[11];
    char lap_twenty[11];
    char lap_thirty[11];
    char free_laps[8];
} ARCADE_MESSAGES;

extern ARCADE_MESSAGES arcade_strings;
extern const char *const theater_hints[5];

typedef struct
{
    uint32 (*run)(void);
    sint32 (*run_signed)(void);
} PAGE_ACTION;

typedef struct
{
    const char *title;
    sint8 alignment;
    uint8 palette;
    PAGE_ACTION tick, enter, resume;
    uint32 (*draw)(uint8 *, sint32, sint32, sint32);
    uint32 (*draw_page)(uint8 *, sint32, sint32, uint32, sint32);
    uint32 (*draw_style)(uint8 *, sint32, sint32, sint32, sint32);
} RACE_PAGE;

typedef struct
{
    RACE_PAGE laps;
    RACE_PAGE duel;
    RACE_PAGE results;
    RACE_PAGE entry;
    RACE_PAGE reward;
    RACE_PAGE prize;
    RACE_PAGE single;
    RACE_PAGE grid;
    RACE_PAGE practice;
    RACE_PAGE practice_license;
    RACE_PAGE trial;
    RACE_PAGE trial_license;
    RACE_PAGE records;
    RACE_PAGE details;
    RACE_PAGE battle;
    RACE_PAGE challenge;
    RACE_PAGE challenge_records;
    RACE_PAGE championship;
    RACE_PAGE hi_res_arcade;
    RACE_PAGE hi_res_gt;
    RACE_PAGE event;
    RACE_PAGE license_result;
    RACE_PAGE license_award;
    RACE_PAGE license_entry;
    RACE_PAGE event_results;
    RACE_PAGE begin;
    RACE_PAGE exit_delay;
    RACE_PAGE machine;
    RACE_PAGE pit;
    RACE_PAGE settings;
    RACE_PAGE adjustments;
    RACE_PAGE adjustment;
    RACE_PAGE parts;
    RACE_PAGE part;
    RACE_PAGE entrants;
    RACE_PAGE record_delay;
    RACE_PAGE demos;
} RACE_PAGES;

typedef struct
{
    MENU_CHOICE slot, change, retry, confirm, transmission, start, leave;
    uint8 cancel_enabled;
} RACE_CHOICES;

typedef struct
{
    MENU_CHOICE style[2], transmission[2];
} ARCADE_CHOICES;

extern RACE_CHOICES race_choices;
extern ARCADE_CHOICES arcade_choices;
void race_choices_reset(void);
void arcade_choices_reset(void);

typedef struct
{
    uint16 page;
    uint32 uv;
    uint16 width, height;
} MENU_SPRITE;

typedef struct
{
    MENU_SPRITE makers[13];
    MENU_SPRITE courses[8];
    MENU_SPRITE induction[3];
    MENU_SPRITE badges[4];
    MENU_SPRITE cars[4];
    MENU_SPRITE headings[6];
    MENU_SPRITE medals[3];
    MENU_SPRITE frames[2];
    MENU_SPRITE events[8];
    MENU_SPRITE rewards[4];
    MENU_SPRITE buttons[34];
    MENU_SPRITE spinner[1];
    MENU_SPRITE tracks[8], short_tracks[3], classes[3];
    uint8 frame;
} ARCADE_ICONS;

extern ARCADE_ICONS arcade_icons;
extern const MENU_SPRITE license_icons[4];
extern const uint8 menu_colors[25][3];

typedef struct
{
    uint8 flags, style;
    const char *text;
    const MENU_SPRITE *sprite;
} VERTICAL_ROW;

typedef struct
{
    sint8 count, selected, visible, gap;
    uint8 layout;
    sint8 height, spacing, wrap, previous, motion, timer;
    VERTICAL_ROW *rows;
} VERTICAL_MENU;

typedef struct
{
    VERTICAL_MENU mode;
    VERTICAL_ROW mode_rows[6];
    VERTICAL_MENU maker;
    VERTICAL_ROW maker_rows[10];
    VERTICAL_MENU race;
    VERTICAL_ROW race_rows[3];
    VERTICAL_MENU first;
    VERTICAL_ROW first_rows[10];
    VERTICAL_MENU second;
    VERTICAL_MENU sound;
    VERTICAL_ROW sound_rows[6];
    VERTICAL_MENU view;
    VERTICAL_ROW view_rows[4];
    VERTICAL_MENU controls_one;
    VERTICAL_ROW controls_one_rows[11];
    VERTICAL_MENU controls_two;
    VERTICAL_MENU calibration_one;
    VERTICAL_ROW calibration_one_rows[8];
    VERTICAL_MENU calibration_two;
    VERTICAL_MENU theater;
    VERTICAL_ROW theater_rows[5];
    VERTICAL_MENU setups;
    VERTICAL_MENU replays;
} ARCADE_SELECTORS;

extern ARCADE_SELECTORS arcade_selectors;
void arcade_selectors_reset(void);

typedef struct
{
    VERTICAL_MENU single;
    VERTICAL_ROW single_rows[5];
    VERTICAL_MENU grid;
    VERTICAL_ROW grid_rows[6];
    VERTICAL_MENU practice;
    VERTICAL_ROW practice_rows[3];
    VERTICAL_MENU trial;
    VERTICAL_ROW trial_rows[7];
    VERTICAL_MENU battle;
    VERTICAL_ROW battle_rows[4];
    VERTICAL_MENU challenge;
    VERTICAL_ROW challenge_rows[5];
    VERTICAL_MENU championship;
    VERTICAL_ROW championship_rows[3];
    VERTICAL_MENU hires;
    VERTICAL_ROW hires_rows[5];
    VERTICAL_MENU events;
    VERTICAL_ROW events_rows[6];
    VERTICAL_MENU records;
    VERTICAL_MENU pit;
    VERTICAL_ROW pit_rows[5];
    VERTICAL_MENU settings;
    VERTICAL_ROW settings_rows[5];
    VERTICAL_MENU setups;
    VERTICAL_MENU replays;
    VERTICAL_MENU parts;
    VERTICAL_MENU theater;
    VERTICAL_ROW theater_rows[5];
    VERTICAL_MENU laps;
    VERTICAL_ROW final_rows[3], parts_rows[9];
} RACE_SELECTORS;

extern RACE_SELECTORS race_selectors;
void race_selectors_reset(void);

extern RACE_PAGES race_pages;
void race_pages_reset(void);
uint32 race_action_run(PAGE_ACTION action);

typedef uint32 (*ARCADE_PAGE_CALLBACK)(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color);

typedef struct
{
    const char *title;
    sint8 alignment;
    uint8 palette;
    PAGE_ACTION tick, enter, resume;
    ARCADE_PAGE_CALLBACK draw;
} ARCADE_PAGE;

typedef struct
{
    ARCADE_PAGE language;
    ARCADE_PAGE begin;
    ARCADE_PAGE exit_delay;
    ARCADE_PAGE mode;
    ARCADE_PAGE race;
    ARCADE_PAGE manufacturer;
    ARCADE_PAGE car;
    ARCADE_PAGE course;
    ARCADE_PAGE two_players;
    ARCADE_PAGE options;
    ARCADE_PAGE replay;
    ARCADE_PAGE delay;
    ARCADE_PAGE bonus;
    ARCADE_PAGE demos;
} ARCADE_PAGES;

extern ARCADE_PAGES arcade_pages;
void arcade_pages_reset(void);
extern const uint8 arcade_palettes[7];

typedef union
{
    RACE_PAGE *race;
    ARCADE_PAGE *arcade;
} MENU_PAGE_REF;

typedef struct
{
    MENU_PAGE_REF pages[16], previous;
    const uint8 *packets[2];
    uint16 horizontal, vertical, width, height, horizontal_step, vertical_step;
    uint8 depth, enabled, exit_requested, flags, motion, full_screen;
    uint8 pulse, caption, blink_frame, visible;
} MENU_NAVIGATION;

extern MENU_NAVIGATION race_navigation, arcade_navigation;

typedef struct
{
    uint8 state, actuators, pending, small, large, output[2];
} PAD_PORT;

typedef struct
{
    PAD_PORT ports[8];
    uint32 present, changed;
    uint8 types[8], counts[16];
    uint8 live[2][64], snapshot[2][64];
} PAD_BUS;

extern PAD_BUS pad_bus;
const uint8 *pad_packet(uint32 slot);
uint32 pad_poll_ports(void);
uint32 pad_scan_ports(void);
uint32 pad_port_update(uint32 port, uint32 slot);

typedef struct
{
    const uint8 *device[2];
    uint8 variant[2], lower, upper;
    sint8 editing, enabled, calibration, bonus, bonus_count;
} ARCADE_OPTIONS;

extern ARCADE_OPTIONS arcade_options;
extern const uint8 menu_pulse_colors[17][3];

__declspec(noreturn) void game_failure(const char *boundary, uint32 address);

__declspec(noreturn) void arithmetic_failure(uint32 code);
uint32 menu_two_line_caption_draw(uint8 *ordering, sint32 x, sint32 y, const char *first_text, const char *second_text, sint32 intensity);
void sound_voice_tick_if_enabled(void);
uint32 race_results_panel_draw(uint8 *ordering, uint32 mode, uint32 show_hints);
sint32 menu_name_keyboard_panel_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
void race_time_roster_draw(uint8 *ordering, sint32 y, sint32 count);
uint32 race_results_commit(void);
uint32 menu_result_mode0_run(uint8 flags, sint16 index, ARCADE_TIME *first, ARCADE_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra, uint8 panel);

void sound_voice_reverb(sint8 *handle, uint8 reverb);
void sound_voice_priority(sint8 *handle, uint8 priority);
uint32 sound_engine_relocate(ENGINE_BANK *bank, const uint8 *image, uint32 size, uint32 spu_base);
void sound_engine_channel_init(ENGINE_CHANNEL *channel, const ENGINE_BANK *bank, uint8 priority);
void sound_engine_channel_stop(ENGINE_CHANNEL *channel);
void sound_engine_channel_priority(ENGINE_CHANNEL *channel, uint8 priority);
void sound_shutdown(void);
void race_sound_sample_upload(uint32 spu_address, const uint8 *source, uint32 size);
void sound_engine_pitch(ENGINE_CHANNEL *channel, uint32 slot, uint32 speed, uint32 smooth);
void sound_engine_volume(ENGINE_CHANNEL *channel, uint32 slot, sint32 speed, uint32 smooth);
void sound_engine_channel_update(ENGINE_CHANNEL *channel);
sint32 race_speed_percent(sint32 percent);
sint32 race_balance_config(uint32 enabled);
sint32 race_balance_boost(VEHICLE_DYNAMICS *car, sint32 lap_delta, sint32 distance_delta);
sint32 race_balance_slow(VEHICLE_DYNAMICS *car, sint32 lap_delta, sint32 distance_delta);
uint32 race_balance_update(VEHICLE_DYNAMICS *reference_car, VEHICLE_DYNAMICS *car);
sint32 race_speed_apply(VEHICLE_DYNAMICS *car);
sint32 race_position_delta(VEHICLE_DYNAMICS *first_car, VEHICLE_DYNAMICS *second_car, sint32 *lap_delta, sint32 *distance_delta);
sint32 race_position_compare(RACE_VEHICLE *cars, sint32 first, sint32 second);
sint32 race_positions_init(RACE_VEHICLE *cars, sint32 count);
sint32 race_positions_sort(RACE_VEHICLE *cars, sint32 count);
sint64 int64_divide(sint64 numerator, sint64 denominator, uint32 caller_link);
uint64 int64_negate(uint64 value);
uint64 uint64_divide(uint64 numerator, uint64 denominator, uint64 *remainder);

typedef struct
{
    PAD_STATE buttons;
    uint16 port, pressed, held;
    uint8 connected, family, flags, steering, throttle, brake;
} RACE_PAD;

typedef struct
{
    uint16 flags, steering, brake, throttle;
    uint8 shift, reverse, handbrake;
} DRIVER_INPUT;

typedef struct
{
    uint8 reverse, clutch;
    sint8 shift;
} GEAR_INPUT;

extern PAD_STATE race_menu_pads[2];
extern RACE_PAD driver_pads[2], playback_pad;
uint32 race_input_reset(PAD_STATE *state, uint8 delay, uint8 interval);
sint32 input_decode(PAD_STATE *state, const uint8 *packet);
void input_buttons_reset(PAD_STATE *state);
uint32 input_buttons_update(PAD_STATE *state, uint32 buttons);
sint32 input_button_repeat(BUTTON_REPEAT *counter, uint32 held);
sint32 input_connected(uint32 port);
void input_stop_when_ready(void);
uint32 input_rumble(uint32 slot, uint8 small, uint8 large);
uint32 model_translation(const uint32 *vector_nullable);
uint32 fixed_sqrt(uint32 value, uint32 fractional_bits);
uint32 vector_length10(const uint32 vector[3]);
void vector_lerp(uint32 out[3], const uint32 first[3], const uint32 second[3], sint32 fraction);

typedef union
{
    struct
    {
        uint32 xy, z;
    };

    sint16 v[4];
} MODEL_VECTOR;

typedef struct
{
    uint32 materials[2];
    MODEL_VECTOR vertices[206];
    uint16 counts[8];
    uint32 packets[2][2079];
} SKY_MESH;

extern SKY_MESH sky_mesh;
extern const uint8 sky_record_words[8];

typedef union
{
    sint16 v[10];
    uint32 word[5];
} ROTATION;

typedef union
{
    struct
    {
        sint16 x, y;
    };

    uint32 packed;
} SCREEN_POINT;

typedef struct
{
    sint16 left, top, right, bottom, center_x, center_y;
    sint16 distance, margin_x, margin_y, width, height;
    uint32 scale, scale_squared, scale_exponent;
    sint16 slope[4];
    SCREEN_POINT corners[8];
    ROTATION horizontal, vertical;
    uint16 near_z, far_z;
    uint32 position[3];
    sint16 angles[3];
    ROTATION rotation, inverse;
} SCENE_VIEW;

typedef struct
{
    uint32 position[3];
    sint16 angles[3];
    ROTATION rotation;
} MODEL_POSE;

typedef struct
{
    uint32 color, alternate_color;

    union
    {
        uint32 texture;

        struct
        {
            uint16 clut, page;
        };
    };

    uint8 *ordering, *first, *last, *cursor;
    uint32 split_area;
    uint16 split_depth;
    sint16 clip_count;
} POLYGON_CHAIN;

typedef struct
{
    MODEL_VECTOR position;

    union
    {
        uint32 screen;

        struct
        {
            sint16 x, y;
        };
    };

    union
    {
        uint32 uv;

        struct
        {
            uint16 u, v;
        };
    };

    uint32 color;
    sint16 distance[5];
    uint16 flags;
} CLIP_VERTEX;

typedef struct
{
    MODEL_VECTOR position;

    union
    {
        uint32 screen;

        struct
        {
            sint16 x, y;
        };
    };

    union
    {
        uint16 uv;
        uint8 texel[2];
    };

    uint16 flags;
} SPLIT_VERTEX;

typedef struct
{
    POLYGON_CHAIN chain;
    SPLIT_VERTEX split[4];
    CLIP_VERTEX clip[14];
    MODEL_VECTOR saved_clip[4];
    uint8 *background_ordering;
    uint32 fog_color[3], fog_offset;
    uint8 *draw_ordering, *draw_cursor;
    uint32 quad_screen;
    ROTATION segment_rotation;
    uint32 segment_base[3], segment_origin[3], reverse_facing;
    uint16 billboard_sin, billboard_cos, sprite_shift;
    uint16 fog_coefficient;
    SCENE_VIEW view;
    MODEL_POSE object;
    ROTATION transform, reflection, wheel_rotation;
    uint32 wheel_position[3], reflection_color[2];
    uint32 palette_bias, reflection_mask, reflection_texture;
    sint16 winding, reflection_shift, reflection_x, reflection_y, attenuation;
    uint16 wheel_clut, wheel_page;
    MODEL_VECTOR eye, translation;
    uint32 origin[3];
    uint16 depth_shift, model_shift;
} GEOMETRY_WORKSPACE;

void preview_camera_set(SCENE_VIEW *view, sint16 yaw, sint16 pitch, sint16 roll);
void preview_object_set(sint16 yaw, sint16 pitch, sint16 roll, uint32 x, uint32 y, uint32 z, uint32 offset_y);
void view_projection_bind(const SCENE_VIEW *view);

extern GEOMETRY_WORKSPACE geometry_workspace;
extern const ROTATION identity_rotation;

sint32 model_rotation(ROTATION *matrix, sint16 x, sint16 y, sint16 z);
sint32 angles_lerp(sint16 out[3], const sint16 first[3], const sint16 second[3], sint32 fraction);
uint32 model_rotate_vector(uint32 out[3], const ROTATION *matrix, const uint32 vector[3]);
void vector_subtract(uint32 out[3], const uint32 first[3], const uint32 second[3]);
sint32 vector_narrow(sint16 out[3], const uint32 vector[3]);
sint32 matrix_multiply(ROTATION *out, const ROTATION *left, const ROTATION *right);
void vector_add(uint32 out[3], const uint32 first[3], const uint32 second[3]);
uint32 matrix_bind_negated_axes(const ROTATION *matrix);
sint32 matrix_scale_gte(ROTATION *out, const ROTATION *matrix, uint16 scale);
void matrix_shift(ROTATION *out, const ROTATION *matrix, sint32 shift);
uint32 matrix_transpose(ROTATION *out, const ROTATION *matrix);
void rotate_direction(sint16 vector[3], const uint32 matrix[5]);
sint32 matrix_rotate_short(MODEL_VECTOR *out, const ROTATION *matrix, const MODEL_VECTOR *vector);
sint32 text_glyph(uint8 glyph);
void race_text_position_set(sint16 x, sint16 y);
void text_advance(sint16 advance);
uint32 text_bind(uint8 *ordering_link);
uint32 race_text_draw(uint8 *ordering_link, sint16 x, sint16 y, const char *text);
uint32 race_signed_text_draw(char *text);
sint32 text_font(sint32 index);

typedef struct
{
    uint16 uv;
    uint8 width, height, left, top, advance;
    uint16 kerning;
} FONT_GLYPH;

typedef struct
{
    const FONT_GLYPH *glyphs;
    uint32 color;
    uint8 *link;
    uint16 base_clut, page, clut;
    sint16 x, y, offset, advance;
} FONT_STATE;

extern FONT_STATE race_text, arcade_text, ending_text;

typedef struct
{
    FONT_STATE primary, symbols;
    sint16 font, symbol_font;
} MENU_TEXT;

extern MENU_TEXT menu_text;
uint32 font_select(FONT_STATE *state, sint32 index);
void font_draw_fixed(FONT_STATE *state, uint8 **cursor, uint8 glyph, sint32 advance);
extern sint8 loaded_font_page;
extern const FONT_GLYPH *const font_glyphs[4];
void font_texture_reset(FONT_STATE *state, uint32 page);
uint32 font_glyph_width_measure(const FONT_GLYPH *glyph, uint8 next);
uint8 *font_emit_glyph(const FONT_STATE *state, uint8 *link, uint8 *packet, const FONT_GLYPH *glyph, uint32 x, uint32 y);
uint8 *primitive_texture_page(uint8 *ordering_link);
sint32 cd_stream_can_read(uint32 state);
sint32 cd_command(uint8 command, uint8 *parameter);

extern const sint16 circle_height[4097];
sint32 matrix_angles(sint16 output[3], const ROTATION *matrix);
sint32 angle_asin(sint16 value);
sint32 angle_atan(sint16 x, sint16 y);
sint32 model_orientation(SCENE_VIEW *view, const ROTATION *reference);
sint32 cd_pending_command(void);
void race_cd_default_sync(uint8 status, const uint8 *result);
void race_cd_init_sync_filtered(uint8 status, const uint8 *result);
sint32 cd_stop_update(uint32 stop);
uint32 cd_sector_end(uint32 sector, uint32 size);
void cd_mode(uint8 mode);
void cd_filter(uint8 file, uint8 channel);
void cd_parameter(uint16 parameter);
void cd_buffers(uint32 first, uint32 second, uint32 mode);
sint32 cd_stop(void);
uint32 race_bcd_decode(uint32 value);
uint32 race_bcd_encode(uint32 value);
sint32 race_cd_directory_reset(void);

typedef struct
{
    uint8 index;
    sint8 code;
} MODEL_COLOR;

typedef struct
{
    uint8 count;
    MODEL_COLOR entries[16];
} MODEL_COLORS;

typedef struct
{
    uint8 red, green, blue, percent;
} COURSE_TINT;

typedef struct
{
    uint8 camera_flags, depth_start, depth_end, depth_strength;
    COURSE_TINT tints[3];
} COURSE_LIGHTING;

typedef struct
{
    uint32 sector, sectors;
} STREAM_EXTENT;

typedef struct
{
    char code[6], title[21];
    MODEL_COLORS colors;
} MODEL_INFO;

typedef struct
{
    char code[19], title[29];
    COURSE_LIGHTING lighting;
} COURSE_INFO;

typedef struct
{
    char code[5], title[27];
    STREAM_EXTENT extent;
} MUSIC_INFO;

typedef struct
{
    uint16 course_count, model_count, music_count, video_count;
    COURSE_INFO courses[63];
    MODEL_INFO models[344];
    MUSIC_INFO music[26];
    STREAM_EXTENT videos[11];
    char settings[752];
} SYSTEM_CATALOG;

extern SYSTEM_CATALOG system_catalog;
const MODEL_INFO *catalog_model(uint32 index);
const COURSE_INFO *catalog_course(uint32 index);
const MUSIC_INFO *catalog_music(uint32 index);
const char *catalog_field(const char *source, sint32 index, char *destination, uint32 capacity);
const char *catalog_setting(const char *name, uint32 length);

const char *resource_name_get(uint32 index);
const MODEL_COLORS *resource_pairs(uint32 index);
uint32 resource_pairs_count_get(uint32 index);

typedef struct
{
    const uint8 *records, *end;
    const uint8 *labels[16];
    uint32 stride, label_count;
    uint16 count;
} PART_SECTION;

typedef struct
{
    PART_SECTION sections[39];
} CAR_INFO;

extern CAR_INFO car_info;
void car_database_load(const char *path, uint32 size, void (*read_file)(const char *, uint8 *, uint32), void (*bind)(PART_SECTION *, const uint8 *, uint32));
const uint8 *part_record(const PART_SECTION *section, uint32 id);
const char *car_model_code(uint32 id);
const uint8 *resource_records_end(const uint8 *base, uint32 count, const uint8 *end);
void resource_records_relocate(PART_SECTION *section);
void resource_section_relocate(PART_SECTION *section, const uint8 *data, uint32 bytes);

sint32 string_decimal_parse(const char *source);
const char *environment_find(const char *name, uint32 length);

sint32 render_context_init(MODEL_POSE *object);

typedef struct
{
    const MODEL_VECTOR *vertices, *normals;
    const uint32 *records[8];
    uint16 vertex_count, normal_count, count[8];
    MODEL_VECTOR lower, upper;
    sint16 exponent, radius;
} CAR_MESH;

typedef struct
{
    uint16 count[2], exponent;
    MODEL_VECTOR lower, upper;
    const MODEL_VECTOR *faces[2];
} CAR_SHADOW;

typedef struct
{
    sint16 wheel[4][4];

    struct
    {
        sint16 width, radius;
    } axle[2];

    uint32 distance[3];
    CAR_MESH levels[3];
    CAR_SHADOW shadow;
    uint32 file[24576 / 4];
} CAR_GEOMETRY;

extern CAR_GEOMETRY car_models[6];
extern const uint8 face_words[8];
uint32 model_polygons(const CAR_MESH *model);

static inline void model_vector_load(uint32 reg, const MODEL_VECTOR *vector)
{
    xport_gte_write_data(reg, vector->xy);
    xport_gte_write_data(reg + 1, vector->z);
}

void model_bundle_relocate(CAR_GEOMETRY *bundle, uint32 size, uint32 page);
uint32 matrix_negate_axes(ROTATION *out, const ROTATION *matrix);

sint32 race_session_enter(void);
sint32 race_session_restore(void);
void race_effects_load(uint32 mode);
sint32 race_session_loop(void);
sint32 race_track_load(uint32 track);
sint32 race_cars_load(void);
sint32 race_car_palettes(uint32 track);
void race_cars_invalidate(void);

typedef struct
{
    char standing_km[11];
    char standing_quarter[10];
    char short_km[7];
    char short_quarter[6];
    char battle[18];
    char arcade[7];
    char automatic[14];
    char championship[14];
    char changing_tires[20];
    char resume[10];
    char fastest_lap[14];
    char finals[7];
    char finals_results[17];
    char finish[8];
    char rev_up[20];
    char end[14];
    char exit_race[16];
    char ghost[15];
    char go[11];
    char gran_turismo[13];
    char foundation[24];
    char goal_time[10];
    char lap[7];
    char lap_time[17];
    char license[9];
    char license_test[21];
    char loading[21];
    char manual[10];
    char max_mph[16];
    char max_speed[22];
    char next[10];
    char pit_in[11];
    char points[6];
    char point_ranking[23];
    char press_button[25];
    char qualify[15];
    char ready[10];
    char replay[8];
    char results[10];
    char running[12];
    char single_race[15];
    char skip_qualify[27];
    char start[9];
    char start_finals[17];
    char start_qualify[22];
    char session[9];
    char trial_heading[19];
    char test_results[23];
    char test_run[18];
    char time_trial[19];
    char total_record[14];
    char total_time[13];
    char winner[10];
    char wrong_way[20];
    char fail[15];
    char pass[17];
    char first[5];
    char second[5];
    char third[5];
    char fourth[5];
    char fifth[5];
    char sixth[5];
} RACE_MESSAGES;

typedef struct
{
    char off[5];
    char on[5];
    char save_replay[20];
    char delete_replay[18];
    char edit_replay_title[25];
    char load_replay[16];
    char load_ghost[26];
    char slot_one[13];
    char slot_two[13];
    char change_slot[14];
    char exit_menu[8];
    char yes[4];
    char no[5];
    char card_one[21];
    char card_two[21];
    char choose_slot[29];
    char first_slot[21];
    char second_slot[21];
    char other_slot[30];
    char checking[22];
    char no_card[34];
    char card_corrupt[29];
    char unformatted[37];
    char confirm_format[28];
    char formatting[23];
    char format_failed[28];
    char format[12];
    char no_space[39];
    char save_failed[36];
    char retry_save[29];
    char game_exists[31];
    char confirm_overwrite[24];
    char saving[27];
    char saved[24];
    char changed[25];
    char deleted[11];
    char save_again[23];
    char cancel[8];
    char confirm_load[21];
    char load[9];
    char no_replay[30];
    char no_setup[34];
    char no_game[27];
    char load_failed[32];
    char invalid_replay[36];
    char invalid_setup[35];
    char invalid_game[28];
    char retry_load[25];
    char loading[23];
    char loaded[24];
    char load_again[19];
    char canceled[12];
    char checking_card[32];
    char keep_card[32];
    char complete[9];
    char checking_data[23];
    char replay_warning[27];
    char setup_warning[35];
    char game_warning[28];
    char check_again[32];
    char retry[16];
    char setup_corrupt[35];
    char replay_corrupt[27];
    char replace_data[41];
    char overwrite[16];
    char deleting_corrupt[36];
    char deleting[24];
    char changing[25];
    char data_save_failed[36];
    char end[5];
    char single_race[17];
    char time_trial[17];
    char battle[17];
    char trial[17];
    char hi_res_arcade[14];
    char hi_res_gt[10];
    char results[10];
    char new_record[24];
    char enter_name[22];
    char total_time[13];
    char lap_time[17];
    char lap[7];
    char cancel_result[10];
    char new_best[16];
    char player_one_wins[24];
    char player_two_wins[24];
    char draw[14];
    char bonus_item[28];
    char start[9];
    char try_again[19];
    char change_car[19];
    char change_course[18];
    char records[8];
    char show_records[12];
    char replay[14];
    char save_replay_action[26];
    char load_ghost_action[36];
    char exit_race[8];
    char show_grid[25];
    char grid[17];
    char car[9];
    char no_entry[18];
    char resume[10];
    char you_are_the[14];
    char series_champion[23];
    char gold_prize[24];
    char silver_prize[26];
    char bronze_prize[27];
    char failed[14];
    char press_button[25];
    char congratulations[24];
    char license_b[26];
    char license_a[26];
    char license_ia[26];
    char try_session[20];
    char number[3];
    char session[12];
    char new_car[28];
    char check_garage[31];
    char bonus_credits[24];
    char total_credits[15];
    char pole_position[17];
    char you_win[21];
    char credits[3];
    char championship_bonus[28];
    char challenge_quarter[19];
    char challenge_km[20];
    char challenge_speed[27];
    char records_quarter[21];
    char records_km[22];
    char records_speed[30];
    char time[7];
    char ranking[11];
    char max_speed[22];
    char unranked[25];
    char ordinal[5];
    char mph_value[7];
    char championship[14];
    char next_session[20];
    char transmission[13];
    char automatic[3];
    char manual[3];
    char change_parts[21];
    char parts_settings[19];
    char confirm_qualify[28];
    char confirm_race[22];
    char race_yes[4];
    char race_no[5];
    char skip_qualify[28];
    char exit_championship[24];
    char fr[6];
    char ff[6];
    char four_wd[4];
    char mr[7];
    char rr[14];
    char hp[3];
    char lb[3];
    char pts[8];
    char rpm[4];
    char mph[5];
    char rpm_value[6];
    char rpm_scale[9];
    char pound_feet[6];
    char torque_unit[7];
    char power_unit[4];
    char max_power[16];
    char max_torque[16];
    char r1[3];
    char l1[3];
    char right[2];
    char left[2];
    char free_blocks[18];
    char car_settings[30];
    char test_run[18];
    char start_qualify[26];
    char start_race[20];
    char end_race[21];
    char entry_list[21];
    char starting_grid[28];
    char settings[18];
    char parts[25];
    char save_settings[28];
    char load_settings[28];
    char go_back[9];
    char suspension[12];
    char engine[7];
    char aerodynamics[14];
    char drivetrain[16];
    char aspiration[12];
    char front[10];
    char rear[11];
    char balance[14];
    char spring_rate[13];
    char ride_height[17];
    char damper[15];
    char stabilizer[15];
    char camber[12];
    char brakes[8];
    char boost_pressure[15];
    char gear_ratio[18];
    char downforce[15];
    char drag[15];
    char tires[17];
    char wheels[8];
    char brake_type[16];
    char brake_controller[19];
    char suspension_type[18];
    char computer[11];
    char turbine_type[15];
    char na_tuning[16];
    char aero_parts[24];
    char gear_type[15];
    char flywheel[15];
    char clutch[10];
    char drive_shaft[16];
    char muffler[20];
    char intercooler[20];
    char first[4];
    char second[4];
    char third[4];
    char fourth[4];
    char fifth[4];
    char sixth[4];
    char seventh[4];
    char final_drive[7];
    char boost[10];
    char front_stabilizer[20];
    char rear_stabilizer[20];
    char normal[8];
    char front_value[6];
    char rear_value[6];
    char semi_hh[17];
    char semi_sh[17];
    char semi_hs[17];
    char semi_ss[17];
    char racing_hh[16];
    char racing_sh[16];
    char racing_hs[16];
    char racing_ss[16];
    char racing[13];
    char sports[10];
    char semi_racing[13];
    char racing_support[15];
    char soft[8];
    char medium[7];
    char hard[5];
    char tuned_rom[18];
    char spec_one[10];
    char spec_two[10];
    char spec_three[10];
    char spec_four[10];
    char stage_one[8];
    char stage_two[8];
    char stage_three[8];
    char close_ratio[12];
    char super_close[18];
    char single[8];
    char twin[8];
    char triple[9];
    char carbon[12];
    char save_game[19];
    char load_game[17];
    char new_file[20];
    char exit_file[12];
    char ok_file[8];
    char replay_trial[20];
    char replay_quarter[6];
    char replay_km[7];
    char replay_speed[22];
    char replay_championship[14];
    char test_course[19];
    char license[9];
    char license_b_format[14];
    char license_a_format[14];
    char license_ia_format[15];
    char wrong_car[37];
    char missing_parts[28];
    char file_load[20];
    char file_overwrite[15];
    char file_cancel[8];
    char file_new[20];
    char execute[10];
    char delete_file[10];
    char change_name[15];
    char file_space[34];
    char play[18];
    char wrong_mode[39];
    char create_replay[27];
    char choose_blocks[34];
    char delete_pad[31];
    char delete_twist[28];
    char need_sector[26];
    char free_sector[39];
    char sector[8];
    char file_number[7];
    char spot_race[18];
    char sunday_cup[12];
    char clubman_cup[13];
    char gt_cup[8];
    char international_cup[10];
    char normal_car[16];
    char tuned_car[21];
    char lightweight[14];
    char ff_cup[8];
    char fr_cup[8];
    char four_wd_cup[10];
    char mega_cup[10];
    char japan_us[20];
    char japan_uk[19];
    char us_uk[14];
    char valley[16];
    char all_night_one[14];
    char all_night_two[15];
    char ghost[9];
} MENU_MESSAGES;

typedef struct
{
    const char *text;
    sint16 x;
} RACE_LABEL;

typedef struct
{
    RACE_LABEL status_labels[9], headings[21];
    char course[36], car[36], session[24], route[32];
    uint32 countdown_color;
    char total[16], split[16], best[16], record[16], difference[16];
} RACE_CAPTIONS;

typedef struct
{
    const uint8 *items;
    uint8 disconnected[2], blink;
    sint8 selected, count;
    sint16 x, y, width, height;
} PAUSE_MENU;

extern PAUSE_MENU pause_menu;
extern RACE_CAPTIONS race_captions;
extern RACE_MESSAGES race_messages;
extern MENU_MESSAGES race_strings;

typedef struct
{
    char title[39], words[68][29];
    uint8 groups, starts[5];
} LICENSE_LESSON;

extern LICENSE_LESSON license_lessons[24];
void license_lessons_load(const uint8 *source, uint32 size);
const LICENSE_LESSON *license_names(void);
const char *pause_item_text(uint32 item);
const char *race_ordinal(uint32 place);
void race_labels_center(sint32 font, RACE_LABEL *labels, uint32 count);

void race_text_bind(const uint8 *items);
sint32 race_arcade_track(uint32 track);
sint32 race_track_index(uint32 track);
extern const char *const *const arcade_opponents[4];
extern const char *const arcade_courses[9];
extern const char *const hifi_courses[4];
extern const char *const trial_courses[22];

typedef struct
{
    const char *courses[7];
    uint32 parameters[6], prizes[8];
    const char *const *opponents;
    const char *awards[2];
    uint16 laps;
    uint8 races, award_count;
} RACE_EVENT;

const RACE_EVENT *current_race_event(void);

sint32 race_track_find(const char *const *names, const char *name);
sint32 race_track_invalidate(void);
sint32 race_session_prepare(void);

enum
{
    ROSTER_CAPACITY = 6,
    OPPONENT_COUNT = ROSTER_CAPACITY - 1
};

typedef struct
{
    uint16 id;
    uint8 variant;
    uint8 grid_pos;
    uint16 clut;
    uint16 tpage;
    const CAR_GEOMETRY *geometry;
    uint16 tint_masks[32];
} RACE_CAR_ENTRY;

typedef struct
{
    uint8 brake, clutch, stabilizer, camber, ride_height, spring;
    uint8 dampers[4], brake_level, stabilizer_level, damper_level;
} AXLE_SETUP;

typedef struct
{
    uint16 equipment[23], gears[8];
    uint8 gear_count, boost;
    AXLE_SETUP axle[2];
    uint16 rpm;
    uint8 body, variant, transmission, reserved;
} CAR_SETUP;

typedef struct
{
    char code[6];
    uint16 model_flags;
    sint16 marker_z, marker_x, width, height, wheelbase;
    uint8 distribution, idle;
    sint16 track[2], gears[8], final_drive;
    uint8 gear_count, loss, engine_limit, boost, brakes[2];
    uint8 engine_scale, redline, cutoff, engine_parameter, rpm[16];
    uint8 steering_count, steering_input[6], steering_output[6], drive_mode, differential[4];
    uint8 samples, inertia[3];
    sint16 mass;
    uint8 balance, transmission_rate, alignment[2], resistance[4], tire_radius[2];
    uint8 tire_width[2], rim[2], aspect[2], camber[2], suspension[2][12];
    uint8 grip[2], clutch[2], drivetrain, torque_limit, tire_scale[2];
    uint8 steering[2][17], traction[4][19], slip[2][13], ride_height[2], axle_mode, torque_split;
    uint8 response[2][9], damping[2][9];
    uint16 torque[16];
    uint8 traction_extra[4][6];
    uint16 engine_sound;
    uint8 turbo[6], grip_scale[2];
    uint16 exhaust_sound;
} CAR_SPECIFICATION;

typedef struct CONFIG_FIELD CONFIG_FIELD;

typedef struct
{
    CAR_SETUP setup[2];
    CAR_SPECIFICATION specs[ROSTER_CAPACITY];
    RACE_CAR_ENTRY cars[ROSTER_CAPACITY];
    uint32 initial_seed;
    uint8 configured_count;
    sint16 active_count;
    sint16 slot_count;
    uint16 points[ROSTER_CAPACITY];
    uint16 selections[ROSTER_CAPACITY];
    uint8 ranks[ROSTER_CAPACITY];
    sint8 running_order[ROSTER_CAPACITY];
} RACE_ROSTER;

sint32 angle_sin(uint32 angle);
sint32 angle_cos(uint32 angle);

typedef struct
{
    uint16 car_id;
    uint8 grid_pos, position, finish;
} RACE_PLAYER;

typedef struct
{
    uint32 mode, target_time;
    const char *car_name, *course_name;
    uint32 first_request, second_request;
} LICENSE_TEST;

typedef struct
{
    uint8 pulse, selected, count, line, limit, offset, velocity, status, medal;
} LICENSE_MENU;

typedef struct
{
    uint16 choice, choice_ticks, message_style, message_ticks, difference_ticks, peak_speed;
    uint32 finish_times[2], split_times[5], total_time, lap_times[100];
    uint8 replay_blink, lap_count, lap_improved, split_improved;
    uint32 best_lap, best_split;
} RACE_TIMING;

typedef struct
{
    sint32 lap;
    uint32 count, displayed;
    uint32 times[ROSTER_CAPACITY];
    sint32 ranks[ROSTER_CAPACITY];
} CHECKPOINT_RESULTS;

typedef struct
{
    uint32 frames, remaining, duration;
    uint16 stopped, cursor, length;
    uint8 header, flags, buttons, steering, pedals;
    uint8 data[8193];
} REPLAY_INPUT;

typedef struct
{
    uint32 total, laps[100];
} REPLAY_TIMES;

typedef struct
{
    uint16 car_id;
    uint8 model_variant, body, variant, transmission;
} DRIVER_CHOICE;

typedef union
{
    DRIVER_CHOICE arcade[2];
    CAR_SETUP garage[2];
} DRIVER_CHOICES;

typedef struct
{
    uint8 primary, secondary, options[6], assist;
} REPLAY_ASSISTS;

typedef struct
{
    uint8 initialized, digital[9], twist[9], steering[3], twist_throttle[2], twist_brake[2];
    uint8 analog[9], analog_throttle[2], analog_brake[2], preset, saved_buttons;
} RACE_CONTROLS;

typedef struct
{
    uint8 medals[8][4];
    uint16 camera_scale;
    uint8 display[2], hide_minimap, camera, camera_toggle, view[4];
    uint8 speed_unit, hud, overlay, course_effect, music, reverb, audio[2], arcade_laps;
    REPLAY_ASSISTS arcade;
    uint8 arcade_extra, versus_laps, versus_extra;
    REPLAY_ASSISTS simulation;
    uint8 simulation_extra;
    RACE_CONTROLS controls[2];
    uint8 reserved[16];
} RACE_OPTIONS;

typedef struct
{
    uint32 elapsed, balance, sessions;
    uint8 reserved[12];
    sint16 selected;
    uint16 count;
    uint32 metadata[100];
    CAR_SETUP cars[100];
    uint8 inventory[1064], medals[3][8];
} CAREER;

typedef struct
{
    uint16 course, selections[OPPONENT_COUNT], car_id[2];
    CAR_SETUP setup[2];
    uint8 event, race;
    DRIVER_CHOICES choices;
    REPLAY_ASSISTS assists;
    uint8 frame_interval, exec_mode, run_mode, variant, race_number, grid_position, section, car_count, laps;
    uint8 reserved[4];
} REPLAY_CONFIG;

typedef struct
{
    REPLAY_TIMES times;
    REPLAY_CONFIG config;
    REPLAY_INPUT input;
} RACE_REPLAY;

typedef struct
{
    uint8 exec_mode, run_mode, variant, reserved, event, race;
    DRIVER_CHOICES choices;
} RACE_LAUNCH;

typedef struct
{
    uint8 index, count, tracks[14];
} PLAYLIST;

typedef struct
{
    CAREER career;
    PROFILE_RESULTS results;
    RACE_OPTIONS options;
    uint32 checksum;
} PROFILE_FILE;

typedef struct
{
    uint32 magic;
    uint8 header[56], initialized, language, flags[2];
    PROFILE_FILE profile;
    uint32 menu_flags;
    uint16 menu_selection;
    uint8 metadata[6];
    RACE_LAUNCH launch;
    uint8 launch_extra[6];
    PLAYLIST playlists[2];
    RACE_REPLAY records[2];
    char driver_name[12];
    uint8 name_extra[4];
    uint32 checksum;
    uint8 padding[36];
} GAME_STATUS;

extern GAME_STATUS race_status, boot_status, menu_status;

typedef struct
{
    PROFILE_FILE profile;
    const CAR_SETUP *selected;

    struct
    {
        sint16 delay, selection, mode;
        MENU_BOX buttons[2];
        sint32 parts;
        uint32 price;
        char display_name[64];
    } dialog;

    MENU_PULSE pulse;
    sint16 scroll;
    uint16 phase;
    uint8 active;
} TRADE_MENU;

extern TRADE_MENU trade_menu;

typedef struct
{
    uint32 category, index;
} MENU_PART;

typedef struct
{
    uint16 peak_power, power_rpm, peak_torque, torque_rpm, count;
    uint16 rpm[16], power[16], torque[16];
} ENGINE_SUMMARY;

typedef struct
{
    uint16 count, cutoff, idle;
    sint8 extrapolate_low, extrapolate_high;
    uint32 speed[16], torque[16], limiter;
    sint16 center[2], amplitude[2], boost;
    sint32 width[2], coefficient[2];
} MENU_ENGINE;

typedef struct
{
    uint8 drive, count, rear;
    uint32 split, ratio[8], wheel_ratio[8], inertia[8], loss;
    uint16 low, high, up[6], down[6], limit, maximum;
    sint16 radius[2], inverse[2], diameter[2], friction[2], resistance[2];
} MENU_TRANSMISSION;

typedef struct
{
    CAR_SPECIFICATION base;
    uint16 reserved;
    uint32 price, title, subtitle, flags;
    uint16 length, displacement, power, power_rpm, torque, torque_rpm;
    uint8 group, availability, variant, induction, layout, cylinders, suspension[2];
} MENU_MODEL;

_Static_assert(sizeof(MENU_MODEL) == 424, "menu model layout");
MENU_MODEL menu_model_read(uint32 index);
const char *menu_label(const PART_SECTION *section, uint32 key);
void menu_model_title(char *destination, uint32 capacity, const MENU_MODEL *model, uint32 omit_dash);

typedef struct
{
    MENU_RECT position, bounds;
    uint32 blink, tint, control;
    sint32 loaded;
    sint16 category, detail_category, pitch, selection;
    uint16 yaw, distance;
    uint32 sale_page;
    sint16 sale_make;
    uint8 selling, alternate_color;
    uint8 active, source, shade, ready, detail_mode, show_parts;
    const char *colors[16];
    MENU_PULSE pulse;
    char sale_title[64], part_title[128];

    struct
    {
        const char *text;
        uint32 active;
        uint16 target, category;
        sint8 style, kind, compare;
    } confirmation;

    uint16 championship, more_category;
    sint8 more_mode;
    char more_pages[3][16];
    CAR_SETUP setup;
    CAR_SPECIFICATION model, current, proposed;
    ENGINE_SUMMARY model_stats, current_stats, proposed_stats;
    MENU_PART part;
    MENU_ITEM item;
    uint8 has_part, owned, unavailable, blocked, wrong_make, rotating;
    const CAR_SETUP *detail;
    const CAR_GEOMETRY *geometry;
    uint16 pages[16], cluts[16];
} MENU_PREVIEW;

extern MENU_PREVIEW menu_preview;

typedef struct
{
    char engine_balance[29];
    char controller[24];
    char displacement_increase[34];
    char polish[29];
    char checking_card[28];
    char day[11];
    char pole[5];
    char first[5];
    char second[5];
    char third[5];
    char fourth[5];
    char fifth[5];
    char sixth[5];
    char championship[28];
    char courses[17];
    char pole_bonus[22];
    char champion_bonus[22];
    char race_bonus[20];
    char brakes[8];
    char tuning[15];
    char clutch[10];
    char transmission[13];
    char flywheel[15];
    char turbines[15];
    char suspension[18];
    char stabilizers[17];
    char front[10];
    char rear[11];
    char tires[11];
    char length[10];
    char width[10];
    char height[8];
    char front_track[15];
    char rear_track[17];
    char wheelbase[12];
    char mass[12];
    char power[10];
    char torque[14];
    char front_suspension[17];
    char rear_suspension[17];
    char front_tire[14];
    char rear_tire[14];
    char displacement[13];
    char engine[14];
    char aspiration[13];
    char fr[6];
    char ff[6];
    char four_wd[4];
    char mr[11];
    char rr[16];
    char price[8];
    char drivetrain[11];
    char card_one[21];
    char card_two[21];
    char complete[22];
    char incomplete[23];
    char select_gear[21];
    char selected[22];
    char wait[19];
    char select_course[28];
    char checking[30];
    char missing_card[35];
    char access_failure[37];
    char unformatted[34];
    char loading[31];
    char missing_data[28];
    char load_failure[41];
    char corrupt[28];
    char retry[38];
    char empty_garage[41];
    char yes[4];
    char exit[8];
    char start[9];
    char automatic[13];
    char manual[9];
    char none[11];
    char strut[19];
    char twist_beam[23];
    char wishbone[22];
    char multilink[17];
    char parallel_strut[24];
    char multilink_beam[23];
    char macpherson[20];
    char trailing_arm[22];
    char torque_arm[18];
    char normal[8];
    char turbo[6];
    char mechanical[25];
    char v6[3];
    char v8[3];
    char v10[4];
    char l4[3];
    char l6[3];
    char rotary_engine[9];
    char boxer4[7];
    char boxer6[7];
    char sohc[5];
    char dohc[5];
    char ohv[4];
    char rotary[17];
    char racing[13];
    char street_flywheel[26];
    char semi_flywheel[34];
    char racing_flywheel[42];
    char single[8];
    char twin[8];
    char triple[10];
    char shaft[16];
    char carbon[12];
    char muffler[20];
    char sports[10];
    char semi_racing[13];
    char race[13];
    char intercooler[20];
    char sport_intercooler[25];
    char high_capacity[30];
    char rom[18];
    char front_bar[20];
    char rear_bar[20];
    char soft[8];
    char medium[7];
    char hard[5];
    char na_tuning[15];
    char stage_one[8];
    char stage_two[9];
    char stage_three[10];
    char spec_one[10];
    char spec_two[10];
    char spec_three[10];
    char spec_four[10];
    char reduction_one[27];
    char reduction_two[27];
    char reduction_three[27];
    char gear[15];
    char close_ratio[12];
    char super_close[18];
    char race_support[15];
    char race_modify[26];
    char suspension_type[18];
    char semi_ss[18];
    char semi_hs[18];
    char semi_sh[18];
    char semi_hh[18];
    char race_ss[16];
    char race_hs[16];
    char race_sh[16];
    char race_hh[16];
    char purchased[11];
    char unknown[13];
    char hp[3];
} SHOP_MESSAGES;

_Static_assert(sizeof(SHOP_MESSAGES) == 2393, "shop messages");
extern SHOP_MESSAGES shop;
void boot_options_initialize(GAME_STATUS *status);

typedef struct
{
    uint32 offset, compressed_size, size;
} ARCHIVE_SECTION;

typedef struct
{
    uint8 *texture, *model;
    uint32 texture_bytes, model_bytes;
    uint8 loaded;
} ARCADE_CAR_PAIR;

typedef struct
{
    uint8 logo, flags, ratings[3];
    sint16 section, power;
} ARCADE_CAR_INFO;

extern const ARCADE_CAR_INFO arcade_catalog[10][4];

typedef struct
{
    uint8 ticks, values[3];
} ARCADE_RATING;

typedef struct
{
    ARCADE_RATING ratings[4];
    uint8 logo_slot;
    ARCADE_CAR_PAIR pairs[4];
    uint16 rotation;
    uint8 category, car, model_variant, transmission, color;
    uint8 previous_car, model_ready, unpack_stage, load_stage;
    uint8 variant_cursor, variant_count, phase;
} ARCADE_PLAYER;

typedef struct
{
    ARCADE_PLAYER players[2];
    uint8 autoload_complete, language;
    ARCHIVE_TABLE archive, directory;
    ARCADE_PAGE *next_page;
    uint32 preview_phase, preview_slot, preview_frames, video_sector, intro_frames;
    uint8 preview_active, preview_ready, preview_delay, preview_warmup, sequence_active;
    uint8 variant_counts[10][4], alternate_logos;
    uint8 command, mode, level, track, previous_mode, save_profile;
    uint8 transition_ticks, timed_transition, resource_active, mode_resource;
    uint8 read_state, pair, part, busy, owner;
} ARCADE_SELECTION;

extern ARCADE_SELECTION arcade_selection;

typedef struct
{
    uint32 blink, selection, remaining, finished;
    uint32 (*pixels)[336 * 40 / 2];
} TITLE_MENU;

extern TITLE_MENU title_menu;
extern const PSX_RECT title_regions[4];
extern const uint8 arcade_category_base[10], arcade_category_count[10];
extern GAME_STATUS arcade_status;

typedef struct
{
    uint32 uv_clut, uv_page, uv_bottom;
    uint32 x, y, z;
    uint16 radius, growth, decay, lifetime;
} WHEEL_EFFECT;

typedef struct CAR_VISIBILITY
{
    MODEL_POSE pose, shadow;
    struct CAR_VISIBILITY *next;
    uint32 distance, gain, delta[3], velocity[3];
    uint16 contact, assist;
} CAR_VISIBILITY;

typedef struct
{
    uint32 rotation[5], speed;
    sint16 direction[3];
} RACE_LISTENER;

typedef struct
{
    const uint8 *cursor;
    uint32 remaining;
} COURSE_READER;

typedef struct
{
    sint16 pitch, yaw, roll, variant, scale[3], radius;
    uint32 position[3];
} COURSE_OBJECT;

typedef struct
{
    uint32 count;
    const COURSE_OBJECT *objects;
} COURSE_OBJECT_LIST;

typedef struct
{
    union
    {
        uint32 xz;

        struct
        {
            sint16 x, z;
        };
    };

    union
    {
        uint32 height;

        struct
        {
            sint16 y, attribute;
        };
    };
} COURSE_VERTEX;

typedef struct
{
    uint32 vertex_count;
    const COURSE_VERTEX *vertices;
    uint16 counts[10];
    const uint32 *primitives[10];
} COURSE_MESH;

typedef struct
{
    uint32 corners[4][2], bottom, top;
} COURSE_BOUNDS;

typedef struct
{
    uint16 previous, next;
    uint32 links[2], flags, progress;
    sint16 start_scale, end_scale;
    uint32 origin[3];
    sint16 normal[3], orientation;
    sint32 radius;
    uint32 center[3], parameters[2];
    COURSE_BOUNDS bounds[2];
} SEGMENT_HEADER;

typedef struct
{
    sint16 x, z;
    uint16 shift_x, shift_z, counts[16];
} COLLISION_GRID;

typedef struct
{
    SEGMENT_HEADER header;
    COURSE_MESH meshes[2];
    uint32 edge_count;
    const uint32 *edges;
    COLLISION_GRID grid;
    const uint32 *cells[16];
    uint16 visible_count;
    const uint16 *visible;
} COURSE_SEGMENT;

typedef struct
{
    COURSE_MESH mesh;
    sint16 bounds[8], exponent, parameter;
    uint32 sprite_count;
    const uint32 *sprites;
} COURSE_MODEL;

typedef struct
{
    uint16 count, flags;
    uint32 distance[4];

    union
    {
        uint32 indices[4];
        const COURSE_MODEL *models[4];
    };
} COURSE_GROUP;

typedef struct
{
    uint32 duration, position[3];
} CAMERA_POINT;

typedef struct
{
    uint32 duration, position[3], scale, coefficients[3][3];
} CAMERA_SPLINE;

typedef struct
{
    uint16 kind, count;

    union
    {
        const CAMERA_POINT *points;
        const CAMERA_SPLINE *splines;
    };
} CAMERA_PATH;

void vector_path_sample(const CAMERA_PATH *path, uint32 output[3]);

typedef struct
{
    uint16 kind, first_lap, last_lap, segment;
    uint32 begin, end;
} CAMERA_RANGE;

typedef struct
{
    CAMERA_RANGE range;

    union
    {
        struct
        {
            uint16 first, second, factor;
            CAMERA_PATH path;
        } tracking;

        struct
        {
            uint32 projection, position[3];
            sint16 angles[3], padding;
        } fixed;

        struct
        {
            uint16 preset, projection;
        } relative;
    };
} CAMERA_INTERVAL;

typedef struct
{
    uint32 kind, x, z, height, parameter, progress, radius, pitch, roll, angle;
} ROUTE_POINT;

typedef struct
{
    uint32 count;
    ROUTE_POINT points[84];
} AI_ROUTE;

const AI_ROUTE *course_route(uint32 mode);

typedef struct
{
    uint8 *data;
    uint32 checkpoint_count, checkpoints[8], start[3], grid[16][3];
    sint16 start_angle;
    COURSE_OBJECT_LIST objects[33];
    uint32 length;
    uint16 segment_count, attribute_count;
    COURSE_SEGMENT segments[219];
    const uint32 *attributes;
    uint32 group_count, model_count;
    COURSE_GROUP groups[71];
    COURSE_MODEL models[95];
    uint16 interval_count, lap_count;
    CAMERA_INTERVAL intervals[116];
    AI_ROUTE routes[7];
} COURSE_TRACK;

extern COURSE_TRACK course_track;
void course_vertex_load(uint32 reg, const COURSE_VERTEX *vertex);
void course_objects_draw(const COURSE_OBJECT_LIST *objects);
void course_scenery_draw(uint32 mask);
const void *course_take(COURSE_READER *reader, uint32 count, uint32 stride);
void course_release(void);
void course_mesh_relocate(COURSE_READER *reader, COURSE_MESH *mesh);
void course_sprites_read(COURSE_READER *reader, COURSE_MODEL *model);

typedef struct
{
    RACE_LISTENER listener;
    SCENE_VIEW pose;
    RACE_VEHICLE *car;
    sint16 segment, mode, hide_hud;
    sint8 sequence, cockpit, rear, preset;
    sint16 preference, follow, projection, orbit_yaw, orbit_pitch;
    uint32 orbit_offset, orbit_projection;
} RACE_CAMERA;

typedef struct RACE_STANDING
{
    struct RACE_STANDING *next_time, *next_points;
    uint32 time, model;
    uint16 place, points, player;
} RACE_STANDING;

typedef struct
{
    uint32 label, tick, outer, inner;
} TACHOMETER_MARK;

typedef struct
{
    sint16 maximum, count, redline;
    TACHOMETER_MARK marks[103];
} TACHOMETER;

typedef struct
{
    const CAR_GEOMETRY *models[ROSTER_CAPACITY];
    RACE_VEHICLE vehicles[ROSTER_CAPACITY];
    RACE_STANDING standings[ROSTER_CAPACITY];
    TACHOMETER tachometers[ROSTER_CAPACITY];
    RACE_STANDING *time_leader, *points_leader;
    uint16 ghost_frame;
    uint32 wheel_effect_mask[4];
    WHEEL_EFFECT wheel_effects[4][32];
    REPLAY_INPUT *recorders[ROSTER_CAPACITY];
    GEAR_INPUT gears[ROSTER_CAPACITY];
    RACE_PLAYER players[2];
    LICENSE_MENU license;
    RACE_TIMING timing;
    ROTATION reference;
    RACE_CAMERA cameras[2], *view_camera;
    const CAMERA_INTERVAL *camera_interval;
    uint32 camera_phase;
    CAR_VISIBILITY visibility[ROSTER_CAPACITY], *nearest;
    CHECKPOINT_RESULTS checkpoints[8];
    uint32 replay;
    uint32 frame_interval;
    uint32 result_snapshot;
    uint32 tick_seconds_q16;
    uint32 tick_rate;
    uint32 elapsed_ticks;
    uint16 countdown_ticks;
    uint16 laps;
    uint16 phase;
    uint16 result_timer;
    uint32 physics_step;
    uint16 countdown_seconds;
    uint8 solo_trial, single_course;
    uint8 stream_parameter;
    uint8 result_column;
    uint8 split_screen;
    uint8 first_pad;
    uint8 points_rank;
    uint8 results_panel;
    uint8 course;
    uint8 event_index;
    uint8 music_track;
    uint8 action;
    uint8 stream_entry;
    uint8 assist;
    uint8 demo_overlay;
    uint8 second_pad;
    uint8 record_enabled;
    uint8 paused;
    uint8 stream_pending;
    uint8 mode_four;
} RACE_SESSION;

typedef struct
{
    uint32 speed, pair_gain, pair_start, pair_limit;
    uint32 reduction, slow_start, slow_limit;
    uint32 gain, boost_start, boost_limit, adjusted_speed;
} RACE_BALANCE;

typedef struct
{
    uint32 maximum, peak_grip, threshold, minimum, loss, transition, transition_grip;
} TIRE_WEAR;

typedef struct
{
    uint16 mode, state;
    uint32 target, limit, time;
    uint32 origin[3];
    sint16 longitudinal[3], lateral[3];
} RACE_OBJECTIVE;

typedef struct
{
    uint32 x, z;
    uint8 valid;
} COLLISION_POINT;

typedef struct
{
    COLLISION_POINT corners[2][4];
    sint16 fraction;
    sint8 corner, side;
} CAR_CONTACT;

typedef struct
{
    CAR_CONTACT pairs[ROSTER_CAPACITY][OPPONENT_COUNT];
    uint32 bank;
} COLLISION_CACHE;

typedef struct
{
    uint32 speed, drive, brake, drive_force, brake_force;
    uint8 slip_source, direction;
    uint16 slip, grip;
} AXLE_FORCES;

typedef struct
{
    AXLE_FORCES axles[2];
    uint32 engine_speed, target_speed;
    uint16 sine, cosine;
    uint32 inverse_mass, reference, previous_speed, resistance;
} VEHICLE_FORCES;

extern COLLISION_CACHE collision_cache;

typedef struct
{
    uint8 braking, speed, offset, steering, throttle_cut, brake_gain;
    uint8 speed_range, near_distance, far_distance;
} AI_PERCENTAGES;

typedef struct
{
    uint8 duration[6];
    uint8 throttle_assist, brake_assist, response;
} DRIVER_SETTINGS;

typedef struct
{
    uint8 pair_gain, pair_start, pair_limit;
    uint8 record_laps, report_laps, split_times, primary;
    AI_PERCENTAGES ai[4];
    DRIVER_SETTINGS drivers[2];
} RACE_SETTINGS;

typedef struct
{
    uint8 maximum, grip, threshold, minimum, loss, transition, transition_grip;
} WEAR_PRESET;

typedef struct
{
    uint8 front[4], rear[4], speed[4], braking[4];
    uint8 speed_percent, additive, mode;
    uint8 reduction, slow_start, slow_limit, gain, boost_start, boost_limit;
    WEAR_PRESET wear;
} RACE_PRESET;

typedef struct
{
    sint16 braking, speed;
    uint32 offset;
    sint16 steering, throttle_cut, brake_gain, speed_scale;
    uint32 near_distance, far_distance;
} DRIVING_PROFILE;

typedef struct
{
    sint16 roughness, grip;
    sint32 rolling_drag;
} SURFACE_RESPONSE;

extern const uint8 course_primitive_strides[8];

typedef struct
{
    RACE_SETTINGS settings, saved;
    uint32 aero_scale, aero_blend;
    SURFACE_RESPONSE surfaces[8];
    uint32 throttle_base, throttle_gain, brake_limit[2];
    CURVE32 rolling;
    uint32 steering_gain, steering_damping, steering_return;
    RACE_PRESET preset;
    DRIVING_PROFILE profiles[4];
    uint16 step[2][6];
} RACE_TUNING;

extern RACE_TUNING race_tuning;
uint16 battle_laps(uint32 selection);

typedef struct
{
    uint32 (*run)(void);
    uint32 (*with_category)(sint32);
} PART_ACTION;

typedef struct
{
    const char *label;
    sint16 minimum, maximum, value, bias;
    sint8 decimals;
    uint8 suffix;
} PIT_FIELD;

typedef struct
{
    PIT_FIELD *fields;
    sint8 count, selected, visible, previous, phase, timer;
} PIT_SELECTOR;

typedef struct
{
    const char *title;
    uint8 flags;
    sint8 precision, suffix, count;
    sint16 values[8];
    const char *labels[8], *text;
} PIT_ROW;

typedef struct
{
    const char *title, *front, *rear;
    sint8 count, selected;
    uint8 color[3];
    PIT_ROW rows[6];
} PIT_DROPDOWN;

typedef struct
{
    sint8 active, inactive;
    uint8 width;
} PIT_ICON;

typedef struct
{
    sint8 count, spacing, selected, previous, motion, timer;
    PIT_ICON icons[4];
    PIT_DROPDOWN groups[4];
} PIT_CATEGORIES;

PIT_DROPDOWN *parts_dropdown(uint32 category);

typedef struct
{
    uint8 palette, page, u, v;
    uint32 dimensions, uv;
} PIT_SPRITE;

typedef struct
{
    uint32 count;
    uint16 start_rpm[7], end_rpm[7], start_speed[7], end_speed[7];
} GEAR_SUMMARY;

typedef struct
{
    sint32 rpm;
    uint16 power, torque;
} PIT_PEAKS;

typedef struct
{
    PIT_PEAKS peaks;
    ENGINE_SUMMARY current, previews[5];
    PIT_SPRITE symbols[17], digits[11], categories[10], diagrams[30];
    PIT_CATEGORIES adjust, equip;
    PIT_SELECTOR selector;
    PIT_FIELD spring[2];
    PIT_FIELD height[2];
    PIT_FIELD damper[2];
    PIT_FIELD camber[2];
    PIT_FIELD stabilizer[2];
    PIT_FIELD brake[2];
    PIT_FIELD boost[1];
    PIT_FIELD gear[8];
    PIT_FIELD downforce[2];
    uint16 category;
    uint8 phase, result, option_mode, masks[4], rebuild_player;
    uint8 selected_option, part_type, item_count;
    uint16 items[9];
    sint16 pending, preview_count;
    uint8 preview_enabled[5];
    const char *adjustment_help;
    const char *const *part_names;
    uint8 part_count;
} PARTS_MENU;

extern PARTS_MENU parts_menu;
void parts_menu_reset(void);

typedef struct
{
    char entries[18];
    char grid[20];
    char qualify[29];
    char race[23];
    char settings[14];
    char adjust[17];
    char change[21];
    char springs[36];
    char height[30];
    char damper[28];
    char camber[25];
    char stabilizer[28];
    char brakes[20];
    char gears[25];
    char turbo[30];
    char downforce[39];
    char tires[24];
    char brake_parts[27];
    char suspension[29];
    char computer[20];
    char turbine[22];
    char tuning[30];
    char gear_type[30];
    char flywheel[31];
    char clutch[25];
    char drive_shaft[31];
    char muffler[33];
    char intercooler[32];
    char delete_setup[23];
    char save_setup[24];
    char load_setup[22];
    char exit_settings[23];
    char defaults[23];
    char settings_action[14];
    char change_action[19];
    char adjust_action[26];
    char test_run[17];
    char qualify_action[16];
    char race_action[8];
    char save_action[33];
    char load_action[32];
    char end_qualify[27];
    char end_race[20];
    char check_entries[26];
    char check_grid[31];
    char equipped[31];
    char current_settings[39];
    char current_springs[25];
    char current_height[21];
    char current_damper[23];
    char current_stabilizer[25];
    char current_camber[21];
    char current_balance[28];
    char current_turbo[30];
    char current_gears[29];
    char current_aero[36];
    char current_tires[20];
    char current_brakes[19];
    char current_pads[19];
    char current_suspension[25];
    char current_bars[28];
    char current_computer[21];
    char current_turbine[23];
    char current_tuning[33];
    char current_transmission[24];
    char current_flywheel[26];
    char current_clutch[20];
    char current_shaft[27];
    char current_muffler[36];
    char current_intercooler[27];
    char adjust_springs[44];
    char adjust_height[37];
    char adjust_damper[43];
    char adjust_camber[31];
    char adjust_stabilizer[46];
    char adjust_brakes[42];
    char adjust_turbo[37];
    char adjust_gears[32];
    char adjust_downforce[36];
    char semi_tires[35];
    char racing_tires[23];
    char carbon_pads[35];
    char brake_balance[46];
    char street[21];
    char circuit[23];
    char customizable[36];
    char rolling[29];
    char sports_computer[29];
    char light_turbo[22];
    char racing_turbo[41];
    char drag_turbo[36];
    char speed_turbo[47];
    char sports_tuning[43];
    char light_tuning[36];
    char heavy_tuning[40];
    char close_ratio[34];
    char super_close[40];
    char custom_ratio[32];
    char response[33];
    char power_clutch[20];
    char twin_clutch[34];
    char triple_clutch[36];
    char carbon_shaft[33];
    char sports_muffler[26];
    char competition_muffler[29];
    char racing_muffler[36];
    char high_capacity[34];
} PIT_MESSAGES;

extern PIT_MESSAGES pit_strings;

typedef struct
{
    const char *title, *description, *current;
    PIT_FIELD *fields;
    uint8 mode, count;
    PART_ACTION initialize, apply;
} PIT_ADJUSTMENT;

const PIT_ADJUSTMENT *pit_adjustment(sint32 category, sint32 selection);

typedef struct
{
    const REPLAY_DIRECTORY *directory;
    uint8 kinds[66];
    uint16 required_blocks, name_index, delay;
    uint8 blocks, max_blocks, name_ready, caption_mode;
    uint8 red_border, entry_selection, animation, delay_started;
} REPLAY_MENU;

typedef struct
{
    RACE_PAGE *target;
    uint8 phase, release_asset, highlight, mode;
} MACHINE_REQUEST;

typedef struct
{
    RACE_PAGE *effect_page;
    MACHINE_REQUEST license_request, reward_request, result_request;
    MACHINE_REQUEST *machine_request;
    uint8 effect_ticks, effect_wait, asset_active, record_transition;
} MENU_EFFECTS;

extern REPLAY_MENU replay_menu, arcade_replays;
extern REPLAY_FILE replay_card;
uint32 replay_selector_bind(REPLAY_MENU *menu, const REPLAY_DIRECTORY *directory, uint32 bytes, sint32 mode, uint32 exec_mode, uint32 course, uint32 run_mode, VERTICAL_MENU *selector);
uint32 font_render(const FONT_STATE *state, uint8 **cursor, uint8 *link, uint32 x, uint32 y, const char *text, uint32 spacing, uint32 extra);
extern MENU_EFFECTS menu_effects;
void machine_request_bind(MACHINE_REQUEST *request, uint8 release_asset, RACE_PAGE *target, uint8 style, uint8 mode);

typedef struct
{
    uint8 count, items[7];
} RACE_ACTIONS;

typedef struct
{
    const RACE_ACTIONS *actions;
    const DRIVER_TIME *ranking;
    const DRIVER_TIME (*trials)[2];
    VERTICAL_MENU *selector;
    uint16 angle;
    uint8 enabled, result, indicator, roster_indicator, has_next, style, course;
} RACE_MENU;

typedef struct
{
    const char *title;
    const DRIVER_TIME (*results)[8];
    uint16 result_phase, award_phase, flash;
    uint8 medal, rank, group, test, result, award, flags, selected, unlocked, count, toggle, texture_loaded;
} LICENSE_PANEL;

extern RACE_MENU race_menu;
extern LICENSE_PANEL license_panel;
extern const RACE_ACTIONS single_actions;
extern const RACE_ACTIONS practice_actions;
extern const RACE_ACTIONS time_trial_actions;
extern const RACE_ACTIONS duel_actions;
extern const RACE_ACTIONS event_actions;
extern const RACE_ACTIONS alternate_actions;
extern const RACE_ACTIONS final_actions;
extern const RACE_ACTIONS next_actions;

typedef struct
{
    const char *title;
    VERTICAL_ROW rows[9];
    const char *captions[9], *label;
    uint8 mode, count, category;
} PART_OPTION;

typedef struct
{
    uint8 count;
    PART_OPTION options[6];
} PART_GROUP;

extern const PART_GROUP part_groups[4];
void race_tuning_reset(void);
const DRIVING_PROFILE *race_driving_profile(uint8 transmission);

extern RACE_BALANCE race_balance;
extern TIRE_WEAR tire_wear;
extern RACE_OBJECTIVE race_objective;
void race_balance_reset(void);

extern RACE_SESSION race_session;

extern RACE_ROSTER race_roster;
void roster_reset(void);
void roster_save_selections(void);

const char *environment_value_get(const char *name);
const char *environment_field_get(const char *name, sint32 index, char *destination, uint32 capacity);
sint32 race_path_separator(sint8 character);
uint32 environment_reset(void);
#define runtime_empty runtime_noop

void text_flags_set(uint8 flags);
uint32 race_text_color_set(uint32 rgb);
const COURSE_LIGHTING *course_entry(uint32 index);
const char *race_course_name_get(uint32 index);
uint32 matrix_bind_packed_negation(const ROTATION *matrix);
uint32 lighting_bind(void);
uint32 model_position(sint32 x, sint32 y, sint32 z);
sint32 resource_pair_value(uint32 key, const MODEL_COLORS *pairs);
sint32 race_car_count_get(void);
void course_car_filter(uint32 enabled);
sint32 race_loading_screen(void);
sint32 race_loading_tick(void);
sint32 race_loading_done(void);
sint32 race_loading_draw(void);
sint32 race_pad_axes_reset(RACE_PAD *state);
sint32 race_pad_reset(RACE_PAD *state);

typedef struct FORMAT_ARGUMENTS
{
    const uint32 *words;
    const char *unit;
    uint32 count;
    uint32 index;
} FORMAT_ARGUMENTS;

sint32 race_format_engine(sint32 (*emit)(sint8), const char *format, FORMAT_ARGUMENTS *arguments);

sint32 frame_defaults(RACE_CONTROLS *controls);
uint32 packet_draw_area_set(uint8 *ordering_link, uint32 offset, uint32 top_left, uint32 bottom_right);
uint8 *packet_rectangle_draw(uint8 *ordering_link, const sint16 *corners4, uint32 color);
uint8 *packet_page_set(uint8 *ordering_link, uint16 page);
uint32 packet_outline_draw(uint8 *ordering_link, const sint16 *corners4, uint32 color);
uint32 packet_sprite_draw(uint8 *ordering_link, uint32 xy, uint32 uv_clut, uint32 wh, uint32 color);
uint32 menu_table_sprite_draw(uint8 *ordering, uint32 x, uint32 y, uint32 index, uint32 color);
uint32 race_packet_buffer_select(uint32 index);
void packet_buffers(uint32 *storage, uint32 bytes);
sint32 race_background_draw(uint8 enabled, uint8 red, uint8 green, uint8 blue);

uint32 race_frame_reset(uint32 font);
void frame_enabled(uint32 enabled);
sint32 race_display_mode_init(uint32 flags);
void race_display_mask_set(uint32 enabled);

typedef struct
{
    uint8 *data;
    uint32 size;
} MENU_DATA;

typedef struct
{
    const uint8 *cursor, *end;
} MENU_READER;

typedef struct
{
    uint16 palette_x, palette_y, x, y, width, height;
} MENU_ICON;

typedef struct
{
    char key[5];
    sint16 code, offset;
} MENU_LOGO;

extern const MENU_ICON menu_icons[26];
const MENU_LOGO *menu_logo_lookup(const char *make, uint32 alternate);
const uint8 *menu_tim_block(MENU_READER *reader, PSX_RECT *rect);

typedef struct
{
    const uint8 *entries;
    uint32 count;
} MENU_OFFERS;

typedef struct
{
    const char *pages[1043], *images[1043], *tracks[14];
    ARCHIVE_TABLE raw, documents, sequences, textures;
    uint32 image_offset;
    MENU_OFFERS offers[60][6];
} MENU_RESOURCES;

typedef struct
{
    uint32 texture;
    uint16 countdown;
    uint8 mode, visible;
} MENU_BACKGROUND;

extern MENU_RESOURCES menu_resources;
extern MENU_BACKGROUND menu_background;
ARCHIVE_TABLE menu_directory(const uint8 *data, uint32 available, uint32 size, uint32 count, uint16 flags);
ARCHIVE_TABLE menu_raw_directory(uint32 index, uint32 count, uint16 flags);
uint8 menu_stream_byte(MENU_READER *reader);

typedef struct
{
    uint32 track, camera;
    sint16 models_loaded, palettes_loaded;
    const char *car_path;
    GAME_PROGRAM next_program;
    uint32 car_offset;
    const uint16 *pages, *palettes;
    uint32 page_count, palette_count;
    uint16 depth_cue[4192];
    ENGINE_BANK engine_banks[4];
    sint16 engine_selectors[4];
} RACE_RESOURCES;

extern RACE_RESOURCES race_resources;
void race_resources_reset(void);
ARCHIVE_TABLE archive_open(const char *path, uint8 *buffer, uint32 capacity);
ARCHIVE_SECTION archive_section(const ARCHIVE_TABLE *table, uint32 index);
uint8 *archive_read_section(const char *path, const ARCHIVE_TABLE *table, uint32 index);
uint8 *archive_load(const char *path, const ARCHIVE_TABLE *table, uint32 index, uint8 *destination, uint32 capacity);

void race_instrument_load(SOUND_BANK *bank, uint32 spu_base, uint32 mode);
const char *race_sound_path_get(void);
sint32 cd_file_query(const char *guest_path, uint8 descriptor[24]);
sint32 cd_file_read(uint8 *destination, uint32 capacity, uint32 sector, uint32 bytes);
sint32 cd_file_decode(uint8 *destination, uint32 capacity, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes);

const char *race_car_name_get(uint32 index);
sint32 race_car_record_find(const char *name, uint32 section, uint32 require_alternate);
sint32 car_find(const char *name);
void race_car_config_copy(CAR_SPECIFICATION *spec, const uint8 *record);
void race_car_config_fields(CAR_SPECIFICATION *spec, const uint8 *record, const CONFIG_FIELD *field);
uint32 car_config_build(CAR_SPECIFICATION *spec, const CAR_SETUP *setup);
uint32 random_step(uint32 *state);
uint32 car_resources_bind(const char *path, uint32 preview);

uint32 spu_control_bit(uint32 enabled);
uint32 data_checksum(const uint8 *data, uint32 size);
sint32 replay_payload_import(const REPLAY_FILE *file, uint32 index, uint32 ghost);
sint32 music_track_count_get(void);
const char *music_file(void);
uint8 *race_ordering_end(uint32 index);
void race_ordering_init(uint32 *storage, uint32 words);
void race_ordering_partition(void);
sint32 audio_output_scale(uint32 shift);

sint32 light_pair_transform(const sint16 coefficients[3], const sint16 vector[3]);

uint32 font_load(sint32 font);
uint8 *frame_ordering(uint32 alternate);

sint32 driver_mode_set(RACE_CAMERA *driver, sint32 mode);
const LICENSE_TEST *race_mode_record(void);
uint32 race_record_selection_prepare(void);
uint32 race_mode_vehicle_prepare(void);
RACE_CAMERA *driver_leader(void);
sint32 driver_assist(RACE_VEHICLE *car);
sint32 driver_demo_active(void);
sint32 driver_is_primary(RACE_VEHICLE *car);
void car_configuration_export(void);
sint32 name_group_find(const char *const *const *groups, const char *name);
sint32 race_preset_index(void);
sint32 roster_shift(sint32 position);
void roster_set_player(uint32 index);
sint32 roster_opponents(void);
sint32 model_extent(const CAR_GEOMETRY *model);
void model_marker(const CAR_GEOMETRY *model, CAR_SPECIFICATION *spec);
void race_course_car_filter(void);
uint32 race_saved_flag(void);
sint32 collision_layout(MODEL_POSE *out, const VEHICLE_POSE *source);
void packet_three_tiles(uint8 *link, uint32 tile, uint32 xy);
sint32 vector_dot_fixed(const uint32 vector[3], const sint16 coefficients[3]);
const char *course_resource_name_get(uint32 index);
ARCHIVE_TABLE car_archive_open(uint8 *buffer, uint32 capacity);

uint8 *lz_decode(uint8 *destination, uint32 destination_capacity, const uint8 *source, uint32 source_capacity, sint32 output_bytes);

uint8 *resource_read_retry(const char *path, uint8 *buffer, uint32 capacity, uint32 decoded_bytes);
void font_texture_upload(sint32 page, const uint8 *data);
uint32 frame_tables_bind(uint32 *storage, uint32 count);
uint32 frame_tables_clear(sint32 selection);
uint32 race_ordering_clear(uint32 index);
uint32 ordering_clear(ORDERING_TABLE *table, uint32 index, uint32 owner);
sint32 frame_run(FRAME_SCENE *context);
void menu_frame_context_initialize(FRAME_SCENE *context);
uint32 menu_input_context_initialize(void);
sint32 menu_frame_run(void);
uint32 menu_result_mode4_run(uint32 extra, sint16 index, DRIVER_TIME *first);
uint32 menu_result_mode4_alternate_run(uint32 extra, sint16 index, DRIVER_TIME *first);
void frame_vblank(void);
uint32 race_frame_prepare(uint32 alternate);
void frame_display_begin(void);
void race_frame_swap(uint32 wait_mode);
void race_frame_submit(uint32 alternate);
void race_ordering_submit(uint32 index);
uint32 frame_links_reset(uint32 alternate);

void frame_events_disable(void);
void frame_callback_remove(VBLANK_NODE *node);
FRAME_SCENE *frame_context_get(void);
sint32 race_frame_event_open(uint32 event_class, uint32 specification, uint32 mode, PsxEventCallback callback);
sint32 frame_shutdown(void);
uint8 *cd_file_load(const char *filename, uint8 *destination, uint32 capacity, uint32 requested_bytes, uint32 decoded_bytes);

sint32 course_start_segment(void);
const uint32 *course_start_position(void);
sint32 course_start_angle(void);
const uint32 *course_grid_position(uint32 index);

typedef struct
{
    uint32 position[3];
    uint32 height;
    uint16 segment;
    uint8 material, surface, flags;
} GROUND_QUERY;

typedef struct
{
    GROUND_QUERY wheels[ROSTER_CAPACITY][4];
} WHEEL_CONTACTS;

sint32 course_nearest_segment(const uint32 position[3]);
sint32 course_segment_find(uint32 index, const uint32 position[3]);
sint32 course_progress(uint32 index, const uint32 position[3]);
sint32 race_car_record_find_variant(const char *name, uint32 section);
CAR_SETUP car_selected_record(uint32 index, uint32 section);
uint32 race_driver_selection(uint32 index);
uint32 race_header_update(uint32 session);
sint32 race_pad_contexts_reset(void);
FRAME_SCENE *race_context_get(void);
uint32 race_buffers_bind(void);
uint32 course_depth_table(uint32 course);
uint32 race_scene_nodes_bind(void);
uint32 menu_backdrop_draw(uint8 *ordering_link, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue);
sint32 opponent_configurations(uint32 section);
uint32 car_selection_bind(uint32 index);
uint32 car_saved_selection_load(uint32 index, uint32 saved_index);
uint32 player_configuration_build(void);

sint32 frame_init(uint32 mode);
uint32 frame_events_init(void);
void frame_callback_insert(VBLANK_NODE *node);

void frame_environments_apply(void);
void frame_display_apply(uint32 alternate);
void race_frame_draw_apply(uint32 alternate);
sint32 race_ordering_node_insert(ORDERING_LAYER *node);
sint32 projection_horizontal(SCENE_VIEW *context);
sint32 projection_vertical(SCENE_VIEW *context);
const char *cd_directory_name_get(uint32 entry);
void pad_system_init(void);
void race_stream_callbacks_install(void);
sint32 race_stream_callbacks_restore(void);
sint32 race_stream_pause(void);
sint32 race_stream_filter_apply(void);

typedef struct
{
    uint32 old_x, old_z, new_x, new_z;
    uint32 fraction;
    uint16 sine, cosine;
    uint32 packed_start, packed_end, packed_normal;
} CONTACT_PROBE;

typedef struct
{
    uint32 translation[3], yaw;
} CAR_MOTION;

void collision_probe_segment(CONTACT_PROBE probes[4], const COURSE_SEGMENT *segment);
const CAMERA_INTERVAL *course_interval_find(sint32 lap, sint32 progress);
void collision_probes_update(uint32 segment_index, CONTACT_PROBE probes[4]);
const uint32 *collision_polygon_find(const COURSE_SEGMENT *segment, const uint32 position[3]);
uint32 collision_polygon_height(const COURSE_SEGMENT *segment, const uint32 *polygon, const uint32 position[3]);
uint32 collision_query(GROUND_QUERY *query);
void object_records_relocate(COURSE_READER *reader);
void object_tail_end(COURSE_READER *reader, CAMERA_PATH *path);
void collision_edges_end(COURSE_READER *reader, COURSE_SEGMENT *segment);
void collision_grid_relocate(COURSE_READER *reader, COURSE_SEGMENT *segment);
void collision_values_end(COURSE_READER *reader, COURSE_SEGMENT *segment);
void course_segments_relocate(COURSE_READER *reader);
void distance_groups_relocate(COURSE_READER *reader);
void distance_groups_bind(void);

void race_sound_voice(sint8 *owner, sint32 instrument_index, sint32 volume, sint32 pan, sint32 priority, sint32 pitch_scale);
void race_sound_car(const CAR_VISIBILITY *view, uint32 priority_base);
void race_sound_update(void);
uint32 race_sound_volume_apply(void);

sint32 cd_command_send(uint8 command, uint8 *parameter);

void race_stream_alternate_sync(uint8 status, const uint8 *response);
sint32 race_stream_position_update(const uint8 *position);
sint32 stream_stop_request(void);
sint32 stream_restart_request(void);
sint32 stream_state_active(uint32 state);
sint32 stream_begin(void);
uint32 vector_normalize_xy(sint16 vector[2]);

sint32 race_sound_instrument(const SOUND_SAMPLE *instrument, sint32 volume, sint32 pan, sint32 priority);
sint32 race_sound_instrument_pair(const SOUND_SAMPLE *instrument, uint32 stereo);
sint32 race_sound_effect(sint32 instrument_index, sint32 volume, sint32 pan, sint32 priority);
sint32 race_sound_effect_default(sint32 instrument_index);
void race_sound_channel_reverb(ENGINE_CHANNEL *channel);
void race_sound_car_init(CAR_AUDIO *audio);
void race_sound_car_stop(CAR_AUDIO *audio);
void race_sound_car_channels_prepare(CAR_AUDIO *audio, uint32 engine_index);

uint32 car_collision_positions(RACE_VEHICLE *car);
sint32 collision_height_query(sint32 x, sint32 z, sint32 y, uint32 *segment);
uint32 car_rumble_update(RACE_VEHICLE *car);
void course_clipped_draw(const COURSE_SEGMENT *segment, uint32 mode);
uint32 course_segment_transform(const COURSE_SEGMENT *segment);
void course_segment_draw(const COURSE_SEGMENT *segment, uint32 mode);
uint32 model_bounds_classify(const MODEL_VECTOR points[8]);
uint32 model_box_classify(MODEL_VECTOR lower, MODEL_VECTOR upper);
void model_billboards_draw(const uint32 *records, uint32 count);
uint32 course_scene_draw(uint8 *ordering_base, uint32 mode);

sint32 vector_normalize_xyz(sint16 vector[3]);

sint32 stream_entry_find(uint32 index);
sint32 stream_entry_prepare(uint32 entry, uint32 parameter);
sint32 stream_begin_if_loaded(void);
uint32 stream_playlist_next(PLAYLIST *playlist);
sint32 stream_mode_set(uint8 mode);
sint32 stream_stop_wait(uint32 wait);
sint32 stream_stop_async(void);
sint32 race_stream_pause_state(void);
sint32 stream_pause_if_loaded(void);

typedef struct
{
    const uint32 *data;
    uint32 packed, decoded;
} PACKED_TEXTURE;

extern const PACKED_TEXTURE race_icons, race_hud, race_overlay;
extern const uint32 license_texture[72];
uint8 *texture_decode(uint8 *destination, uint32 capacity, const PACKED_TEXTURE *texture);
uint32 tim_block_upload(const uint8 *block, uint32 capacity, sint32 xy, sint32 wh);
uint32 tim_upload(const uint8 *image, uint32 capacity, sint32 first_xy, sint32 first_wh, sint32 second_xy, sint32 second_wh, uint32 reverse_order);
uint32 race_hud_textures_load(void);
void race_overlay_textures_load(void);
uint8 *race_hud_tim_block(uint8 *image, uint32 capacity, sint32 xy);
uint32 race_icons_load(void);

typedef struct
{
    char name[17];
    uint16 clut, page;
    sint16 x, y;
} TEXTURE_ENTRY;

typedef struct
{
    TEXTURE_ENTRY *entries;
    uint32 count;
} TEXTURE_SET;

typedef struct
{
    uint8 *data;
    uint32 size;
} TEXTURE_IMAGE;

uint32 texture_workspace_size(uint32 count);
uint32 race_resources_load(void);
void race_message_flags_reset(void);
uint32 race_message_tables_prepare(void);
uint32 race_configuration_snapshot(void);
uint32 race_driver_mode_finalize(void);
uint32 race_view_initialize(RACE_CAMERA *view, RACE_VEHICLE *car);

uint32 texture_palette_load(TEXTURE_ENTRY *entry, TEXTURE_IMAGE image, uint32 offset, uint32 flags);
void texture_pixels_load(TEXTURE_ENTRY *entry, TEXTURE_IMAGE image, uint32 offset, uint32 flags);
uint16 texture_clut(const TEXTURE_ENTRY *entry);
uint16 race_texture_page(const TEXTURE_ENTRY *entry);
sint32 race_texture_x(const TEXTURE_ENTRY *entry);
sint32 race_texture_y(const TEXTURE_ENTRY *entry);
uint8 *camera_flat_texture_ids(const TEXTURE_ENTRY *const *ids, uint32 ids_count, uint8 *packets, sint32 count, uint32 vertices);
uint8 *camera_gouraud_texture_ids(const TEXTURE_ENTRY *const *ids, uint32 ids_count, uint8 *packets, sint32 count, uint32 vertices);
const TEXTURE_ENTRY *texture_name_find(const TEXTURE_SET *textures, const char *name);
TEXTURE_SET texture_workspace_publish(uint32 count);
TEXTURE_SET texture_records_load(const char *path, const ARCHIVE_TABLE *table, uint32 index);

void race_sound_banks_update(void);

void race_mode0_prepare(void);
uint32 race_rank_list_sort(void);
void race_player_positions(void);
void race_player_positions_latch(void);
uint32 car_distance_insert(uint32 slot);
uint32 car_render_defaults(void);
sint32 car_model_draw(RACE_VEHICLE *car, uint32 mode);
uint32 race_cars_draw(void);
sint32 race_cars_secondary_draw(uint8 *links);
RACE_VEHICLE *race_car_by_rank(sint32 rank);

sint32 stream_name_find(const char *name);

typedef struct CAR_TEXTURE
{
    uint16 colors;
    uint16 tint_masks[32];
    uint32 *pixels;
    uint32 *palettes;
} CAR_TEXTURE;

CAR_TEXTURE car_texture_view(uint8 *data, uint32 size);
void texture_page_upload(const CAR_TEXTURE *image, sint32 page);

void texture_palette_upload(const CAR_TEXTURE *image, sint32 palette, uint32 index);

sint32 render_view_bind(const SCENE_VIEW *source);

uint32 render_view_copy(const SCENE_VIEW *source);

sint32 projection_prepare(SCENE_VIEW *context);

sint32 angle_atan_wide(sint32 x, sint32 y);

uint32 render_fog_set(uint32 rgb, uint32 near, uint32 far);

sint32 model_transform_draw(const CAR_GEOMETRY *bundle, uint32 mode);

uint32 view_plane_intersections(SCENE_VIEW *view, const sint16 plane[3]);

void rotation_load(const ROTATION *matrix, uint32 reg);
uint32 model_matrix_bind(ROTATION *matrix);

static inline void clip_position_save(uint32 index, uint32 reg)
{
    geometry_workspace.clip[index].position.xy = xport_gte_read_data(reg);
    geometry_workspace.clip[index].position.z = xport_gte_read_data(reg + 1);
}

void polygon_midpoints(SPLIT_VERTEX *const points[], SPLIT_VERTEX *pool, uint32 quad, uint32 clipped);
void polygon_positions_save(uint32 quad);
void polygon_split_setup(uint8 *table, uint8 *packet, uint32 quad, uint32 uv0, uint32 uv1, uint32 uv2, uint32 color);
uint8 *polygon_subdivide(uint32 quad);
void polygon_split_clipped(uint32 quad, uint32 early_tag);
void depth_quad_six(uint8 *packet);
void polygon_clip_restore(void);
uint32 polygon_clip_vertices(CLIP_VERTEX *vertices[15], uint32 textured, uint32 gouraud);
uint32 polygon_clip_draw(void);

const char *car_archive_path_get(void);

sint32 car_archive_decoded_size(void);

void race_instrument_bank_load(SOUND_BANK *bank);

void car_archive_records_load(void);

void race_stream_transition(sint32 previous, sint32 current);

void race_frame_tick(void);

sint32 race_frame_status_check(void);

void race_mode_prepare(void);

uint32 race_ordering_reset(void);

void race_overlay_draw(sint32 player);

void race_view_draw(sint32 view_index);

void race_updates_reset(void);

uint32 race_messages_load(void);

sint32 race_point_rotate(uint32 *point, uint32 angle, sint32 origin_x, sint32 origin_y);

sint32 race_pause_draw(void);

void race_hud_draw(void);

void race_menu_draw(void);

uint32 replay_stopped(const REPLAY_INPUT *stream);

sint32 model_wheel_matrix(sint32 scale);

uint32 wheel_faces_draw(FRAME_BUFFERS *frame, uint32 detail);
uint32 model_wheel_draw(sint32 radius, uint32 detail);

void model_shadow_draw(const CAR_SHADOW *shadow);

sint32 driver_hidden(RACE_VEHICLE *car);

void race_input_poll(void);

void race_demo_input(void);

void race_pause_input(void);

uint32 race_effects_tick(void);

void race_cars_tick(void);

sint32 race_hud_tick(void);

void race_pause_blink(void);

sint32 race_sound_callbacks_active(void);

sint32 race_sound_callbacks_stopped(void);

uint32 race_time_reset(void);

uint32 race_lap_history_reset(void);

uint32 race_split_reset(void);

uint32 race_best_reset(void);

void race_timers_reset(void);

sint32 polygon_clip_flat(void);

sint32 polygon_clip_gouraud(void);

void race_input_update(RACE_PAD *state, const RACE_CONTROLS *controls);

sint32 race_menu_input(void);

uint32 race_time_set(uint32 time);

uint32 race_lap_time_store(uint32 time);

uint32 time_string_format(char *destination, uint32 milliseconds);
uint32 time_digits_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, uint32 wave, uint32 arcade);

typedef void (*CAR_SOUND_CALLBACK)(CAR_AUDIO *audio);
sint32 race_sound_callbacks_apply(CAR_SOUND_CALLBACK primary, CAR_SOUND_CALLBACK secondary, CAR_SOUND_CALLBACK other);

WHEEL_EFFECT *race_effect_alloc(void);

void race_effect_init(WHEEL_EFFECT *effect);

uint32 race_license_result_tick(void);

uint32 race_assist_tick(void);

void race_assist_reset(void);

void race_mode_tick(void);

sint32 race_countdown_tick(void);

uint32 race_rumble_clear(void);

sint32 polygon_clip_textured_gouraud(void);

uint32 view_rectangle_prepare(SCENE_VIEW *view);

sint32 font_string_draw(uint8 *ordering_link, sint32 x, sint32 y, const char *text);

uint32 race_pad_map(RACE_PAD *state, const uint8 *packet, const uint8 *buttons, const uint8 *threshold, const uint8 *first_axis, const uint8 *second_axis, uint32 analog);

void race_sound_car_primary(CAR_AUDIO *audio);

void race_sound_car_secondary(CAR_AUDIO *audio);

uint32 race_lap_time_append(uint32 time);

void race_physics_tick(void);

uint32 race_camera_tick(RACE_CAMERA *camera, const RACE_PAD *pad);

uint32 race_split_screen_update(void);

uint32 race_effects_draw(void);

uint32 race_player_hud_draw(sint32 player, RACE_VEHICLE *source);

uint32 race_demo_view_draw(void);

uint32 race_stream_start(sint32 entry, sint32 parameter);

uint32 model_primitives_draw(const CAR_MESH *model);

void race_physics_prepare(RACE_VEHICLE *cars, sint32 count, CAR_MOTION motions[6]);

void race_collisions_tick(RACE_VEHICLE *cars, sint32 count, CAR_MOTION motions[6]);
void race_pair_response(RACE_VEHICLE *cars, sint32 count);

void race_wheel_contacts_prepare(RACE_VEHICLE *cars, sint32 count, WHEEL_CONTACTS *contacts);

void race_wheel_contacts_query(WHEEL_CONTACTS *contacts, sint32 count);

void race_wheel_contacts_apply(RACE_VEHICLE *cars, sint32 count, const WHEEL_CONTACTS *contacts);

void race_pose_update(RACE_VEHICLE *cars, sint32 count);

uint32 race_lap_groups_tick(RACE_VEHICLE *cars);

uint32 race_clock_tick(void);

sint32 race_pad_axis_value(sint32 mapping, const uint8 *packet, const uint8 *range, uint32 analog);

uint32 model_primitives_clipped_draw(const CAR_MESH *model);

sint32 race_controls_decode(DRIVER_INPUT *controls, RACE_PAD *state, sint32 player, REPLAY_INPUT *stream);

void race_controls_drive(VEHICLE_DYNAMICS *car, const DRIVER_INPUT *controls, sint32 index);

void race_controls_ai(VEHICLE_DYNAMICS *car, sint32 index);

uint32 race_controls_hud(VEHICLE_DYNAMICS *car, const DRIVER_INPUT *controls);

uint32 race_controls_hud_ai(VEHICLE_DYNAMICS *car);

uint32 race_controls_apply(VEHICLE_DYNAMICS *car, const DRIVER_INPUT *controls, GEAR_INPUT *output, sint32 index);

sint32 race_curve32(const CURVE32 *curve, sint32 value);

sint32 race_basis_set(VEHICLE_POSE *pose, sint32 first_angle, sint32 second_angle, sint32 third_angle);

sint32 race_angle_wrap(sint32 angle);

sint32 race_angle_delta(sint32 first, sint32 second);

uint32 race_wheel_pose(VEHICLE_DYNAMICS *car);

void race_suspension_prepare(RACE_VEHICLE *cars, sint32 count);

void race_suspension_update(RACE_VEHICLE *cars, sint32 count);

void race_velocity_publish(RACE_VEHICLE *cars, sint32 count, CAR_MOTION motions[6]);

uint32 race_lap_car_tick(VEHICLE_DYNAMICS *car, sint32 rank);

uint32 race_lap_difference_show(sint32 car_index, sint32 difference);

void bios_cd_remove(void);

void bios_exception_reset(void);

void bios_exception_return(void);

uint32 menu_phase_tick(void);

uint32 menu_counters_tick(void);

sint32 menu_descriptor_lookup(const MENU_LAYOUT_ROWS *descriptor, sint32 selector, uint32 *brightness);

uint32 car_wheels_draw(const CAR_GEOMETRY *model, sint32 roll, sint16 steering, sint16 pitch);

uint32 car_section_load(const char *path, const ARCHIVE_TABLE *table, uint32 section, CAR_GEOMETRY *destination);
sint32 roster_decode_models(const ARCHIVE_TABLE *table, sint32 count, CAR_GEOMETRY *destinations, uint32 destinations_count);

uint16 color555_blend(uint16 first, uint16 second, sint16 weight);

uint32 timer_random_next(void);

sint32 text_format(uint8 *ordering, sint16 x, sint16 y, const char *format, FORMAT_ARGUMENTS *arguments);

const char *car_file_environment(void);

uint32 menu_row_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 span, sint32 row, uint32 animated, sint32 number, uint32 alternate);

uint32 menu_row_transition(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 span, sint32 row, sint32 palette);

uint32 menu_footer_draw(uint8 *ordering, sint32 x, sint32 y, sint32 span);

sint32 font_text_draw(uint8 *ordering_link, sint32 x, sint32 y, const char *text);
uint32 menu_status_text_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

sint32 race_curve16(const CURVE16 *curve, const uint16 *values, sint32 value);

uint32 race_suspension_car_prepare(VEHICLE_DYNAMICS *car);

void race_suspension_car_update(VEHICLE_DYNAMICS *car);

void race_input_playback(REPLAY_INPUT *stream, RACE_PAD *state);

sint32 race_brake_assist(VEHICLE_DYNAMICS *car);

uint32 race_controls_launch(VEHICLE_DYNAMICS *car, sint32 index, sint32 time);

sint32 race_throttle_assist(VEHICLE_DYNAMICS *car);

sint32 race_lap_crossing(VEHICLE_DYNAMICS *car, sint32 previous, sint32 rank);

void race_control_latch(VEHICLE_DYNAMICS *car, uint8 value, uint32 hold);

void race_input_record(REPLAY_INPUT *stream, RACE_PAD *state);

uint32 menu_palette_color_get(sint32 palette, sint32 intensity);
uint32 menu_rank_bar_draw(uint8 *ordering, sint32 value, sint32 maximum, sint32 x, sint32 y, sint32 intensity, uint32 full_height);

uint32 menu_gray(uint8 intensity);

uint32 race_menu_text_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 spacing);

uint32 menu_text_wave(uint8 *ordering, sint32 x, sint32 y, const char *text);

uint32 race_menu_text_width_measure(sint32 font, const char *text, sint32 spacing);
uint32 menu_vehicle_course_labels_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

sint32 matrix_scale_axes(ROTATION *out, const ROTATION *matrix, const COURSE_OBJECT *object);

sint32 race_model_range_index(const uint32 *distance, uint32 count, const uint32 position[3], sint32 divisor);

uint32 view_projection_prepare(SCENE_VIEW *view);

sint32 course_name_find(const char *name);
sint32 course_selection_apply(sint32 mode);

sint32 race_course_count_get(void);

const char *course_file_environment(void);

uint32 menu_wave_select(const char *text);

uint32 font_spaced_draw(uint8 *ordering_link, sint32 x, sint32 y, const char *text, sint32 spacing);

sint32 music_sector_init(void);

#define cd_file_retry_hook runtime_noop

#define loading_callback_noop runtime_noop

sint32 cd_descriptor_sector(const uint8 *descriptor);

sint32 race_suspension_angle(uint16 *output, sint32 first, sint32 second);

uint32 race_lap_report(sint32 lap, uint32 checkpoint, uint32 time, sint32 rank);

uint32 race_input_record_flush(REPLAY_INPUT *stream);

void race_controls_ai_update(VEHICLE_DYNAMICS *car, sint32 index);

uint32 race_course_events(VEHICLE_DYNAMICS *car, sint32 current, sint32 previous);

uint32 part_action_run(PART_ACTION action);
sint32 menu_effect_context_bind(RACE_PAGE *descriptor);
sint32 menu_list_select(VERTICAL_MENU *list, sint32 selection);
sint32 menu_list_extent(VERTICAL_MENU *list);
uint32 course_caption_copy(const char *text);
void record_cancel_disable(void);

const char *menu_name_strip_prefix(const char *name);

sint32 menu_push(RACE_PAGE *descriptor);

sint32 menu_push_tail(MENU_PAGE_REF descriptor, MENU_NAVIGATION *navigation, sint32 previous_index);

void race_menu_flags_set(uint8 flags);

uint32 menu_pulse_color_calculate(sint32 intensity);

sint32 menu_pulse_component(sint32 channel, sint32 intensity);

sint32 race_menu_selection(uint16 buttons, sint32 selection, sint32 count, uint32 decrement_mask, uint32 increment_mask, sint32 sound, uint32 wrap);

uint32 menu_sound(sint32 effect);

uint32 menu_input(void);

uint32 menu_draw(void);

uint32 menu_exit_requested(void);

uint32 menu_transition(sint8 mode);

uint32 menu_transition_tick(void);

uint32 menu_tick(void);

sint32 race_ai_direction(VEHICLE_DYNAMICS *car, sint32 distance, sint32 *first, sint32 *second);

uint32 race_ai_segment_update(VEHICLE_DYNAMICS *car);

uint32 race_engine_specification_summary(CAR_SPECIFICATION *specification, ENGINE_SUMMARY *detail);
uint32 race_course_projection_set(const VEHICLE_POSE *pose);
uint32 race_route_pose_apply(VEHICLE_DYNAMICS *car, uint32 route);
uint32 race_playlist_shuffle(uint8 *output, sint32 count);
sint32 settings_range_index(sint32 minimum, sint32 maximum, sint32 value, sint32 count);
uint32 text_character_encode(uint16 character);
uint32 race_tire_wear_update(VEHICLE_DYNAMICS *car, uint32 time_step);
sint32 race_pair_boost_apply(VEHICLE_DYNAMICS *unused_peer, VEHICLE_DYNAMICS *car, sint32 laps, sint32 distance);
sint32 race_pair_boost_update(VEHICLE_DYNAMICS *first_car, VEHICLE_DYNAMICS *second_car);
uint32 race_pair_cache_clear(sint32 car_index, sint32 count);
uint32 race_wheel_progress_range(VEHICLE_DYNAMICS *car, sint32 *minimum, sint32 *maximum);
uint32 race_objective_update(VEHICLE_DYNAMICS *car);
sint32 race_course_progress(const uint32 position[3]);
uint32 race_objective_initialize(sint32 mode, VEHICLE_DYNAMICS *car, uint32 first, uint32 second);
uint32 race_objective_mode2_time(uint32 time);
uint32 race_objective_mode3_time(uint32 time);
uint32 race_objective_mode4_time(uint32 lap, uint32 time);
uint32 race_wheel_class_count_get(VEHICLE_DYNAMICS *car);
sint32 race_objective_fail(VEHICLE_DYNAMICS *car);
sint32 race_objective_complete(VEHICLE_DYNAMICS *car);
sint32 race_behavior_one(VEHICLE_DYNAMICS *car);
sint32 race_behavior_zero(VEHICLE_DYNAMICS *car);
sint32 race_behavior_toggle(VEHICLE_DYNAMICS *car);
sint32 race_behavior_set(VEHICLE_DYNAMICS *car, sint32 behavior);

uint32 race_wheel_surface_reset(VEHICLE_DYNAMICS *car);

uint32 race_vehicle_reset(VEHICLE_DYNAMICS *car);

uint32 race_finish_mark(VEHICLE_DYNAMICS *car);

sint32 race_ai_distance(const DRIVING_PROFILE *profile, sint32 speed);

sint32 race_speed_control(sint32 speed, sint32 target, sint32 base, sint32 slope);

sint32 race_ai_mode_right(sint32 mode);

sint32 race_ai_mode_left(sint32 mode);

sint32 race_ai_mode_neutral(sint32 mode);

void race_ai_mode_set(VEHICLE_DYNAMICS *car, uint8 mode);

void race_split_record(sint32 rank, sint32 checkpoint, uint32 elapsed);

void race_lap_record(sint32 rank, sint32 lap, uint32 time, uint32 elapsed);

uint32 camera_resource_relocate(const uint8 *resource, uint32 size, const TEXTURE_SET *textures);

uint32 camera_resource_load(uint32 car_index);

uint32 camera_interval_update(RACE_CAMERA *camera, const RACE_PAD *pad);

void camera_spline_position(const CAMERA_PATH *path, uint32 output[3]);

void roster_generate(const char *const *list, uint32 count, uint32 excluded, uint32 excluded_class);

uint32 car_start_delays(uint32 base_time);

void race_settings_snapshot(void);

uint32 roster_initialize(void);

sint32 car_grid_place(RACE_VEHICLE *car, uint32 grid_index, uint32 course_segment);

uint32 race_cars_initialize(void);

void race_menu_frame_begin(void);

uint32 menu_panel_draw(sint32 x, sint32 y, uint32 previous);

void race_split_header_clear(void);

sint32 race_wheel_state_init(VEHICLE_DYNAMICS *car);

uint32 race_gear_reset(VEHICLE_DYNAMICS *car);

void race_car_kind_set(VEHICLE_PARAMETERS *car, uint8 kind);

sint32 race_car_mode_set(VEHICLE_DYNAMICS *car, sint8 mode);

char *menu_number_scale(char *destination, sint32 value, const char *suffix);

char *menu_number_tail(char *destination, sint32 value, const char *suffix, sint32 thousands);

uint32 menu_text_digits(uint8 *ordering, sint32 x, sint32 y, const char *text);

uint32 menu_status_input(void);

typedef struct
{
    uint8 flags;
    const MENU_SPRITE *sprite;
    uint32 scale;
    const char *text;
} MENU_LIST_ITEM;

typedef struct
{
    uint8 count;
    sint16 width, height;
    MENU_LIST_ITEM items[21];
    uint8 selected, layout, previous, motion, tick;
} MENU_LIST;

typedef struct
{
    MENU_LIST tracks, short_tracks, cars, first_cars, second_cars, controls;
} ARCADE_LISTS;

extern ARCADE_LISTS arcade_lists;
extern MENU_LIST race_list;
void arcade_lists_init(void);

typedef struct
{
    sint8 selected, previous;
    sint16 x, y, previous_x, previous_y;
    uint8 intensity, previous_intensity;
} LIST_TRANSITION;

typedef struct
{
    const char *code;
    uint8 preview;
} ARCADE_TRACK;

const ARCADE_TRACK *arcade_track(uint32 mode, uint32 index);

uint32 menu_item_transition_draw(LIST_TRANSITION *output, uint8 *ordering, const MENU_LIST *selector, sint32 x, sint32 y, sint32 intensity, uint32 flags);
uint32 menu_item_center_draw(uint8 *ordering, const MENU_LIST_ITEM *descriptor, sint32 x, sint32 y, sint32 intensity);
uint32 menu_sprite_draw(const MENU_SPRITE *descriptor, uint8 *ordering, uint16 x, sint32 y, uint8 intensity);

uint32 menu_panel_callback(const RACE_PAGE *page, uint8 *ordering, sint32 x, sint32 y, uint32 display_y, uint32 fade);

uint32 race_ai_alternate_position(sint32 mode, sint32 unused_segment, sint32 progress, sint32 *x, sint32 *z);
void race_ai_spline_position(sint32 mode, sint32 segment, sint32 progress, sint32 *first, sint32 *second);

void race_ai_segment_speed(VEHICLE_DYNAMICS *car);

void race_ai_segment_bind(VEHICLE_DYNAMICS *car);

sint32 race_ai_mode_select(uint32 mode);

void race_best_time_set(uint32 time);

void race_best_lap_set(uint32 elapsed);

const char *camera_resource_path_get(void);

uint32 race_simulation_configure(void);

void race_controls_initialize(REPLAY_INPUT *controls, uint32 preserve_history);

sint32 race_points_apply(void);

void race_vehicle_initialize(VEHICLE_DYNAMICS *car, CAR_SPECIFICATION *specification, uint32 segment, sint32 x, sint32 z, sint32 sine, sint32 cosine, uint32 body, uint8 variant, uint8 mode, uint32 transmission);

uint32 race_vehicle_grid_initialize(VEHICLE_DYNAMICS *car, uint32 segment, sint32 x, sint32 z, sint32 sine, sint32 cosine);

uint32 race_vehicle_variant_set(VEHICLE_DYNAMICS *car, sint8 variant);

uint32 race_ai_default(uint32 offset);

sint32 race_points_print(const char *label);

void race_effect_state_clear(void);

void race_specification_initialize(VEHICLE_PARAMETERS *destination, CAR_SPECIFICATION *specification, sint32 body, uint32 enabled, uint8 transmission);

uint32 race_tuning_initialize(void);

uint32 race_vehicle_bounds_update(VEHICLE_DYNAMICS *car);

uint32 race_vehicle_bounds_copy(VEHICLE_DYNAMICS *car);

sint32 race_vehicle_pose_update(VEHICLE_DYNAMICS *car);

uint32 race_engine_tuning_initialize(void);

void race_assist_preset(uint32 preset);

sint32 race_vehicle_initialization_finish(void);
sint32 race_selected_vehicle_initialize(void);

sint32 race_aero_force(VEHICLE_PARAMETERS *car, sint32 speed);

sint32 race_aero_components(VEHICLE_PARAMETERS *car, sint32 speed, sint32 *first, sint32 *second);

void card_absent_init(uint32 mode);

void bios_card_init(uint32 mode);

void bios_card_start(void);

void bios_card_stop(void);

void race_engine_curve_initialize(CAR_SPECIFICATION *specification, ENGINE_PARAMETERS *curve, uint32 enabled);

void race_transmission_initialize(CAR_SPECIFICATION *specification, GEARBOX *transmission, ENGINE_PARAMETERS *engine_curve);

sint32 race_steering_peak(VEHICLE_PARAMETERS *parameters);

void race_force_parameters_initialize(VEHICLE_PARAMETERS *parameters, uint32 enabled);

void race_specification_curves_build(uint8 *source_x, uint8 *source_y, uint8 *source_z, uint8 *source_extra, sint32 count, uint8 *source_a, uint8 *source_b, uint8 *source_c, uint8 *source_d, sint32 secondary_count, TRACTION_PARAMETERS *traction);

uint32 menu_status_reset(void);

void menu_bootstrap(void);

sint32 course_resource_bind(uint8 *data, uint32 size);

void course_models_relocate(COURSE_READER *reader);

void model_resource_relocate(COURSE_READER *reader, COURSE_MODEL *model);

sint32 race_ai_routes_relocate(COURSE_READER *reader);

sint32 race_ai_route_segment(const ROUTE_POINT *records, uint32 index, sint32 segment);

uint32 race_ai_route_ground(sint32 *height, sint32 *pitch, sint32 *roll, uint32 *flags, sint32 x, sint32 z, sint32 angle, uint32 segment);

uint32 race_event_tables_reset(void);

uint32 race_speed_tables_reset(void);

void course_headers_relocate(COURSE_READER *reader);

sint32 menu_default_callback(void);

char *menu_archive_buffer(void);

void race_effect_target(RACE_PAGE *page);

sint32 menu_effect_restart(void);

sint32 menu_effect_reset(void);

void race_engine_boost_initialize(CAR_SPECIFICATION *specification, ENGINE_PARAMETERS *engine_curve);

sint32 race_engine_boost_limit(ENGINE_PARAMETERS *engine_curve, sint16 first, sint16 second);

sint32 race_engine_boost_curve(ENGINE_PARAMETERS *engine_curve, sint16 first, sint16 second);

sint32 race_steering_curve(const CURVE16 *curve, sint32 angle);

void race_top_speed_initialize(VEHICLE_PARAMETERS *parameters);

uint32 menu_result_prepare(void);
uint32 menu_result_tail_prepare(sint32 competitor);

uint32 menu_lap_results_prepare(void);
uint32 menu_lap_results_tail_prepare(uint32 record_flags);

uint32 menu_lap_results_draw(uint8 *ordering, sint32 x, sint32 y, uint32 descriptor_mode, sint32 intensity);
uint32 menu_lap_results_tail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 initial_mode);

uint32 menu_result_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 menu_result_tail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 mode, sint32 competitor);

sint32 race_engine_torque(VEHICLE_DYNAMICS *c, sint32 time_step);

sint32 race_gear_select(VEHICLE_DYNAMICS *car, const GEAR_INPUT *controls);

void race_controls_reset(VEHICLE_DYNAMICS *car);

void race_drive_forces_update(VEHICLE_DYNAMICS *c, uint32 index, VEHICLE_FORCES *forces, sint32 time_step);

uint32 race_traction_apply(VEHICLE_DYNAMICS *c, uint32 index, const VEHICLE_FORCES *forces);

uint32 race_controls_apply_basic(VEHICLE_DYNAMICS *car, CAR_MOTION *motion);

sint32 camera_resource_reset(void);

sint32 menu_effect_tick(void);

uint32 menu_panel_special_bind(RACE_PAGE *descriptor);

uint32 menu_effect_begin(void);

void race_simulation_step(RACE_VEHICLE *nodes, sint32 count);

uint32 race_axle_slip_update(VEHICLE_DYNAMICS *car, VEHICLE_FORCES *forces);

sint32 race_slip_ratio(AXLE_FORCES *row, sint32 reference, sint32 speed);

sint32 race_axle_velocity_integrate(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, sint32 axle, sint32 time_step);

sint32 race_slip_publish(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces);

uint32 race_controls_query(VEHICLE_DYNAMICS *car, const CAR_MOTION *motion, uint32 *output, sint32 mode);

uint32 race_controls_commit(VEHICLE_DYNAMICS *car, CAR_MOTION *motion, uint32 output, sint32 mode);

uint32 menu_mode_setup(sint32 mode);

void menu_selector_reset(VERTICAL_MENU *selector);
sint32 menu_selector_input(VERTICAL_MENU *selector, const PAD_STATE *input);
sint32 menu_roster_item_select(const PAD_STATE *input);
sint32 menu_angle_selector_tick(void);
sint32 menu_parameter_selector_input(MENU_LIST *selector, const PAD_STATE *input);
sint32 menu_parameter_page_tick(void);
uint32 menu_overlay_tick(void);

uint32 menu_indicator_draw(uint8 *ordering, sint32 x, sint32 y, sint32 phase, uint32 flags, uint32 descriptor_index, uint32 style, uint32 page);

sint32 menu_descriptor_draw(uint8 *ordering, VERTICAL_MENU *selector, sint32 x, sint32 y, sint32 intensity, MENU_LAYOUT_ROWS *output);

void race_slip_curve_update(VEHICLE_DYNAMICS *car);

void race_lateral_force_update(VEHICLE_DYNAMICS *car);

void race_lateral_drag_update(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces);

void race_longitudinal_integrate(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, sint32 time_step);

void race_engine_velocity_update(VEHICLE_DYNAMICS *car, sint32 index, const VEHICLE_FORCES *forces, sint32 time_step);

void race_yaw_integrate(VEHICLE_DYNAMICS *car, const VEHICLE_FORCES *forces, sint32 time_step);

void race_world_velocity_integrate(VEHICLE_DYNAMICS *car, sint32 time_step);

uint32 race_contact_query(VEHICLE_DYNAMICS *car, uint32 *fraction, uint32 *corner);

uint32 race_contact_response(VEHICLE_DYNAMICS *car);

uint32 race_controls_impulse(VEHICLE_DYNAMICS *car, CAR_MOTION *motion, uint32 fraction);

uint32 race_wheel_effects_update(VEHICLE_DYNAMICS *car);

void race_wheel_rotation_update(RACE_VEHICLE *cars, sint32 count);

sint32 race_lateral_drag_curve(const CURVE16 *curve, sint32 speed);

sint32 race_lateral_low_speed(sint32 axle_speed, sint32 projected_speed);

uint32 menu_asset_activate(uint32 index);

uint32 menu_scaled_sprite(const MENU_SPRITE *descriptor, uint8 *ordering, sint16 x, sint16 y, uint8 intensity, sint32 scale);

uint32 menu_model_draw(uint8 *ordering, sint16 x, sint16 y, sint16 phase, const CAR_GEOMETRY *model, uint16 depth, uint16 palette, uint32 command, uint16 page, sint32 projection, uint32 flags);

uint32 race_pair_cache_update(RACE_VEHICLE *cars, sint32 count);

sint32 race_pair_clip(uint32 car_index, uint32 other_slot, VEHICLE_DYNAMICS *car, sint32 *corner, sint32 *side);

void race_pair_cache_refresh(RACE_VEHICLE *cars, sint32 count);

void race_pair_impulses_update(RACE_VEHICLE *cars, sint32 count);

void race_pair_proximity_update(VEHICLE_DYNAMICS *first_car, VEHICLE_DYNAMICS *second_car);

void race_pair_clip_publish(RACE_VEHICLE *cars, sint32 count);

sint32 race_suspension_response(VEHICLE_DYNAMICS *car, WHEEL_STATE *contact, sint32 height, SPRING_PARAMETERS *parameters, uint32 *inactive_count);

uint32 race_recorders_stop(void);

uint32 race_points_save(void);

uint32 race_session_save(void);

uint32 race_record_size(uint16 length);

void race_record_copy(RACE_REPLAY *record, const uint8 *source, uint32 size);

void race_record_publish(const uint8 *source, uint32 bytes);

void race_recorder_stop(REPLAY_INPUT *stream);

sint32 menu_resource_status(const PAD_STATE *mode);

void race_replay_set_entry(REPLAY_DIRECTORY *directory, uint32 index, const REPLAY_ENTRY *entry);

void race_suspension_step(RACE_VEHICLE *cars, sint32 count);

void cd_poll(void);
sint32 cd_sector(void *destination, sint32 words);

sint32 menu_angle_tick(void);
uint32 race_records_size(void);
void menu_model_bundle_relocate(CAR_GEOMETRY *bundle, uint32 size, uint32 page);

typedef struct
{
    uint16 angle_y, angle_x, angle_z, remaining;
    uint32 x, y, z;
} MENU_MODEL_POSE;

extern MENU_MODEL_POSE prize_pose, reveal_pose;

sint32 menu_model_pose_tick(MENU_MODEL_POSE *pose, uint32 rotate);
void race_records_import(const uint8 *source, uint32 bytes);

uint32 roster_pool_count_get(const char *const *list);
sint32 roster_variant_class(sint32 character);
void race_arcade_roster(void);

uint32 race_driver_configurations(uint32 kind, uint32 mode, uint32 section);
uint32 car_palette_tint(uint8 *output, const uint8 *input, const COURSE_TINT *tint, const uint16 *masks);

void race_timing_flag_clear(void);
uint32 menu_state_capture(VERTICAL_MENU *state);
sint32 race_meters_prepare(TACHOMETER *meter, uint8 redline, uint8 cutoff);
void menu_resource_request_initialize(NAME_EDITOR *request, uint16 capacity, uint16 width);
sint32 menu_glyph_index(sint8 column, sint8 row);
sint32 race_pause_menu_measure(void);

void race_current_time_draw(uint8 *ordering, sint32 x, sint32 y);
sint32 race_lap_times_draw(uint8 *ordering, sint32 x, sint32 y);
uint32 race_best_time_draw(uint8 *ordering, sint32 x, sint32 y);
void race_record_time_draw(uint8 *ordering, sint32 x, sint32 y);

uint32 race_instruments_draw(uint8 *ordering, sint32 x, sint32 y, RACE_VEHICLE *car);
uint32 race_rpm_scale_draw(uint8 *ordering, sint32 x, sint32 y, const TACHOMETER *meter);
uint32 race_gear_draw(uint8 *ordering, sint32 x, sint32 y, const sint16 *bounds, RACE_VEHICLE *car);

sint32 race_lap_counter_draw(uint8 *ordering, sint32 x, sint32 y, RACE_VEHICLE *car);

uint32 race_position_draw(uint8 *ordering, sint32 x, sint32 y, const sint16 corners[4], RACE_VEHICLE *car);
uint32 race_position_hud_draw(uint8 *ordering, RACE_VEHICLE *car);

uint32 race_minimap_draw(uint8 *ordering, sint32 x, sint32 y);

uint32 race_frame_finish(void);

uint32 camera_mode_update(RACE_CAMERA *camera, const RACE_PAD *pad);
uint32 camera_projection_set(RACE_CAMERA *camera, sint32 distance);
uint32 camera_pose_prepare(RACE_CAMERA *camera, uint32 mode, sint32 distance);
uint32 camera_direction_matrix(ROTATION *matrix, const uint32 vector[3]);
void vector_path_dispatch(uint32 output[3], const CAMERA_PATH *path);
uint32 camera_path_distance_update(RACE_CAMERA *camera);
uint32 camera_path_phase_update(RACE_CAMERA *camera);
uint32 camera_config_pose_prepare(RACE_CAMERA *camera);
uint32 camera_selected_pose_prepare(RACE_CAMERA *camera);
uint32 camera_follow_update(RACE_CAMERA *camera);
uint32 camera_follow_controls(RACE_CAMERA *camera, const RACE_PAD *pad);

void camera_car_select(RACE_CAMERA *camera, uint32 buttons);

uint32 camera_countdown_update(RACE_CAMERA *camera);
uint32 camera_countdown_mode(RACE_CAMERA *camera);
uint32 camera_orbit_update(RACE_CAMERA *camera);

FRAME_SCENE *race_frame_draw(void);

void model_radial_draw(const uint32 *records, uint32 count);

void model_sprites_draw(const uint32 *records, uint32 count);

void model_radial_effect_draw(const uint32 *records, uint32 count);

sint32 race_banner_draw(void);
uint32 race_screen_rectangle_draw(uint8 *ordering_link);

uint32 race_standard_hud_draw(void);

uint32 race_labels_draw(uint8 *ordering, sint32 y, uint32 mode, uint32 second_line);

void race_times_draw(uint8 *ordering);

uint32 race_record_label_draw(void);
sint32 race_record_text_draw(uint32 indication, const char *text);

uint32 race_driver_hud_draw(uint8 *ordering);
void race_status_draw(uint8 *ordering, sint32 y, RACE_VEHICLE *car);

sint32 race_countdown_text_draw(uint8 *ordering, sint32 y);

void model_depth_cued_draw(const COURSE_MESH *mesh);
void model_depth_cued_clipped_draw(const COURSE_MESH *mesh);

uint32 menu_machine_get_init(void);

uint32 race_meter_color_calculate(sint32 value);
uint32 race_meter_rectangle_draw(uint8 *ordering, sint16 x, sint16 y, sint32 value);

uint32 menu_countdown_toggle_tail(sint32 countdown);

sint32 race_label_font2_draw(uint8 *ordering, sint32 y, uint32 color, uint32 label);
sint32 race_label_font3_draw(uint8 *ordering, sint32 y, uint32 color, uint32 label);
uint32 race_label_panel_draw(uint8 *ordering, uint32 label, uint32 color);
uint32 course_route_caption_update(void);

sint32 camera_saved_pose_load(RACE_CAMERA *camera);
void race_records_export(uint8 *destination);

sint32 race_countdown_block_draw(uint8 *ordering, sint32 y, sint32 label);
uint32 race_centered_label_box_draw(uint8 *ordering, uint32 color, const char *text, const sint16 corners[4], sint32 center_x);
sint32 menu_machine_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

uint32 race_choice_highlight(uint32 command);
uint32 race_choice_boxes_draw(void);

uint32 menu_name_text_set(NAME_EDITOR *request, const char *text);
sint32 menu_name_edit(NAME_EDITOR *request, const PAD_STATE *controls);
sint32 name_edit(NAME_EDITOR *request, const PAD_STATE *controls, uint32 arcade);
uint32 menu_name_request_prepare(sint32 index, uint32 unchanged_result);

uint32 menu_entry_name_request_prepare(void);

sint32 menu_range_index(sint32 start, sint32 end, sint32 value, sint32 count);

const char *replay_caption(uint32 kind, uint32 column);
const char *replay_category(const REPLAY_ENTRY *record, const char **event, char formatted[32]);
void catalog_title_fit(char output[32], const char *name, sint32 limit);
void race_replay_fit(char output[32], const char *text, sint32 width);
sint32 menu_stream_check(void);
uint32 menu_any_button_accept(void);

uint32 menu_race_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 course_line);

uint32 menu_quick_end_initialize(void);
sint32 menu_quick_end_run(RACE_PAGE *selector, uint8 enabled, VERTICAL_MENU *selector_data, const RACE_ACTIONS *actions, uint8 style);
sint32 menu_quick_end_mode3(uint8 disabled);
uint32 menu_end_panel_initialize(void);
uint32 menu_result_name_request_initialize(void);
sint32 menu_name_keyboard_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity);
uint32 menu_name_slots_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity);
uint32 menu_result_name_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 menu_reveal_input_tick(void);

sint32 race_audio_stop_wait(void);

uint32 menu_player_indicator_draw(uint8 *ordering, sint32 x, sint32 y);

sint32 replay_header_check(REPLAY_DIRECTORY *directory);

typedef struct
{
    uint16 total_timer, lap_timer, heading_timer, revealed, phase, angle;
    uint8 palette_frame, panel, mode, flags;
    uint16 index;
    RESULT_RECORDS records;
    uint32 value;
    const uint32 *lap_times;
    uint16 lap_count;
    const char *car_name, *course_name;
    char total[32], laps[100][16];
    uint8 record_laps[100];
} RESULT_PANEL;

extern const sint8 place_colors[4][4];

typedef struct
{
    uint8 flags, mode, rank;
    uint32 amount, balance, previous_balance, step;
    uint16 amount_width, balance_width, ticks, phase, prize_phase, prize_frame;
    uint8 animation;
} REWARD_PANEL;

extern RESULT_PANEL result_panel;
extern REWARD_PANEL reward_panel;
extern const sint8 reward_colors[4];
ARCHIVE_TABLE panel_archive_open(const char *path, uint8 *directory, uint32 capacity);

uint32 menu_result_panel_run(uint8 flags, sint16 index, RESULT_RECORDS records, const uint32 *lap_times, sint16 threshold, uint32 extra, uint8 mode, uint8 style, uint8 panel);

uint32 menu_result_mode7_run(uint8 flags, DRIVER_TIME *first, DRIVER_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra);

uint32 menu_result_mode8_run(uint8 flags, DRIVER_TIME *first, DRIVER_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra);

uint32 race_result_snapshot_store(void);

uint32 menu_result_reveal_tick(void);
uint32 menu_result_plateau_tick(void);
uint32 menu_result_plateau_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

uint32 menu_replay_caption_initialize(void);

uint32 menu_selection_snapshot_initialize(void);

uint32 menu_end_panel_tick(void);
uint32 license_flash_tick(void);

uint32 menu_pose_model_draw(const MENU_MODEL_POSE *pose, uint8 *ordering, sint32 x, sint32 y, uint32 offset_y, const CAR_GEOMETRY *model, uint32 unused, uint32 palette, uint32 command, uint32 page, uint32 projection, uint32 scale_x, uint32 scale_y);

uint32 menu_end_panel_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

uint32 menu_race_list_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 menu_race_roster_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
sint32 menu_race_selection_tick(void);

sint32 menu_name_commit_tick(void);

sint32 menu_reward_tick(void);

uint32 menu_reward_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

sint32 menu_result_list_tick(void);

sint32 menu_roster_slot_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 slot);

uint32 menu_roster_panel_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

uint32 menu_progress_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, uint32 show_pending);

uint32 bios_critical_enter(void);
uint32 bios_critical_exit_result(void);

uint32 race_meter_panel_draw(uint8 *ordering, uint32 x, uint32 y, RACE_VEHICLE *source);

uint32 choice_enter_right(MENU_CHOICE *descriptor);

uint32 menu_choice_transition_draw(uint8 *ordering, MENU_CHOICE *descriptor, sint32 x, sint32 y, sint32 intensity, uint32 publish, uint32 reverse, uint32 lower_title);

uint32 menu_device_selection_input(void);

typedef struct
{
    char name[18];
    CAR_SETUP setup;
    uint16 active;
} SAVED_SETUP;

typedef struct
{
    uint8 header[512];
    SAVED_SETUP entries[120];
    uint32 checksum;
} SETTINGS_FILE;

typedef struct
{
    SETTINGS_FILE file;
    sint32 slots[121];
    sint8 flags[121];
    sint16 new_slot;
    uint8 can_add, deleting, countdown;
} SETTINGS_MENU;

extern SETTINGS_MENU race_settings_menu, arcade_settings_menu;

uint32 menu_saved_entry_commit(SAVED_SETUP *entries, sint32 index, const char *name);

sint32 menu_saved_entry_input(uint32 owner, const PAD_STATE *input);
uint32 menu_saved_entry_delete(SAVED_SETUP *entries, sint32 index);

uint32 menu_decimal_draw(uint8 *ordering, sint32 x, sint32 y, sint32 value, sint32 precision, uint32 suffix, uint8 intensity, uint32 style);

sint32 menu_entry_type_input(const PAD_STATE *input);

uint32 menu_machine_status_initialize(void);
uint32 menu_settings_initialize(void);

uint32 menu_settings_mask(const PART_OPTION *table, sint32 count);
uint32 menu_settings_masks_update(void);

uint32 menu_settings_rows_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);
uint32 menu_settings_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, sint32 row);

sint32 part_inventory_check(const CAR_SETUP *target, sint32 part_type, const CAR_SETUP *context, const CAREER *career);
sint32 menu_part_check(const CAR_SETUP *target, sint32 part_type, const CAR_SETUP *current, const CAREER *career);
sint32 menu_parts_check(const CAR_SETUP *target, const CAR_SETUP *current, const CAREER *career);

uint32 car_selection_copy(uint32 index, const CAR_SETUP *source);
uint32 part_setting_offset_get(uint32 category);
const PART_SECTION *parts_table(uint32 category);
uint32 parts_count_get(uint32 category);
uint32 parts_count_at(const PART_SECTION *section);
const char *parts_car_name_get(uint32 car);
char *parts_label(uint32 category, uint32 selection, char *destination, uint32 capacity);
const uint8 *parts_selected_record(uint32 category, uint32 selection);
void race_settings_reset(void);
uint32 race_opponent_restore(void);
uint32 race_selector_set(sint32 selector);

uint32 race_state_checkpoint(void);
uint32 vehicle_options_apply(VEHICLE_DYNAMICS *context, sint32 first, sint32 second, sint32 third);
uint32 race_points_rank_update(void);
uint32 race_record_context_check(void);
sint32 race_driver_setup_if_needed(uint32 kind);
uint32 race_record_update(uint32 total);
uint32 event_result_category(void);
DRIVER_TIME *event_result_record(void);
uint32 event_opponents_generate(void);
uint32 event_race_parameter(void);
uint32 event_race_has_next(void);
uint32 event_prize_award(uint32 mode);
uint32 event_championship_award(void);
sint32 event_preview_models_load(void);
uint32 event_results_begin(void);
uint32 event_results_tick(void);
uint32 event_speed_summary_begin(void);
uint32 event_speed_maximum_begin(void);
uint32 event_speed_maximum_select(void);
uint32 event_speed_summary_tick(void);
uint32 event_speed_summary_draw(void);
uint32 event_points_table_draw(uint8 *ordering, sint32 y, sint32 count, uint32 final_scores);
uint32 trial_record_values_load(uint32 alternate);
uint32 trial_records_commit(uint32 alternate);
uint32 trial_caption_select(sint32 mode);
DRIVER_TIME *trial_ranking_table(sint32 mode);
uint32 trial_best_value_load(sint32 mode);
uint32 menu_result_speed_run(uint32 extra, sint16 index, DRIVER_TIME *first);
uint32 trial_ranking_commit(sint32 mode);
uint32 race_summary_delay_begin(void);
uint32 race_summary_delay_tick(void);
uint32 race_signed_text_if_enabled(void);
uint32 arcade_summary_draw(void);
void two_player_times_reset(void);
uint32 menu_result_mode2_run(uint8 player, ARCADE_TIME *record, uint32 time);
uint32 two_player_result_show(void);
sint32 arcade_car_count_setting(void);
const char *arcade_car_name_setting(sint32 index);
void course_segment_radial_draw(const COURSE_SEGMENT *segment);
void scene_resources_invalidate(void);
sint32 two_player_course_select(void);
sint32 arcade_course_index(uint32 course);
sint32 championship_continue(uint8 disabled, uint8 has_next);
uint32 championship_run(void);
sint32 trial_course_options(void);
sint32 trial_continue(uint8 disabled);
sint32 two_player_continue(uint8 disabled);
sint32 trial_record_continue(uint8 disabled, uint8 style, const char *first, const char *second);
sint32 trial_mode0_continue(uint8 disabled);
sint32 trial_mode1_continue(uint8 disabled);
sint32 trial_mode2_continue(uint8 disabled);
sint32 alternate_trial_continue(uint8 disabled);
uint32 game_mode_run(void);
uint32 license_results_commit(void);
sint32 license_result_menu(sint32 index, sint32 position, uint32 flags);
uint32 menu_result_mode6_run(uint8 flags, sint16 index, ARCADE_TIME *first, ARCADE_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra);
uint32 menu_result_mode1_run(uint8 flags, sint16 index, ARCADE_TIME *first, ARCADE_TIME *second, const uint32 *lap_times, sint16 threshold, uint32 extra);
uint32 reward_panel_run(uint32 mode, sint32 rank, uint32 amount, uint32 balance, uint32 flags);
sint32 race_rank_print(const char *label);
sint32 race_ranks_reset(void);
sint32 race_rank_reorder(void);

uint32 license_completion_masks(void);

uint32 menu_text_layout(uint32 index, uint32 draw, uint32 y, uint8 *ordering);
uint32 menu_text_panel_draw(uint8 *ordering, uint32 index);

uint32 menu_panel_background_draw(uint8 *ordering);
sint32 menu_heading_draw(uint8 *ordering);
sint32 menu_status_draw(uint8 *ordering);
uint32 menu_result_footer_draw(uint8 *ordering);
uint32 menu_button_draw(uint8 *ordering, uint32 color, const char *text, const sint16 corners[4], uint32 x);
uint32 packet_line_segment(uint8 *ordering, const sint16 endpoints[4], uint32 color);

uint32 menu_request_draw(uint8 *ordering, const char *first_text, const char *second_text, uint32 request);
uint32 menu_scroll_tick(void);
uint32 menu_request_phase_tick(void);
uint32 menu_scroll_limit(uint32 request);
uint32 menu_request_pulse_color_calculate(uint32 flags);

uint32 save_payload_read(const PROFILE_FILE *source);
uint32 save_payload_write(PROFILE_FILE *destination);
uint32 race_time_notice(uint32 unused0, uint32 unused1, uint32 unused2, uint32 time);
uint32 race_result_hints_draw(uint8 *ordering, const char *first_text, const char *second_text);
uint32 race_choice_initialize(void);

uint32 menu_result_mode5_run(uint8 flags, sint16 index, uint32 unused, uint32 alternate, DRIVER_TIME *record, const uint32 *lap_times, sint16 threshold, uint32 extra, uint8 panel);
uint32 menu_reward_title_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 palette, sint32 intensity, sint32 elapsed);
uint32 menu_grouped_decimal(sint32 value, char *destination);
sint32 menu_fixed_text_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 font);

uint32 menu_fixed_text_width_measure(sint32 font, const char *text);
uint32 menu_reward_amount_draw(uint8 *ordering, sint32 x, sint32 y, sint32 palette, sint32 intensity, uint32 amount, sint32 span, sint32 row_y, sint32 elapsed);

uint32 menu_reward_initialize(void);
uint32 menu_prize_draw(uint8 *ordering, sint32 x, sint32 y, uint32 unused, sint32 intensity);
uint32 menu_prize_initialize(void);
uint32 menu_pose_initialize(MENU_MODEL_POSE *pose);
uint32 menu_gradient_draw(uint8 *ordering, sint32 x, sint32 y, sint32 width, sint32 height, sint32 intensity, uint8 r0, uint8 g0, uint8 b0, uint8 r1, uint8 g1, uint8 b1);
uint32 packet_gouraud_quad(uint8 *ordering, const uint32 coordinates[4], const uint32 colors[4]);

uint32 event_competitor_complete(sint32 competitor);
uint32 event_special_complete_count_get(void);
uint32 event_all_medals_two(void);
sint32 menu_stack_pop(void);
void menu_stack_replace(RACE_PAGE *descriptor);

uint32 menu_font_prepare(void);
uint32 menu_caption_plain_draw(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 menu_caption_mixed_draw(uint8 *ordering, sint32 x, sint32 y, const char *text);
uint32 event_all_medals_four(void);

uint32 menu_caption_width_measure(const char *text);
uint32 menu_caption_enable(void);

uint32 menu_option_selector_initialize(void);
uint32 menu_option_background_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);

uint32 menu_option_column_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, const MENU_LAYOUT_ROWS *list, const ARCADE_TIME *resources, const char *const *names, uint32 highlight);
uint32 menu_option_columns_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);
uint32 menu_option_entry_draw(uint8 *ordering, sint32 selection, sint32 maximum, sint32 x, sint32 y, uint32 brightness, const char *name, uint32 value, sint32 extra, uint32 flags, uint32 full_height);

void menu_parameter_selector_reset(MENU_LIST *selector);
uint32 menu_option_columns_initialize(void);

uint32 menu_option_list_tick(void);
uint32 menu_option_list_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);
uint32 menu_selector_layout(VERTICAL_MENU *selector);

uint32 menu_option_list_initialize(void);
uint32 menu_option_detail_tick(void);
uint32 menu_option_detail_entry_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, const DRIVER_TIME *entry, const char *caption, sint32 palette);

uint32 menu_option_detail_column_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selected, const DRIVER_TIME (*resources)[2], uint32 highlight);
uint32 menu_option_detail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);

uint32 menu_option_detail_initialize(void);
uint32 menu_quick_options_initialize(void);

uint32 menu_selector_1c20_initialize(void);
uint32 menu_selector_1ca8_initialize(void);
uint32 menu_selector_1d4c_initialize(void);
uint32 menu_selector_1da8_initialize(void);
uint32 menu_selector_1e28_initialize(void);

sint32 alternate_trial_mode8_continue(uint8 disabled);
sint32 trial_mode4_continue(uint8 disabled);
sint32 trial_mode4_course_options(void);
sint32 menu_end_title_transition_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 palette, sint32 intensity);

uint32 menu_license_name_tick(void);
uint32 menu_license_name_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);
uint32 menu_license_name_initialize(void);

uint32 menu_license_award_tick(void);
uint32 menu_license_award_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);
uint32 menu_license_award_draw_carried(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity, sint32 group, uint32 phase);

uint32 menu_event_options_tick(void);
uint32 menu_event_options_initialize(void);
uint32 menu_asset_release(void);
/* TODO Bind original 800408A4 record request through the authorized save boundary */

uint32 menu_event_results_tick(void);
uint32 menu_event_results_column_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, const MENU_LAYOUT_ROWS *list, const DRIVER_TIME *resources);
uint32 menu_event_results_draw(uint8 *ordering, sint32 x, sint32 y, sint32 unused, sint32 intensity);
uint32 menu_event_results_initialize(void);

uint32 resource_entry_decode(const ARCHIVE_TABLE *resource, uint32 index, void *destination, uint32 capacity);
uint32 pit_menu_textures_load(void);
sint32 pit_menu_run(sint32 state);

uint32 menu_effect_fade_begin(void);
uint32 menu_text_cells_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 cell_width, sint32 font);
uint32 packet_flat_triangle_draw(uint8 *ordering, const uint32 coordinates[3], uint32 color);

uint32 race_specification_summary(CAR_SPECIFICATION *specification, GEAR_SUMMARY *values, ENGINE_SUMMARY *detail);
uint32 race_engine_curve_summary(const ENGINE_PARAMETERS *curve, ENGINE_SUMMARY *detail);
uint32 race_transmission_summary(const GEARBOX *transmission, const ENGINE_PARAMETERS *curve, GEAR_SUMMARY *values);

uint32 packet_triangle_up(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 packet_triangle_down(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 packet_triangle_right(uint8 *ordering, sint32 x, sint32 y, uint32 color);
uint32 packet_triangle_left(uint8 *ordering, sint32 x, sint32 y, uint32 color);

sint32 menu_name_field_draw(uint8 *ordering, const NAME_EDITOR *request, sint32 x, sint32 y, sint32 intensity);

sint32 menu_scene_model_draw(uint8 *ordering, sint16 x, sint16 y, sint16 camera_y, sint16 camera_x, sint16 camera_z, sint16 model_y, sint16 model_x, sint16 model_z, uint32 position_x, uint32 position_y, uint32 position_z, uint32 offset_y, const CAR_GEOMETRY *model, uint32 unused, uint16 palette, uint32 command, uint16 page, sint16 projection, uint16 scale_x, uint16 scale_y);

typedef uint32 (*MENU_DRAW_CALLBACK)(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 menu_draw_callback_invoke(MENU_DRAW_CALLBACK callback, uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 menu_caption_style(sint32 intensity);
uint32 menu_one_line_caption_draw(uint8 *ordering, sint32 x, sint32 y, const char *text, sint32 intensity);

uint32 menu_selection_peak_update(PIT_PEAKS *state, const GEAR_SUMMARY *values, const ENGINE_SUMMARY *detail);
uint32 menu_parts_parameters_apply(uint32 category);

uint32 menu_selection_peak_reset(PIT_PEAKS *state);

uint32 parts_rear_stabilizer_apply(void);
uint32 parts_clutch_apply(void);

sint32 parts_parameter_level(sint32 minimum, sint32 maximum, sint32 value, sint32 count);

sint32 parts_parameter_value(sint32 minimum, sint32 maximum, sint32 level, sint32 count);
sint32 parts_kind(uint32 category, uint32 selection);
uint32 parts_suspension_options_initialize(void);

uint32 parts_front_stabilizer_options_for_category(sint32 category);
uint32 parts_rear_stabilizer_options_initialize(void);
uint32 parts_brake_options_for_category(sint32 category);
uint32 parts_turbo_options_initialize(void);

uint32 parts_spring_ranges_initialize(void);
uint32 parts_ride_height_ranges_initialize(void);
uint32 parts_damper_ranges_initialize(void);
uint32 parts_turbo_range_initialize(void);
uint32 parts_gear_ranges_initialize(void);

uint32 parts_transmission_options_finish(uint32 flags);
uint32 parts_transmission_options_initialize(void);
uint32 parts_clutch_options_initialize(void);
sint32 parts_all_options_initialize(void);

uint32 parts_camber_apply(void);
uint32 parts_stabilizer_levels_apply(void);

uint32 parts_brake_levels_apply(void);
uint32 parts_turbo_selection_apply(void);
uint32 parts_turbo_value_apply(CAR_SETUP *context, uint32 value);
uint32 parts_gear_values_apply(void);
uint32 parts_clutch_values_apply(void);
uint32 parts_options_select(sint32 group, sint32 selection);

uint32 parts_options_apply(sint32 group, sint32 selection);

sint32 parts_field_input(PIT_SELECTOR *selector, const PAD_STATE *input);
sint32 parts_settings_bind(void);
uint32 parts_icon_draw(uint8 *ordering, uint16 x, sint32 y, uint32 icon, uint32 color);
uint32 parts_number_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 value, sint32 decimals, uint32 suffix);
uint32 parts_caption_draw(uint8 *ordering, const char *text, sint32 x, sint32 y, sint32 intensity);
uint32 parts_menu_initialize(void);
PIT_DROPDOWN *parts_category_descriptor(sint32 category);
sint32 parts_menu_input(void);
sint32 menu_category_input(PIT_CATEGORIES *selector, const PAD_STATE *input);
void menu_dropdown_reset(PIT_DROPDOWN *descriptor);
sint32 menu_dropdown_input(PIT_DROPDOWN *descriptor, const PAD_STATE *input);
void menu_category_reset(PIT_CATEGORIES *selector);
uint32 parts_change_initialize(void);
uint32 parts_availability_draw(uint8 *ordering, sint32 x, sint32 y, uint32 flags);
uint32 parts_preview_draw(uint8 *ordering, sint32 x, sint32 y, sint32 selection_style, sint32 intensity);
uint32 parts_detail_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, const PIT_PEAKS *peaks, const ENGINE_SUMMARY *summary, sint32 text_intensity, sint32 first_x, sint32 first_y, sint32 second_x, sint32 second_y, uint32 first_flags, uint32 second_flags);
uint32 parts_gearing_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, sint32 graph_x, sint32 graph_y);
uint32 parts_fields_draw(uint8 *ordering, PIT_SELECTOR *selector, sint32 x, sint32 y, sint32 selection_style, sint32 intensity);
void parts_field_selector_reset(PIT_SELECTOR *selector);
uint32 parts_preview_initialize(void);
uint32 parts_overlay_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 parts_field_draw(uint8 *ordering, const PIT_FIELD *field, sint32 x, sint32 y, sint32 intensity, uint32 selected);
uint32 parts_graph_line_draw(uint8 *ordering, sint32 x, sint32 y, sint32 first_x, sint32 first_y, sint32 second_x, sint32 second_y, const sint16 scale[4], sint32 palette, sint32 intensity);
uint32 race_gearing_summary(CAR_SPECIFICATION *specification, GEAR_SUMMARY *values);
void parts_graph_curve(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 segments, const uint16 *x_values, const uint16 *y_values, const sint16 scale[4], sint32 palette);
uint32 parts_peak_label(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, uint32 rpm, const char *value_text, const char *unit, sint32 palette, const char *title);
uint32 saved_setting_restore(const SAVED_SETUP *entries, sint32 index);
uint32 settings_checksum_publish(SETTINGS_FILE *data);
sint32 settings_checksum_validate(const SETTINGS_FILE *data);
uint32 parts_category_names_update(sint32 group);
uint32 parts_all_names_update(void);
uint32 parts_record_matches_car(uint32 car, uint32 category, uint32 selection);
const uint8 *parts_inventory_flags_get(uint32 category, const CAREER *career);
uint32 parts_available_build(VERTICAL_ROW *descriptors, sint32 count, uint32 category);
uint32 parts_available_build_context(VERTICAL_ROW *descriptors, sint32 count, uint32 category, const CAR_SETUP *context);
uint32 menu_settings_mask_context(const PART_OPTION *table, sint32 count, const CAR_SETUP *context);
void race_settings_triplet_set(uint32 preset);
void race_controls_hud_clear(VEHICLE_DYNAMICS *car);
sint32 race_route_fraction(sint32 time, sint32 *mode);
sint32 race_ai_mode3(uint32 mode);
sint32 race_ai_mode4(uint32 mode);
uint32 menu_dropdown_row_style(uint32 flags, sint32 intensity);
uint32 menu_dropdown_pair_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border, sint32 intensity);
uint32 menu_dropdown_number_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border, sint32 intensity);
uint32 menu_dropdown_list_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border, sint32 intensity);
uint32 menu_dropdown_text_row(uint8 *ordering, const PIT_ROW *record, sint32 x, sint32 y, uint32 border);
uint32 menu_dropdown_draw(uint8 *ordering, const PIT_DROPDOWN *selector, sint32 x, sint32 y, sint32 selection_style, sint32 intensity, uint32 active);
uint32 menu_category_draw(uint8 *ordering, PIT_CATEGORIES *selector, sint32 x, sint32 y, sint32 selection_style, sint32 intensity, uint32 active);
/* TODO Bind guest finalizer tokens to native void callbacks */
/* TODO Bind BIOS A0:06 Exit at the native integration boundary */
sint32 record_count_get(void);
CAR_SETUP *record_address(sint32 index);
sint32 record_counters_decrement(void);
sint32 record_counters_increment(void);
sint32 angle_wrap(sint32 angle);
sint32 angle_difference(sint32 first, sint32 second);
uint32 cursor_snap(uint32 index);
uint32 cursor_target(uint32 index);
sint32 cursor_position(sint32 x, sint32 y);
sint32 cursor_nearest(sint32 x, sint32 y);
uint32 cursor_step(void);
void list_initialize(MENU_ITEMS *list);
void list_clear(MENU_ITEMS *list);
uint32 list_append(MENU_ITEMS *list, MENU_ITEM *node);
MENU_ITEM *list_node_allocate(void);
sint32 cursor_move(uint32 direction);
const PART_SECTION *resource_group(uint32 index);
sint32 catalog_record_count_get(void);
const CAR_SETUP *catalog_record_address(sint32 index);
sint32 catalog_nodes_build(void);
sint32 record_nodes_build(uint8 kind);
uint32 offer_nodes_build(sint8 group, uint8 kind);
uint32 model_nodes_build(sint8 make, uint8 kind, sint8 group, uint32 flags);
sint32 offer_period(void);
sint32 days_get(void);
void offer_archive_bind(void);
const MENU_OFFERS *offer_period_table(sint32 period);
const MENU_OFFERS *offer_group_table(sint8 group, const MENU_OFFERS *offers);
uint32 car_nodes_build(sint8 make, uint32 kind);
const MENU_ITEM *list_node_snapshot(const MENU_ITEMS *list, uint32 index);
MENU_ITEMS *primary_list(void);
void days_set(uint32 days);
uint32 days_add(uint32 amount);
void lists_initialize(void);
sint32 current_record_index(void);
uint32 part_nodes_build(uint32 group);
void current_record_set(sint16 index);
void credits_set(uint32 credits);
uint32 player_state_initialize(void);
void lists_clear(void);
uint32 part_list_build(uint32 group, uint32 append);
const CAR_INFO *resource_archive(void);
sint32 garage_add(const MENU_ITEM *node, uint8 color);
sint32 garage_remove(sint32 index);
uint32 garage_price(sint32 index);
uint32 car_list_rebuild(sint8 make, sint8 kind);
void list_build_finish(void);
uint32 car_detail_open(uint32 index);
uint32 car_category_open(uint32 state);
void parts_mark_owned(const CAR_SETUP *record);

typedef struct
{
    sint16 left, right;
    uint16 pitch, start, adsr1, adsr2, duration;
    uint8 priority, flags;
} MENU_VOICE_PARAMS;

typedef struct
{
    uint8 type, active, keyed, priority, state, dirty, pending, stop;
    sint16 left, right;
    uint16 pitch, start, adsr1, adsr2;
    sint8 *owner;
    uint32 elapsed, length, cursor;
    uint8 reverb;
} MENU_VOICE;

typedef struct
{
    MENU_VOICE voices[24];
    uint32 enabled, ticks;
    uint16 rate, step;
    uint8 last, reverb, update_reverb;
} MENU_MIXER;

typedef struct
{
    uint16 remaining;
    sint16 increment, carry, remainder, frames, accumulator;
} MENU_FADE;

typedef struct
{
    uint16 gain;
    uint32 tempo;
    MENU_READER channels[16];
} SEQUENCE_SOURCE;

typedef struct
{
    MENU_READER stream;
    uint32 elapsed;
    uint16 level, volume;
    sint16 bend;
    uint8 pan, program;
    sint8 depth;
    const uint8 *loop[4];
    uint8 repeats[4];
} MENU_CHANNEL;

typedef struct MENU_SEQUENCE MENU_SEQUENCE;

struct MENU_SEQUENCE
{
    MENU_SEQUENCE *next;
    const SOUND_BANK *bank;
    uint16 gain, volume;
    uint32 tempo, elapsed, period, step;
    MENU_FADE fade;
    MENU_CHANNEL channels[16];
};

typedef struct
{
    MENU_SEQUENCE *owner;
    MENU_CHANNEL *channel;
    const SOUND_PROGRAM *program;
    const SOUND_SAMPLE *sample;
    uint32 due;
    uint16 volume;
    sint16 bend;
    uint8 key, velocity, pan;
    sint8 handle;
} MENU_NOTE;

typedef struct
{
    MENU_SEQUENCE *head;
    MENU_NOTE notes[25];
    MENU_FADE fade;
    uint16 rate, volume;
    uint8 last, initialized;
} MENU_SEQUENCER;

extern MENU_SEQUENCER menu_sequencer;

typedef struct
{
    MENU_SEQUENCE sequence;
    SOUND_BANK bank;
    sint32 track;
    uint16 level, effects;
} MENU_AUDIO;

extern MENU_MIXER menu_mixer;
extern MENU_AUDIO menu_audio;
extern SOUND_BANK arcade_music_bank;
extern uint8 arcade_sequence_data[11747];
void arcade_sequence_load(void);
extern const uint16 menu_reverb_work[10];
extern const uint16 menu_reverb_settings[10][32];
uint32 sound_effect(sint32 effect);
uint32 sound_settings_apply(void);
void sound_workspaces_clear(void);
sint32 sample_play(const SOUND_SAMPLE *sample, sint8 *handle, sint32 note, sint32 volume, sint32 pan);
void sound_music_volume_set(uint16 volume);
/* Pending original GTMENU 8002FF7C, 8002FFCC and 8003004C */
void voice_pan(MENU_VOICE_PARAMS *parameters, sint32 volume, sint32 pan);
uint32 voice_pitch(uint32 note, uint32 reference);
sint32 voice_start(sint8 *handle, const MENU_VOICE_PARAMS *parameters);
sint32 voice_allocate(uint32 priority);
void voice_configure(uint32 index, const MENU_VOICE_PARAMS *parameters);
void voice_stop(sint8 *handle);
void voice_detach(sint8 *handle);
void voice_pitch_set(sint8 *handle, uint16 pitch);
void voice_volume_set(sint8 *handle, const MENU_VOICE_PARAMS *parameters);
void menu_sound_bank_load(const char *name);
uint32 music_select(sint32 track);
uint32 music_start(void);
void music_stop(void);
uint32 music_fade_in(sint32 milliseconds);
uint32 sound_tick_register(void);
void sound_tick(void);
MENU_DATA instrument_bank_decode(SOUND_BANK *bank, const MENU_DATA *image, uint32 sample_address);
void sound_samples_upload(uint32 sample_address, const uint8 *data, uint32 bytes);
/* retained sequence relocation and initialization declarations */
SEQUENCE_SOURCE sequence_relocate(MENU_READER archive, uint32 index);
void sequence_initialize(MENU_SEQUENCE *sequence, const SEQUENCE_SOURCE *data, const SOUND_BANK *bank);
/* Pending original GTMENU 8002FCE4, 8002FE54 and 8002FEDC */
void sequence_start(MENU_SEQUENCE *sequence);
uint32 sequence_fade(MENU_SEQUENCE *sequence, uint16 target, sint32 milliseconds);
void sequence_stop(MENU_SEQUENCE *sequence);
/* Frame callback registration and sound updates */
void voices_update(void);
void voices_initialize(void);
void voices_commit(void);
void sequence_note_start(MENU_SEQUENCE *sequence, MENU_CHANNEL *track, sint32 note, uint32 velocity, uint32 delay);
void sequences_update(void);
void sequence_tracks_update(MENU_SEQUENCE *sequence);
sint32 sequence_fade_step(MENU_FADE *state);
void sequence_notes_update(void);
void sequences_initialize(void);
uint32 reverb_preset_set(uint8 preset, uint32 delay, sint32 feedback);
uint32 reverb_enable(uint32 enabled);
uint32 reverb_depth_set(sint16 left, sint16 right);
void voices_shutdown(void);
void voices_stop_all(void);
void sequence_unlink(MENU_SEQUENCE *sequence);
void sequence_link(MENU_SEQUENCE *sequence);
sint32 sequence_fade_initialize(MENU_FADE *state, uint32 current, uint32 target, sint32 milliseconds);
sint32 sound_master_fade(uint16 target, sint32 milliseconds);
sint32 menu_car_record_find(const char *name, uint32 section, uint32 require_alternate);
sint32 menu_car_record_find_variant(const char *name, uint32 section);
void menu_car_config_copy(CAR_SPECIFICATION *spec, const uint8 *record);
void menu_car_config_fields(CAR_SPECIFICATION *spec, const uint8 *record, const CONFIG_FIELD *fields);
sint32 range_index(sint32 minimum, sint32 maximum, sint32 value, sint32 count);
uint32 line_packet(uint8 *ordering, const uint32 vertices[2], uint32 color);

typedef struct GLYPH_NODE
{
    struct GLYPH_NODE *branch[2];
    uint16 x, y, code;
} GLYPH_NODE;

typedef struct
{
    PSX_RECT area;
    sint16 x, y, right, bottom, pitch;
    uint16 offset;
    uint32 page, color, colors;
    GLYPH_NODE *root;
    uint32 count;
    GLYPH_NODE nodes[256];
    uint32 pixels[8192];
} TEXT_SURFACE;

extern TEXT_SURFACE arcade_caption, race_caption;
uint32 caption_prepare(TEXT_SURFACE *surface);

void text_surface_upload(TEXT_SURFACE *state);
void spu_shutdown(void);
void race_mixer_reset(void);
void sequence_rate_set(uint16 rate);
void voice_rate_set(sint32 rate);
/* Pending original GTMENU 8002FC58 */
uint32 sequence_volume_apply(MENU_SEQUENCE *sequence);
uint32 credits_get(void);
const uint8 *license_results(sint32 group);
uint32 license_grade(sint32 group);
uint32 license_tests_complete(sint32 group);
uint32 license_entry_unlocked(sint32 entry);
uint32 progress_byte(uint32 index);
void progress_selection_set(uint16 selection);
sint32 save_record_ids_decode(PROFILE_FILE *data);
sint32 save_payload_import(const PROFILE_FILE *data);
uint32 save_payload_export(PROFILE_FILE *data);
uint32 save_payload_valid(const PROFILE_FILE *data);
uint32 loaded_payload_apply(const PROFILE_FILE *data);
uint32 loaded_game_apply(const PROFILE_FILE *data);
/* Native single-save replacement, outside original-body accounting */
sint32 menu_save_execute(uint32 writing);
void resource_archives_clear(void);
const CAR_INFO *resource_archive_load(void);
void resource_archive_release(void);
/* Shared original checksum body retained in batch_1.c */
uint32 model_index_find_by_name(const char *name);
const uint8 *model_from_record_id(uint32 id);
uint32 record_has_parts(const CAR_SETUP *record);
uint32 record_matches_filter(const CAR_SETUP *record, uint32 kind, sint32 value);
uint32 installed_parts_value(const CAR_SETUP *record);
uint32 record_matches_make(const CAR_SETUP *record, sint32 make_index);
uint32 catalog_price(sint32 index);
uint32 catalog_choice_prepare(void);
char *record_display_name_get(const CAR_SETUP *record, char *destination, uint32 capacity);
uint32 catalog_purchase_commit(void);
uint32 transmission_build(const CAR_SPECIFICATION *specification, MENU_TRANSMISSION *transmission, const MENU_ENGINE *curve);
uint32 transmission_summary(const MENU_TRANSMISSION *transmission, const MENU_ENGINE *curve, GEAR_SUMMARY *values);
uint32 specification_gears(CAR_SPECIFICATION *specification, GEAR_SUMMARY *values);
uint32 engine_specification_summary(CAR_SPECIFICATION *specification, ENGINE_SUMMARY *detail);
void engine_curve_initialize(CAR_SPECIFICATION *specification, MENU_ENGINE *curve);
uint32 engine_curve_summary(const MENU_ENGINE *curve, ENGINE_SUMMARY *detail);
sint32 curve_evaluate(const MENU_ENGINE *curve, sint32 position);
uint32 engine_boost_initialize(const CAR_SPECIFICATION *specification, MENU_ENGINE *curve);
sint32 engine_boost_curve(const MENU_ENGINE *curve, sint16 first, sint16 second);
sint32 engine_boost_limit(const MENU_ENGINE *curve, sint16 first, sint16 second);
void catalog_parts_mark_owned(const CAR_SETUP *record);
uint8 *owned_parts_category(uint32 category, uint32 index);
uint32 catalog_caption_draw(uint8 *ordering);
uint32 catalog_input(const MENU_EVENT *event);
MENU_WIDGET *catalog_list_create(MENU_RECT rect);
void ui_active_list_set(MENU_WIDGET *node, uint32 secondary);
MENU_WIDGET *ui_active_list(uint32 secondary);
/* GTMENU text and rectangle interfaces */
sint32 menu_text_width_measure(uint32 font, const char *text);
uint32 text_color_set(uint32 rgb);
uint32 text_font_set(sint32 font);
uint32 menu_text_draw(uint8 *ordering, sint32 x, sint16 y, const char *text);
uint32 rectangle_draw(uint8 *ordering, MENU_BOX rectangle, uint32 color);
/* Pending native ABI adapter for original GTMENU 80045698 and its %Ld format */
/* native trade exit and shared trade page transition */
MENU_WIDGET *ui_list_create(MENU_RECT rect, MENU_ITEMS *list, uint8 kind);
uint32 catalog_selection_draw(uint8 *ordering, uint32 selection);
uint32 catalog_buttons_draw(uint8 *ordering);
uint32 catalog_footer_draw(uint8 *ordering);
uint32 loading_banner_draw(uint8 *ordering);
uint32 catalog_mode_draw(uint8 *ordering);
uint32 catalog_draw_event(const MENU_EVENT *event);
uint32 catalog_selection_move(uint32 delta);
uint32 rectangle_pulse(uint8 *ordering, MENU_BOX rectangle, MENU_PULSE *animation);
void rectangle_pulse_reset(void);
uint32 render_reset(void);
uint32 render_mode_set(uint8 mode);
void renderer_reset(void);
/* Pending GTMENU 8004AA20 soft-reset boundary */
void render_environments_bind(void);
void render_display_apply(uint32 alternate);
void render_drawing_apply(uint32 alternate);
uint32 text_surface_reset(void);
uint32 text_surface_initialize(const PSX_RECT *rectangle, PSX_RECT *clut);
uint32 text_surface_state_clear(TEXT_SURFACE *state);
uint32 text_surface_bind(TEXT_SURFACE *state, const PSX_RECT *rectangle);
/* Pending GTMENU 8004B048 boundary to existing LoadImage API */
/* Pending GTMENU 8004AF20 boundary to existing ClearImage API */
uint32 rectangle_shade(uint8 *ordering, MENU_BOX rectangle, uint8 intensity);
uint32 text_centered(uint8 *ordering, MENU_BOX rectangle, uint32 color, const char *text);
uint32 menu_draw_area_set(uint8 *ordering, uint32 offset, uint32 first, uint32 last);
uint32 scene_draw(uint8 *ordering);
uint32 texture_page_draw(uint8 *ordering, uint32 mode);
typedef uint32 (*MENU_MOVE_CALLBACK)(uint32 delta);
typedef uint32 (*MENU_ACTION_CALLBACK)(void);
uint32 input_dispatch(const MENU_EVENT *event, MENU_MOVE_CALLBACK move, MENU_ACTION_CALLBACK accept, MENU_ACTION_CALLBACK cancel);
uint32 input_acknowledge(const MENU_EVENT *event, MENU_ACTION_CALLBACK action);
uint32 catalog_purchase_accept(void);
uint32 catalog_purchase_cancel(void);
uint32 catalog_return_accept(void);
uint32 catalog_message_input(const MENU_EVENT *event);
uint32 part_stage(sint16 index);
sint32 menu_part_install(MENU_PART node);
uint32 part_adjustment_value(MENU_PART node);
const char *category_name_get(sint32 category);
uint32 category_kind(sint32 category);
uint32 category_style(sint32 category);
void part_settings_apply(CAR_SETUP *record, uint32 category, const uint8 *data);
sint32 selected_color_get(void);
const char *part_caption(MENU_PART node, uint32 short_caption);
uint32 record_special_parts_mark(const CAR_SETUP *record);
uint32 record_is_special_model(const CAR_SETUP *record);
/* pending guest-string boundary at GTMENU 80045698 */
sint32 page_category_set(const char *page);
uint32 model_info_page_open(sint32 category);
uint32 model_info_draw(void);
uint32 model_info_close(void);
void model_info_callback_restore(void);
uint8 *menu_ordering_get(void);
sint32 model_info_selection(void);
sint32 model_info_count_get(void);
uint32 price_draw(uint8 *ordering, sint32 x, sint16 y, uint32 alignment, sint64 price);
sint32 power_display_value(uint32 value);
sint32 mass_display_value(sint32 value);
sint32 torque_display_value(sint32 value);
sint32 length_display_value(sint32 value);
sint32 displacement_display_value(sint32 value);
uint32 model_specifications_draw(const MENU_MODEL *model);
uint32 model_detail_frame_draw(void);
uint32 model_detail_activate(void);
void model_detail_event(const MENU_EVENT *event);
uint32 model_logo_reset(void);
uint32 current_car_logo_load(void);
uint32 textured_rectangle_packet(uint8 *ordering, uint32 position, uint32 uv_clut, uint32 size, uint32 color);
uint32 logo_caption_draw(uint8 *ordering, sint16 x, sint16 y, sint32 code);
void model_info_actions_event(const MENU_EVENT *event);
const char *page_back_target(void);
uint32 ui_list_has_entries(uint32 secondary);
uint32 page_transition_prepare(const char *page);
uint32 page_timed_action(void);
uint32 model_preview_draw(uint8 *ordering, sint32 x, sint32 y);
/* Pending guest formatter boundary with one signed integer and one guest string */
uint32 model_color_count_get(uint32 index);
const MODEL_COLORS *color_table_entry(uint32 index);
uint32 model_info_activate(void);
void model_info_event(const MENU_EVENT *event);
uint32 model_info_position_set(MENU_RECT rect);
uint32 model_info_frame_draw(uint8 *ordering);
uint32 model_info_change_available(const char *model);
uint32 color_picker_bounds_set(MENU_BOX rectangle);
uint32 model_has_more_info(const char *model);
/* Pending original GTMENU model-info callees */
void model_color_next(void);
uint32 model_more_open(const CAR_SETUP *record, sint16 category, sint8 mode);
uint32 model_more_restore(void);
uint32 model_more_activate(void);
uint32 model_more_draw(uint8 *ordering);
void model_more_event(const MENU_EVENT *event);
uint32 confirmation_restore(void);
uint32 confirmation_draw(void);
uint32 confirmation_accept(void);
uint32 confirmation_cancel(void);
void confirmation_event(const MENU_EVENT *event);
uint32 confirmation_open(uint32 kind, const char *text, sint16 target, sint8 style);
uint32 special_model_action(const char *action);
uint32 model_code_action(const char *action);
uint32 progress_three_complete(void);
uint32 event_license_check(sint32 kind);
uint32 special_event_check(uint32 kind);
uint32 entry_unavailable_prompt(void);
uint32 championship_entry_check(uint32 kind);
sint32 menu_race_action(const char *action);
/* Pending original GTMENU 800246CC */
PAD_STATE *menu_pad_get(uint32 secondary);
uint32 race_request(uint32 kind, uint32 option, const CAR_SETUP *first_record, const CAR_SETUP *second_record, uint32 selection);
void input_prefix_clear(PAD_STATE *state);
uint32 controller_repeat_initialize(PAD_STATE *state);
uint32 pointer_state_initialize(void);
uint32 resource_names_find(const char *const *names, uint32 count, const char *name);
uint32 proposed_power(void);
uint32 hud_current_car_draw(uint8 *ordering);
uint32 hud_credits_draw(uint8 *ordering);
uint32 hud_days_draw(uint8 *ordering);
uint32 model_spec_open(const CAR_SETUP *record, sint16 category, sint8 mode);
uint32 model_change_prepare(void);
uint32 ui_default_activate(void);
uint32 race_info_open(sint16 category);
uint32 model_info_angle_add(uint32 delta);
uint32 model_info_open_node(const MENU_ITEM *node, sint32 category);
uint32 model_info_open_id(uint16 id, sint32 category);
void model_info_selection_set(sint16 selection);
const MODEL_COLORS *model_color_table(uint32 index);
sint32 model_color_index(uint32 code, const MODEL_COLORS *table);
sint32 model_color_code(uint32 index, const MODEL_COLORS *table);
const char *model_color_name_get(uint32 id, sint8 code);
void settings_from_record(CAR_SPECIFICATION *spec, const CAR_SETUP *setup);
uint32 model_stats_build(CAR_SPECIFICATION *specification, ENGINE_SUMMARY *detail);
uint32 model_info_bind(const char *model, MENU_RECT rect, uint32 mode);
void preview_control_set(uint32 mode);
uint32 model_preview_load(uint32 model);
uint32 model_logo_load(const char *model);
uint32 current_car_preview_bind(MENU_RECT rect);
uint32 installed_parts_draw(const CAR_SETUP *record);
/* The third original argument is forwarded to an unused loader argument */
uint32 model_preview_bind(const char *model, uint32 mode);
uint32 model_info_open_garage(sint32 index, sint16 category);
uint32 model_purchase_commit(void);
MENU_WIDGET *garage_widget_create(MENU_RECT rect);
uint32 ui_child_list_event(uint8 *ordering, const MENU_CONTROL *owner);
uint32 ui_selection_mode_set(uint32 mode);
uint32 ui_selection_restore(void);
MENU_WIDGET *current_car_widget_create(MENU_RECT rect);
void ui_selection_set(uint32 secondary, sint16 selection);
void menu_texture_load(const char *name, uint32 clut_position, uint32 pixel_position);
void music_resources_initialize(void);
void resource_names_index(const char **names, uint32 count, uint32 section);
/* Pending original GTMENU 80032244 */
void menu_tim_upload(MENU_READER *reader, uint32 clut_position, uint32 pixel_position);
void menu_tim_block_upload(MENU_READER *reader, uint32 position);
void page_resources_initialize(void);
void system_textures_load(void);
uint32 pointer_pulse_draw(uint8 *ordering, uint16 x, uint16 y);
void secondary_input_enable(uint32 enabled);
uint32 controller_is_mouse(uint32 port);
uint32 input_delay_reset(void);
uint32 controller_event_dispatch(const PAD_STATE *input, uint32 secondary);
uint32 pointer_hover_update(void);
const char *pointer_widget_at(sint16 x, sint16 y);
void pointer_frame_draw(uint8 *ordering, sint16 x, sint16 y, uint32 pointer, uint32 enabled);
void pointer_history_store(uint32 x, uint32 y, uint32 alternate);
void pointer_visibility_set(uint32 enabled, uint32 preserve);
uint32 page_command_set(const char *command);
void page_command_clear(void);
uint32 page_style_reset(void);
void menu_targets_prepare(void);

typedef struct
{
    uint16 width, height;
} MENU_FONT_SIZE;

typedef struct
{
    uint16 input_delay;
    uint16 timer;
    uint16 previous;
    uint16 style;
    uint16 category;
    uint16 kind;
    uint16 pointer_width;
    uint16 pointer_height;
    uint16 clip_width;
    uint16 clip_height;
    MENU_FONT_SIZE previous_font;
    uint32 exit_flags;
} MENU_PAGE;

extern MENU_PAGE menu_page;

typedef struct
{
    uint16 ordering_count;
    uint16 width;
    uint16 height;
    uint16 clip_width;
    uint16 clip_height;
    uint16 left;
    uint16 right;
    uint16 top;
    uint16 bottom;
    uint16 line_spacing;
    uint16 glyph_offset;
    uint16 rule_height;
    uint16 border;
    uint16 padding;
    uint16 spacing;
    uint16 pointer_width;
    uint16 pointer_height;
    uint32 input_delay;
    uint32 primitive_count;
    MENU_FONT_SIZE fonts[6];
    const char *cursor_file, *shortcut_file;
    uint32 background_clut, background_pixels;
    uint32 image_clut, image_pixels;
    sint32 image_height;
    PSX_RECT text_area, text_clut;
} MENU_DEFAULTS;

extern MENU_DEFAULTS menu_defaults;

typedef struct
{
    uint16 x;
    uint16 y;
    uint16 font_width;
    uint16 font_height;
    uint16 line_spacing;
    uint16 left;
    uint16 right;
    uint16 top;
    uint16 bottom;
    uint16 float_x;
    uint16 float_bottom;
    uint16 texture_u;
    uint16 texture_v;
    uint16 image_extent;
    uint16 columns;
    uint16 rows;
    uint32 table_position;
    uint32 flags;
    uint32 body_flag8_color;
    uint32 link_color;
    uint32 body_flag32_color;
    uint32 text_color;
    uint32 color;
    uint32 background;
    uint32 hitboxes_ready;
    uint32 glyph_offset;
    uint32 clut_page;
} MENU_LAYOUT;

extern MENU_LAYOUT menu_layout;

/* Pending original GTMENU text layout helpers */
uint32 layout_glyph_draw(uint16 code, uint8 *ordering, uint32 position, uint32 size, uint32 shade);
uint32 *text_surface_acquire(TEXT_SURFACE *context, uint16 code, uint32 *x_out, uint32 *y_out);
uint32 caption_glyph_resample(uint8 *pixels, const uint8 *bitmap, sint32 pitch);
/* Pending original GTMENU image upload and packet helpers */
uint32 polygon_draw(uint8 *ordering, const uint32 *vertices, sint32 count, uint32 color);
uint32 background_tile_draw(uint8 *ordering, uint32 tile, uint32 position, uint32 size);
void background_mode_set(uint8 mode);
void archive_image_upload(const ARCHIVE_TABLE *archive, uint32 index, uint16 x, uint16 y, uint16 width, uint16 height);
void background_archive_load(const char *name, uint32 clut, uint32 pixels);
uint32 menu_background_draw(uint32 vertical_offset);
uint8 *menu_background_ordering(void);
void navigation_owners_release(void);
void navigation_owner_release(MENU_ACTION *owner);
void page_action_parse(MENU_READER *reader);
uint16 stream_u16_read(MENU_READER *reader);
uint16 stream_size_read(MENU_READER *reader);
void stream_string_read(MENU_READER *reader, char *output, uint32 capacity);
void layout_mode_record(const char *name, uint32 mode, MENU_BOX bounds);
void layout_mode_append(MENU_ACTION *owner, MENU_TARGET *record);
uint32 layout_mode_contains(const MENU_TARGET *record, uint32 origin, sint16 x, sint16 y);
void page_body_parse(MENU_READER *reader);
void body_background_image_create(const char *name);
void page_action_text_parse(MENU_READER *reader, uint32 closing);
void named_action_create(const char *name);
void named_action_insert(MENU_ACTION *entry);
uint32 pointer_delay_reset(void);
void garage_callback_reset(void);
sint32 record_pointer_index(const CAR_SETUP *record);
uint32 sell_price_draw(uint8 *ordering);
uint32 used_sell_activate(void);
void used_sell_event(const MENU_EVENT *event);
uint32 used_sell_begin(uint32 previous_page);
uint32 used_sell_commit(void);
uint32 map_return(void);
uint32 car_wash_activate(void);
uint32 car_wash_draw(uint8 *ordering);
void car_wash_event(const MENU_EVENT *event);
void car_wash_begin(void);
uint16 font_code_encode(uint16 code);
uint32 race_info_return(void);
void race_info_callback_restore(void);
uint32 race_info_activate(void);
uint32 race_info_draw(uint8 *ordering);
void race_info_event(const MENU_EVENT *event);
sint32 ui_selection_active(void);
/* Pending original GTMENU pointer VRAM copy helpers */
uint32 pointer_background_capture(uint8 *ordering, sint16 x, sint16 y, sint32 field);
uint32 pointer_background_restore(uint8 *ordering, sint16 x, sint16 y, sint32 field);
/* Pending original GTMENU glyph quad dependencies */
uint32 font_quad16_draw(TEXT_SURFACE *state, uint16 code, uint8 *ordering, uint32 position, uint32 size);
uint32 caption_glyph_draw(TEXT_SURFACE *state, uint8 **cursor, uint16 code, uint8 *ordering, uint32 position, uint32 size);
uint32 menu_initialize(void);
void ordering_draw_current(void);
uint32 menu_frame_loop(void);
void menu_state_reset(void);
void page_runtime_release(void);
void hitboxes_disable(void);
uint32 press_button_draw(uint8 *ordering);
uint32 letterbox_draw(uint8 *ordering);
uint32 frames_flush(void);
/* Pending original GTMENU initialization and frame dependencies */
uint32 input_initialize(void);
void navigation_initialize(void);
void input_update(void);
void layout_initialize(void);
TEXT_SURFACE *text_surface_address_get(void);
uint32 hitboxes_defaults_initialize(void);
void hitboxes_bind(uint32 count);
uint32 input_direction(uint32 buttons);
sint32 pointer_center_hitbox(uint32 index);
sint32 pointer_position_set(sint16 x, sint16 y);
void configuration_defaults_initialize(void);
MENU_READER page_resource_load(const char *name, uint8 *buffer, uint32 capacity);
uint32 archive_entry_unpack(const ARCHIVE_TABLE *archive, uint32 index, uint8 *output, uint32 capacity);
uint32 hitboxes_build(void);
MENU_CONTROL *navigation_node_create(uint32 kind, MENU_RECT rect);
uint32 page_action_code(const char *page);
void page_widgets_draw(uint8 *ordering);
MENU_WIDGET *page_widget_create(const MENU_CONTROL *description);
MENU_WIDGET *simple_list_widget_create(MENU_RECT rect);
MENU_RECT circle_bounds(uint32 packed_center, uint32 radius);
/* Pending original GTMENU hitbox and page helpers */
uint32 layout_rect_count_get(void);
uint32 page_footer_draw(uint8 *ordering);
uint32 page_hint_draw(uint8 *ordering, uint32 mode);
uint32 license_panel_pulse_draw(uint8 *ordering);
void page_cursor_draw(uint8 *ordering);
void progress_badge_draw(uint8 *ordering, sint16 x, sint16 y, sint32 progress);
void progress_panel_draw(uint8 *ordering);
uint32 time_format(char *destination, uint32 milliseconds);
/* Pending typed formatter boundary for GTMENU 80045698 */
void navigation_append(uint32 kind, MENU_RECT rect);
void page_widgets_initialize(void);
void navigation_bind_pair(MENU_WIDGET *first, MENU_WIDGET *second, MENU_RECT first_rectangle, MENU_RECT second_rectangle);
void navigation_bind_trade(MENU_WIDGET *child, MENU_RECT rect);
void navigation_nodes_clear(void);
uint32 navigation_select_point(uint16 x, uint32 y);
void navigation_selection_set(MENU_CONTROL *node);
MENU_CONTROL *navigation_selection(void);
uint32 rectangle_contains_point(MENU_RECT rect, sint16 x, sint16 y);
uint32 navigation_input(const MENU_EVENT *event);
void car_spec_filter_set(uint8 enabled);
void hifi_filter_set(uint8 enabled);
uint32 triangle_wave(uint32 phase);
uint32 text_centered_at_y(uint8 *ordering, MENU_BOX rectangle, sint16 y, uint32 color, const char *text);
uint32 two_choices_draw(uint32 selected, uint8 *ordering, MENU_BOX first_rectangle, MENU_BOX second_rectangle, const char *first_text, const char *second_text, uint32 phase);
uint32 rectangle_outline_draw(uint8 *ordering, MENU_BOX rectangle, uint32 color);
uint32 font_line_height_get(uint32 font);
uint32 text_fixed_width_measure(sint32 font, const char *text);
uint32 text_comma_width_measure(sint32 font, const char *text);
sint32 glyph_run_width_measure(const char *text, uint32 length);
uint32 text_draw_mode(uint8 *ordering);
uint8 *text_cursor_draw_mode(uint8 *ordering);
uint32 text_cursor_begin(uint8 *ordering, sint16 x, sint16 y);
uint32 glyph_draw_fixed(uint8 character);
uint32 glyph_draw_numeric(uint8 character);
uint32 fonts_initialize(uint32 texture_page);
sint32 decimal_group(char *destination, const char *source);
/* Pending original GTMENU 80032678 */
uint32 font_texture_initialize(FONT_STATE *state, uint32 texture_page);
uint32 fullscreen_present(void);
uint32 fullscreen_clip(uint8 *ordering);
uint32 clip_rectangle(uint8 *ordering, MENU_RECT rect);
/* Pending original GTMENU 80024AE8 and 800327DC */
uint32 display_buffers_clear(sint32 mode);
void car_info_color_toggle(void);
sint32 current_car_preview_initialize(void);
void parts_price_placeholders_draw(uint8 *ordering, uint16 category, uint16 x, uint16 y);
uint32 parts_purchase_commit(void);
void selected_part_equip(CAR_SETUP *record);
/* Pending guest formatter boundary with one signed integer */
uint32 parts_purchase_open(void);
uint32 available_parts_initialize(void);
uint32 car_power_get(void);
uint32 parts_baseline_update(const CAR_SETUP *record);
uint32 *ordering_arrays_allocate(uint32 count);
uint32 *primitive_arrays_allocate(uint32 count);
uint32 render_lists_initialize(uint32 ordering_count, uint32 primitive_count);
void render_lists_release(void);
uint8 *secondary_ordering(void);
void primitive_arrays_bind(uint32 *storage, uint32 count);
uint32 ordering_arrays_bind(uint32 *storage, uint32 count);
uint32 render_list_insert(ORDERING_LAYER *node);
void render_list_remove(ORDERING_LAYER *node);
void render_pool_initialize(uint32 *storage, uint32 capacity);
void render_lists_partition(void);
/* pending original GTMENU 80032A24 and 800329EC */
void model_groups_load(const char *path, const ARCHIVE_TABLE *table, uint32 model, uint32 count);
void model_record_indices(uint32 count);
sint32 menu_car_count_get(void);
const char *menu_car_name_get(uint32 index);
uint32 ordering_slot_clear(uint32 slot);
void model_resource_tables_bind(uint32 count);
uint32 model_preview_frame_draw(void);
sint32 preview_geometry_transform(const CAR_GEOMETRY *bundle, uint32 mode);
sint32 menu_model_range_index(const CAR_GEOMETRY *bundle, const uint32 vector[3], sint32 extent);
uint32 preview_geometry_draw(const CAR_GEOMETRY *model, sint16 roll, sint16 yaw, sint16 pitch);
sint32 preview_wheel_matrix_scale(sint32 scale);
uint32 preview_wheel_position_set(uint32 x, uint32 y, uint32 z);
uint32 preview_wheel_draw(sint32 radius, uint32 detail);
void preview_mesh_draw(const CAR_SHADOW *shadow);
uint32 model_color_previous(uint32 model);
void model_preview_pitch_set(sint16 pitch);
uint32 model_info_page_restore(void);
void model_info_actions_activate(void);
uint32 model_rotor_count_get(const char *name);

#endif
