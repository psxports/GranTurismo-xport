#ifndef GT_MENU_SESSION_H
#define GT_MENU_SESSION_H

#include "game_state.h"

char *menu_path_resolve(char output[128], const char *path);
uint32 menu_program_initialize(void);
const char *menu_setting(const char *name);
uint32 menu_page_open(const char *page);
uint32 menu_initial_page(uint32 state);
void menu_images_open(uint32 language);
uint32 menu_resources_load(void);
void menu_display_mask_set(uint32 enabled);
MENU_RECT *menu_hitbox_storage(void);
uint32 menu_catalog_load(void);
uint32 shop_messages_load(void);
sint32 menu_program_shutdown(void);
uint32 menu_program_switch(void);
const char *menu_setting_field(const char *name, sint32 index, char *destination, uint32 capacity);
uint32 menu_program_run(void);
const char *menu_setting_find(const char *name, uint32 length);
char *menu_root_copy(char *destination);
char *menu_directory_copy(char *destination, sint32 capacity);

#endif
