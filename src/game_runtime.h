#ifndef GT_GAME_RUNTIME_H
#define GT_GAME_RUNTIME_H

#include "xport.h"
#include "psx.h"

void *temp_acquire(uint32 bytes);
void temp_release(void *buffer);
void temp_require_empty(void);

#endif
