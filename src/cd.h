#ifndef GT_CD_H
#define GT_CD_H

#include "disc_files.h"

typedef struct
{
    const DISC_FILE *file;
    uint32 first, sectors, offset, length;
    uint16 volume;
    uint8 channel, repeat, complete, paused;
} MUSIC_STREAM;

extern MUSIC_STREAM race_stream, arcade_stream;

void gt_xa_select(MUSIC_STREAM *stream, uint32 entry, uint32 repeat);
void gt_xa_play(MUSIC_STREAM *stream);
sint32 gt_xa_stop(MUSIC_STREAM *stream);
void gt_xa_pause(MUSIC_STREAM *stream);
sint32 gt_xa_active(MUSIC_STREAM *stream);
void gt_xa_poll(void);
void gt_xa_close(void);

#endif
