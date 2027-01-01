#ifndef GT_ARCADE_AUDIO_H
#define GT_ARCADE_AUDIO_H

#include "sound_bank.h"

void arcade_instrument_load(SOUND_BANK *bank, uint32 spu_address, uint32 section);
uint32 arcade_music_select(uint32 resource, uint32 mode);
uint32 arcade_music_stop_state(void);
uint32 arcade_music_restart(void);
void arcade_voices_initialize(void);
void arcade_voices_shutdown(void);
sint32 arcade_volume_apply(void);
void arcade_sound_init(void);
void arcade_sound_tick(void);
void arcade_sound_bank_load(void);
uint32 arcade_music_start_if_selected(uint32 enabled);
uint32 arcade_stream_play(void);
void arcade_stream_mode_set(uint8 mode);
void arcade_stream_channel_set(uint8 file, uint8 channel);
void arcade_stream_repeat_set(uint16 repeat);

#endif
