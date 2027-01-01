#ifndef GT_ARCADE_SELECTION_H
#define GT_ARCADE_SELECTION_H

#include "game_state.h"

uint32 arcade_load_begin(void);
uint32 arcade_car_buffers(sint32 category, uint32 player);
void arcade_car_logo_bind(MENU_LIST *entries, ARCADE_RATING *progress, uint32 index, uint32 style);
uint32 arcade_ratings_init(ARCADE_RATING *destination, uint32 category);
sint32 arcade_default_variant(sint32 count, sint32 index, uint32 forward);
void arcade_player_cancel(uint32 player);
uint32 arcade_palette_select(uint32 index);
uint32 arcade_track_unlocked(sint32 competitor);
uint32 arcade_bonus_unlock_count_get(void);
uint32 arcade_all_medals_level_two(void);
uint32 arcade_all_medals_level_four(void);
sint32 arcade_bonus_open(void);
sint32 arcade_bonus_close(void);
uint32 arcade_bonus_event_draw(uint8 *ordering, uint32 x, uint32 y, sint32 intensity, sint32 competitor);
sint32 arcade_bonus_input(void);
sint32 arcade_bonus_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
sint32 preview_delayed_slot(void);
sint32 arcade_car_change(sint32 selected, uint32 player);
uint32 arcade_single_car_open(void);
uint32 arcade_single_car_reload(void);
uint32 choice_resume(MENU_CHOICE *descriptor);
uint32 arcade_duel_initialize(uint32 unlocked);
uint32 arcade_duel_open(void);
uint32 arcade_duel_reload(void);
sint32 arcade_player_select(uint32 player);
sint32 arcade_player_input(uint32 player, const PAD_STATE *input, VERTICAL_MENU *category_selector, MENU_LIST *selector, ARCADE_RATING *progress, MENU_CHOICE *first_transition, MENU_CHOICE *second_transition);
sint32 arcade_duel_input(void);
uint32 arcade_duel_makers_draw(VERTICAL_MENU *selector, uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
sint32 arcade_duel_draw(uint8 *ordering, uint32 x, uint32 y, uint32 framebuffer, sint32 intensity);
void preview_frame_ready(void);
uint32 arcade_track_init(void);

#endif
