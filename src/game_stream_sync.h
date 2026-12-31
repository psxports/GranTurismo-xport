#ifndef GT_GAME_STREAM_SYNC_H
#define GT_GAME_STREAM_SYNC_H

#include "xport.h"

typedef struct GT_STREAM_SYNC_PROFILE {
    uint32 status;
    uint32 response_word;
    uint32 current;
    void (*error)(uint8 status, uint32 response);
    uint32 (*restore)(void);
    uint32 (*filter)(void);
    uint32 (*stop)(void);
    uint32 (*restart)(void);
    uint32 (*position)(uint32 packet, const uint8 *response);
    sint32 (*command)(uint8 command, uint8 *parameter);
} GT_STREAM_SYNC_PROFILE;

void gt_stream_sync(uint8 status, uint32 packet, const uint8 *response,
    const GT_STREAM_SYNC_PROFILE *profile);

#endif
