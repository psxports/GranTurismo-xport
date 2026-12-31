#ifndef GT_GAME_FONT_DEFAULTS_H
#define GT_GAME_FONT_DEFAULTS_H

#include "xport.h"

typedef struct GT_FONT_DEFAULT_PROFILE {
    uint32 context;
    uint32 resource;
    uint32 (*initialize)(uint32 context, uint32 page, uint32 resource);
    uint32 (*select)(sint32 font);
    void (*command)(uint32 flags);
    uint32 (*color)(uint32 rgb);
} GT_FONT_DEFAULT_PROFILE;

uint32 gt_font_defaults(uint32 page, const GT_FONT_DEFAULT_PROFILE *profile);

#endif
