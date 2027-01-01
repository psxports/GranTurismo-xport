#ifndef GT_ARCADE_REPLAYS_H
#define GT_ARCADE_REPLAYS_H

#include "game_state.h"

sint32 arcade_replay_delay_tick(void);
sint32 arcade_replay_delay_begin(void);
sint32 arcade_replay_choice_tick(void);
sint32 arcade_replay_list_initialize(void);
sint32 arcade_setup_below_limit(sint32 index);
sint32 arcade_replay_payload_import(const REPLAY_FILE *file, uint32 index, uint32 ghost);
void arcade_replay_fit(char output[32], const char *text, sint32 width);
uint32 arcade_replay_entry_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer);
sint32 arcade_effect_tick(void);
sint32 arcade_record_input(const PAD_STATE *input);
uint32 arcade_replay_list_build(const REPLAY_DIRECTORY *directory, uint32 required_bytes, sint32 mode, uint32 exec_mode, uint32 course, uint32 run_mode);
sint32 arcade_record_choice(const PAD_STATE *input);
uint32 arcade_replay_progress_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 selection, uint32 show_pending);
uint32 arcade_replay_caption_draw(uint8 *ordering, sint32 x, sint32 y, sint32 entry, uint32 column);
uint32 arcade_replay_list_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, sint32 mode, uint32 footer);
uint32 arcade_replay_row_draw(uint8 *ordering, sint32 x, sint32 y, sint32 intensity, sint32 entry, uint32 selected, sint32 mode, uint32 footer, uint32 animation, const REPLAY_ENTRY *records);
uint32 arcade_demonstration_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity);
uint32 arcade_theater_draw(uint8 *ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity);

#endif
