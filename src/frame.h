#ifndef GT_FRAME_H
#define GT_FRAME_H

#include "psx.h"
#include "render.h"
#include "xport.h"

typedef struct
{
    uint32 (*before_prepare)(void);
    sint32 (*step)(void);
    uint32 (*before_swap)(void);
    uint32 (*after_swap)(void);
    uint8 reset_graph, manual_submit;
} FRAME_SCENE;

typedef struct
{
    DISPENV screens[2];
    DRAWENV canvases[2];
    uint32 display, draw, interval, visible;
    FRAME_SCENE *scene;
    ORDERING_TABLE ordering;
    void (*audio_tick)(void);
    uint32 clock;
    uint32 capacity, active;
    uint8 *base[2], *cursor, *end;
} FRAME_BUFFERS;

extern uint32 loading_frames;
extern FRAME_BUFFERS boot_frame, race_frame, menu_frame, arcade_frame, ending_frame;

void frame_draw_apply(uint32 alternate, FRAME_BUFFERS *frame);
void packet_buffers_publish(FRAME_BUFFERS *frame, uint32 *storage, uint32 bytes);
uint32 packet_buffer_select(FRAME_BUFFERS *frame, uint32 index);
sint32 display_mode_init(uint32 flags, FRAME_BUFFERS *frame, uint32 set_video);
uint32 frame_background_draw(FRAME_BUFFERS *frame, uint8 enabled, uint8 red, uint8 green, uint8 blue);

void frame_clock_start(FRAME_BUFFERS *frame, uint32 mode);
void frame_clock_stop(FRAME_BUFFERS *frame);
uint64 frame_poll(void);
void frame_after_movie(void);
uint32 frame_wait(uint32 fields);

#endif
