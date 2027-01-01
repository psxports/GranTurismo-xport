#ifndef GT_MENU_SOUND_H
#define GT_MENU_SOUND_H

#include "xport.h"

sint32 trade_catalog_rebuild(void);
uint32 menu_sound_start(void);
void menu_sound_shutdown(void);
void menu_session_run(void);
uint32 menu_page_music_select(sint32 track);
void menu_runtime_release(void);
void race_voices_stop_if_enabled(uint32 enabled);
void menu_voices_stop_if_enabled(uint32 enabled);
void arcade_voices_stop_if_enabled(uint32 enabled);
sint64 menu_signed_divide64(sint64 numerator, sint64 denominator, uint32 caller_link);

#endif
