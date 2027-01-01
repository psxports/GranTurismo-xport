#ifndef GT_ARCADE_PROGRAM_H
#define GT_ARCADE_PROGRAM_H

#include "game_state.h"

sint32 arcade_mode_input(void);
uint32 arcade_program_exit(uint32 mode);
uint32 arcade_music_location(void);
uint32 title_run(void);
sint32 arcade_mode_run(void);
void arcade_race_choices(void);
sint32 arcade_menu_push(ARCADE_PAGE *descriptor);
uint32 arcade_events_start(void);
void arcade_vblank_insert(VBLANK_NODE *node);
sint32 arcade_choice_input(MENU_CHOICE *list, const PAD_STATE *input);
sint32 arcade_list_input(MENU_LIST *list, const PAD_STATE *input);
sint32 arcade_shutdown(void);
void arcade_input_reset(void);
uint32 input_poll(void);
uint32 title_input(void);
sint32 arcade_track_input(void);
uint32 title_assets_load(void);
uint32 arcade_demo_find(const char *name);
sint32 arcade_replay_block(const REPLAY_DIRECTORY *directory, uint32 entry, sint32 ordinal);
uint32 arcade_demo_next(void);
sint32 arcade_sequence_play(sint32 index);
void arcade_title_loop(void);
uint32 arcade_request_cars(uint32 player);
uint32 arcade_load_pairs(sint32 category, uint32 player);
uint32 arcade_player_load(uint32 player);
void arcade_load_reset(void);
sint32 arcade_read_part(sint32 index, uint8 *destination);
uint32 arcade_mode_music_poll(void);
void music_location_init(void);
void arcade_resources_init(void);
sint32 arcade_manufacturer_input(void);
sint32 arcade_makers_open(void);
uint32 arcade_single_car_initialize(uint32 unlocked);
uint32 arcade_car_unpack(sint32 category, sint32 choice, uint32 player);
sint32 arcade_single_car_input(void);
sint32 arcade_video_location(void);
uint32 arcade_run(void);

#endif
