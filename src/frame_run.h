#ifndef GT_GAME_FRAME_RUN_H
#define GT_GAME_FRAME_RUN_H

#include "game_state.h"
#include "frame.h"

typedef struct
{
    FRAME_BUFFERS *buffers;
    void (*vblank)(void);
    void (*insert)(VBLANK_NODE *node);
    void (*remove)(VBLANK_NODE *node);
    void (*begin)(void);
    void (*prepare)(void);
    void (*swap)(void);
    void (*submit)(void);
} GT_FRAME_RUN_PROFILE;

sint32 frame_profile_run(FRAME_SCENE *scene, const GT_FRAME_RUN_PROFILE *profile);

#endif
