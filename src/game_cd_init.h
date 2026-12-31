#ifndef GT_GAME_CD_INIT_H
#define GT_GAME_CD_INIT_H

#include "xport.h"

typedef struct GT_CD_INIT_PROFILE {
    uint32 phase;
    uint32 completion;
    uint32 state;
    uint32 response;
    uint32 track;
    uint32 toc;
    uint32 mode;
    uint32 pending;
    uint32 location;
    uint32 read_mode;
    void (*error)(void);
    uint32 (*decode)(uint32 value);
    uint32 (*encode)(uint32 value);
    void (*sync)(uint8 status, uint8 *result);
    void (*command)(uint8 command, uint32 parameter);
} GT_CD_INIT_PROFILE;

void gt_cd_init_sync(uint8 status, const uint8 *result, const GT_CD_INIT_PROFILE *profile);
uint32 gt_cd_init_pending(const GT_CD_INIT_PROFILE *profile);

#endif
