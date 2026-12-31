#ifndef GT_GAME_STREAM_PUBLISH_H
#define GT_GAME_STREAM_PUBLISH_H

#include "xport.h"

void gt_cd_buffers_publish(uint32 first, uint32 second, uint32 mode, uint32 first_slot);
uint32 gt_stream_callbacks_restore(uint32 state, void (*sync)(uint8 status, uint8 *result));
sint32 gt_stream_pause(void (*scale)(uint32 shift), sint32 (*command)(void));
uint32 gt_stream_pause_state(uint32 state, uint8 value, sint32 (*pause)(void));

void gt_cd_default_sync(uint8 status, const uint8 *result, uint32 status_address,
    uint32 response_address, void (*error)(void), uint32 owner);
sint32 gt_cd_audio_output_scale(uint32 volume, uint32 shift, uint32 owner);

#endif
