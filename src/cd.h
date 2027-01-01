#ifndef GT_CD_H
#define GT_CD_H

#include "xport.h"

typedef uint32 (*SECTOR_HANDLER)(void);

typedef struct
{
    SECTOR_HANDLER on_sector;
    uint8 command, *parameter;
    uint32 cached_directory;
    uint8 directory_valid, directory_cursor;
    uint8 track, first_track, last_track;

    struct
    {
        uint8 minute, second;
    } toc[101];

    uint32 current, mask, base, end, response;
    uint32 music_sector, track_sector;
    uint16 repeat, volume;
    uint8 filter, channel, read_mode, cache;
    uint8 status, request, complete, pending, state, phase, mode;
} CD_STREAM;

extern CD_STREAM race_stream, arcade_stream, ending_stream, menu_stream, boot_stream;

typedef struct GT_CD_INIT_PROFILE
{
    CD_STREAM *stream;
    void (*error)(void);
    uint32 (*decode)(uint32 value);
    uint32 (*encode)(uint32 value);
    void (*sync)(uint8 status, uint8 *result);
    void (*command)(uint8 command, uint8 *parameter);
} GT_CD_INIT_PROFILE;

uint8 *cd_init_parameter(CD_STREAM *stream, uint32 phase);
void cd_init_sync(uint8 status, const uint8 *result, const GT_CD_INIT_PROFILE *profile);
uint32 cd_init_pending(const GT_CD_INIT_PROFILE *profile);

sint32 cd_command_publish(uint8 command, uint8 *parameter, CD_STREAM *stream, sint32 (*dispatch)(uint8 command, uint8 *parameter));

uint32 cd_mode_set(uint32 mode, uint8 *cache);

sint32 cd_stop_request(uint8 *request, sint32 (*query)(uint32 stop));
sint32 cd_stop_wait(uint32 wait, sint32 (*request)(void), sint32 (*query)(uint32 stop));

sint32 cd_directory_reset(CD_STREAM *stream);

uint32 arcade_cd_mode_set(uint32 mode);
void cd_stream_start(void);
void disc_toc_bind(void);
uint32 cd_dispatch(void);
void cd_movie_mode(void);
sint32 cd_stop_state(uint32 stop, uint8 *state_slot, void (*request)(void));
void race_cd_init_sync(uint8 status, const uint8 *result);

#endif
