#ifndef GT_FONT_H
#define GT_FONT_H

#include "xport.h"
#include "game_state.h"

typedef struct GT_FONT_DEFAULT_PROFILE
{
    uint32 (*initialize)(uint32 page);
    uint32 (*select)(sint32 font);
    void (*command)(uint32 flags);
    uint32 (*color)(uint32 rgb);
} GT_FONT_DEFAULT_PROFILE;

uint32 font_defaults_apply(uint32 page, const GT_FONT_DEFAULT_PROFILE *profile);

uint32 font_upload_file(FONT_STATE *state, uint32 page);

#endif
