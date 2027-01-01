#ifndef GT_ARCADE_VIDEO_H
#define GT_ARCADE_VIDEO_H

#include "game_state.h"

sint32 arcade_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity);
sint32 ending_movie_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity);
sint32 title_image_decode(const uint32 *source, uint32 bytes, uint32 *output, uint32 capacity);
uint32 language_assets_load(void);
uint32 arcade_options_load(uint32 replay);
void arcade_intro_play(void);
const char *arcade_setting(const char *name);
void arcade_model_bind(CAR_GEOMETRY *resource, uint32 size, uint32 page);
ARCHIVE_TABLE arcade_assets_open(const char *name, uint32 size);
uint32 arcade_texture_upload(const ARCHIVE_TABLE *table, uint32 index, uint32 clut, uint32 pixels);
void arcade_track_preview_initialize(void);
uint32 arcade_intro_clear(void);
uint32 arcade_intro_delay(void);
void arcade_locale_load(uint32 language, uint32 include_arcade);
sint32 arcade_car_directory(void);
const char *arcade_setting_find(const char *name, uint32 length);
/* empty transfer preserves the preceding relocation result */
void arcade_samples_upload(uint32 spu_address, const uint8 *source, uint32 bytes);
const char *arcade_sound_path_get(void);
sint32 preview_visible_slot(void);

#endif
