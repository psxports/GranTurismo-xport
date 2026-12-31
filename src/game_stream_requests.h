#ifndef GT_GAME_STREAM_REQUESTS_H
#define GT_GAME_STREAM_REQUESTS_H

#include "xport.h"

typedef struct GT_STREAM_REQUEST_PROFILE {
    uint32 state;
    uint32 request;
    uint32 current;
    uint32 base;
    uint32 (*pending)(void);
    void (*stop)(uint32 stop);
    void (*install)(void);
    uint32 (*filter)(void);
} GT_STREAM_REQUEST_PROFILE;

extern const GT_STREAM_REQUEST_PROFILE gtmain_stream_request_profile;
uint32 gt_stream_request_begin(const GT_STREAM_REQUEST_PROFILE *profile);
uint32 gt_stream_request_pause(const GT_STREAM_REQUEST_PROFILE *profile);

#endif
