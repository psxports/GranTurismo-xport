#ifndef GT_REPLAY_H
#define GT_REPLAY_H

#include "game_state.h"

uint32 race_replay_insert(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry);
uint32 race_replay_remove(REPLAY_FILE *file, sint32 index);
uint32 race_replay_replace(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry);
uint32 arcade_replay_insert(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry);
uint32 arcade_replay_remove(REPLAY_FILE *file, sint32 index);
uint32 arcade_replay_replace(REPLAY_FILE *file, uint32 bytes, sint32 index, const REPLAY_ENTRY *entry);
void race_replay_name_set(REPLAY_DIRECTORY *directory, uint32 index, const char *name);
void race_replay_rename(REPLAY_DIRECTORY *directory, const char *name, uint32 index);
sint32 race_replay_seal(REPLAY_DIRECTORY *directory);
uint32 race_menu_background_draw(uint8 *ordering, uint32 x, uint32 y, uint8 red, uint8 green, uint8 blue);
sint32 race_theater_background(uint8 *ordering, uint32 x, uint32 y, sint32 intensity);
uint32 arcade_theater_open(void);
uint32 replay_directory_initialize(uint8 mode);
uint32 replay_list_build(const REPLAY_DIRECTORY *directory, uint32 bytes, sint32 mode, sint32 exec_mode, uint32 course, uint32 run_mode);
uint32 replay_block_count_draw(uint8 *ordering, sint32 x, sint32 y, uint32 unused, sint32 intensity);
sint32 race_entry_name_input(const PAD_STATE *controls);
sint32 race_replay_save(void);
sint32 race_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode);
sint32 race_replay_load(void);
sint32 race_replay_choice_tick(void);
sint32 race_replay_list_initialize(void);
uint32 replay_entry_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 entry, uint32 mode);
uint32 replay_list_draw(uint8 *ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade, uint32 mode, uint32 footer);
uint32 replay_browser_draw(uint8 *ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade);
uint32 replay_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer, uint32 incoming_animation, const REPLAY_ENTRY *records);
uint32 replay_entry_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, uint32 mode, uint32 footer);
uint32 race_theater_draw(uint8 *ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade);
sint32 replay_delete(void);
sint32 race_replay_menu_initialize(void);
sint32 race_replay_menu_tick(void);
sint32 arcade_replay_save(void);
sint32 arcade_replay_load_ghost(uint32 exec_mode, uint32 course, uint32 run_mode);
sint32 arcade_replay_load(void);
sint32 arcade_replay_menu_tick(void);
sint32 arcade_replay_menu_initialize(void);
sint32 race_replay_keyboard_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity);
uint32 race_theater_open(void);

#endif
