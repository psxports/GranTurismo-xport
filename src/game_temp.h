#ifndef GT_GAME_TEMP_H
#define GT_GAME_TEMP_H
#include "xport.h"

void *gt_temp_acquire(uint32 bytes);
void gt_temp_release(void *buffer);
void gt_temp_require_empty(void);
#endif
