#ifndef GT_GAME_STREAM_REQUEST_H
#define GT_GAME_STREAM_REQUEST_H

#include "xport.h"

typedef struct GT_STREAM_POSITION_PROFILE {
    uint32 base;
    uint32 repeat;
    uint32 completion;
    uint32 state;
    uint32 (*stop)(void);
    uint32 (*restart)(void);
} GT_STREAM_POSITION_PROFILE;

uint32 gt_stream_filter_apply(uint32 filter, uint32 completion, uint32 state,
    sint32 (*scale)(uint32 shift), sint32 (*command)(uint8 command, uint8 *parameter));
uint32 gt_stream_position_update(uint32 sector, const GT_STREAM_POSITION_PROFILE *profile);

#endif
