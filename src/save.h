#ifndef GT_SAVE_H
#define GT_SAVE_H

#include "menu_versus.h"

#define SAVE_CAREER 0u
#define SAVE_SETTINGS 1u
#define SAVE_REPLAY 2u

uint32 versus_cancel_retry(VERSUS_MENU *state, uint32 column, uint8 *ordering, MENU_BOX rectangle);
uint32 profile_autoload_reset(void);
uint32 profile_autoload(void);
sint32 profile_load(void);
sint32 profile_action(uint32 loading);
void autoload_begin(uint8 restore);
sint32 save_section_load(uint32 kind, void *destination, sint32 capacity);
sint32 save_section_store(uint32 kind, const void *payload, sint32 size);
sint32 race_settings_execute(uint32 loading);

#endif
