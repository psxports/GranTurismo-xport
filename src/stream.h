#ifndef GT_STREAM_H
#define GT_STREAM_H

#include "xport.h"
#include "cd.h"

void stream_callbacks_install(uint8 *complete, void (*sync)(uint8 status, uint8 *result), void (*ready)(uint8 status, uint8 *result));

void cd_buffers_publish(uint32 first, uint32 second, uint32 mode, CD_STREAM *stream);
uint32 stream_callbacks_restore(uint8 *state, void (*sync)(uint8 status, uint8 *result));
sint32 stream_pause(void (*scale)(uint32 shift), sint32 (*command)(void));
uint32 stream_pause_state(uint8 *state, uint8 value, sint32 (*pause)(void));

void cd_default_sync(uint8 status, const uint8 *result, CD_STREAM *stream, void (*error)(void), uint32 owner);
sint32 cd_audio_output_scale(uint32 volume, uint32 shift, uint32 owner);

typedef struct GT_STREAM_POSITION_PROFILE
{
    CD_STREAM *stream;
    uint32 (*stop)(void);
    uint32 (*restart)(void);
} GT_STREAM_POSITION_PROFILE;

uint32 stream_filter_apply(CD_STREAM *stream, sint32 (*scale)(uint32 shift), sint32 (*command)(uint8 command, uint8 *parameter));
uint32 stream_position_update(uint32 sector, const GT_STREAM_POSITION_PROFILE *profile);

typedef struct GT_STREAM_REQUEST_PROFILE
{
    CD_STREAM *stream;
    uint32 (*pending)(void);
    void (*stop)(uint32 stop);
    void (*install)(void);
    uint32 (*filter)(void);
} GT_STREAM_REQUEST_PROFILE;

extern const GT_STREAM_REQUEST_PROFILE race_stream_request_profile;
uint32 stream_request_begin(const GT_STREAM_REQUEST_PROFILE *profile);
uint32 stream_request_pause(const GT_STREAM_REQUEST_PROFILE *profile);

typedef struct GT_STREAM_SYNC_PROFILE
{
    CD_STREAM *stream;
    void (*error)(uint8 status, uint32 response);
    uint32 (*restore)(void);
    uint32 (*filter)(void);
    uint32 (*stop)(void);
    uint32 (*restart)(void);
    uint32 (*position)(const uint8 *response);
    sint32 (*command)(uint8 command, uint8 *parameter);
} GT_STREAM_SYNC_PROFILE;

void stream_sync(uint8 status, const uint8 *response, const GT_STREAM_SYNC_PROFILE *profile);

uint32 ending_position_update(const uint8 *sector_position);
uint32 ending_directory_reset(void);
uint32 ending_stream_callbacks_restore(void);
uint32 ending_stream_stop_request(void);
uint32 menu_cd_mode_set(uint32 mode);
uint32 ending_cd_init_pending(void);
uint32 ending_cd_mode_set(uint32 mode);
uint32 arcade_cd_stop_wait(uint32 mode);
uint32 ending_cd_reset(void);
uint32 ending_stream_error(uint8 event, uint32 flags);
void ending_stream_ready(uint8 event, uint8 *response);
uint32 arcade_cd_init_pending(void);
void arcade_stream_install(void);
uint32 arcade_stream_filter(void);
uint32 arcade_cd_stop_state(uint32 query);
uint32 ending_cd_stop_state(uint32 stop);
sint32 arcade_cd_stop_request(void);
sint32 ending_cd_command(uint8 command, uint8 *parameter);
void ending_cd_init_sync(uint8 status, uint8 *result);
void ending_cd_default_sync(uint8 status, uint8 *result);
void arcade_cd_default_sync(uint8 status, uint8 *result);
sint32 ending_stream_volume_apply(uint32 shift);
void arcade_stream_buffers_set(uint32 first, uint32 second, uint32 mode);
uint32 arcade_stream_callbacks_restore(void);
sint32 ending_stream_pause(void);
sint32 arcade_stream_pause(void);
uint32 ending_stream_restart_request(void);
uint32 arcade_stream_stop_request(void);
uint32 arcade_stream_restart_request(void);
sint32 menu_cd_command(uint8 command, uint8 *parameter);
sint32 arcade_cd_command(uint8 command, uint8 *parameter);
sint32 boot_cd_command(uint8 command, uint8 *parameter);
void ending_stream_sync(uint8 event, uint8 *response);
void arcade_stream_sync(uint8 event, uint8 *response);
void arcade_stream_ready(uint8 event, uint8 *response);
void ending_stream_install(void);
uint32 ending_stream_filter(void);
uint32 arcade_position_update(const uint8 *sector_position);
uint32 arcade_stream_error(uint8 status, uint32 response);
sint32 menu_directory_reset(void);
sint32 arcade_directory_reset(void);
sint32 boot_directory_reset(void);
uint32 menu_cd_reset(void);
uint32 arcade_cd_reset(void);
uint32 boot_cd_reset(void);
void menu_cd_default_sync(uint8 status, uint8 *result);
void boot_cd_default_sync(uint8 status, uint8 *result);
uint32 race_cd_reset(void);
uint32 race_stream_error(uint8 event, uint32 flags);
void race_stream_ready(uint8 event, uint8 *response);
void menu_cd_init_sync(uint8 status, const uint8 *result);
uint32 menu_cd_init_pending(void);
uint32 menu_encode_bcd(uint32 value);
uint32 arcade_encode_bcd(uint32 value);
uint32 boot_encode_bcd(uint32 value);
void arcade_cd_init_sync(uint8 status, const uint8 *result);
void boot_cd_init_sync(uint8 status, const uint8 *result);
uint32 boot_cd_init_pending(void);

#endif
