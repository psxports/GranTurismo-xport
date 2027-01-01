#ifndef GT_RACE_TRANSITIONS_H
#define GT_RACE_TRANSITIONS_H

#include "game_state.h"

uint32 license_cancel(void);
uint32 choice_enter_left(MENU_CHOICE *descriptor);
uint32 race_route_label_refresh(uint32 a0, uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5, uint32 a6, uint32 a7);
sint32 race_replay_free_block(const REPLAY_DIRECTORY *directory, sint32 index);

#endif
