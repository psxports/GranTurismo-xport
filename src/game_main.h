#ifndef GT_GAME_MAIN_H
#define GT_GAME_MAIN_H

#include "game_state.h"

uint32 program_status_read(GAME_STATUS *status);
uint32 program_status_upload(GAME_STATUS *status, uint32 clock);

#endif
