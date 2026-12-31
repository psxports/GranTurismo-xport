#ifndef GT_GAME_GPU_QUEUE_H
#define GT_GAME_GPU_QUEUE_H

#include "xport.h"

typedef struct GT_GPU_QUEUE_PROFILE {
    uint32 state;
    uint32 queue;
    uint32 pump_token;
    uint32 (*begin)(void);
    sint32 (*poll)(void);
    void (*pump)(void);
    uint32 (*mask)(uint16 value);
    void (*install)(uint32 channel, uint32 callback_token);
    void (*callback)(uint32 token, uint32 data, uint32 argument);
} GT_GPU_QUEUE_PROFILE;

sint32 gt_gpu_command_enqueue(uint32 callback_token, uint32 data, sint32 copy_bytes,
    uint32 argument, const GT_GPU_QUEUE_PROFILE *profile);

typedef struct GT_GPU_GRAPH_PROFILE {
    uint32 state;
    uint32 table;
    uint32 reset_token;
    uint32 printf_token;
    uint32 init_format;
    uint32 reset_format;
    sint32 (*reset)(uint32 mode);
} GT_GPU_GRAPH_PROFILE;

uint32 gt_gpu_graph_reset(uint32 mode, const GT_GPU_GRAPH_PROFILE *profile);

typedef struct GT_GPU_RESET_PROFILE {
    uint32 state;
    uint32 workspace;
    uint32 queue;
    uint32 owner;
    uint32 (*mask)(uint16 value);
} GT_GPU_RESET_PROFILE;

sint32 gt_gpu_device_reset(uint32 mode, const GT_GPU_RESET_PROFILE *profile);

typedef struct GT_GPU_SYNC_PROFILE {
    uint32 state;
    uint32 (*begin)(void);
    sint32 (*poll)(void);
    void (*pump)(void);
} GT_GPU_SYNC_PROFILE;

sint32 gt_gpu_queue_sync(sint32 mode, const GT_GPU_SYNC_PROFILE *profile);

typedef struct GT_GPU_TIMEOUT_PROFILE {
    uint32 state;
    uint32 (*mask)(uint16 value);
} GT_GPU_TIMEOUT_PROFILE;

sint32 gt_gpu_timeout_poll(const GT_GPU_TIMEOUT_PROFILE *profile);

#endif
