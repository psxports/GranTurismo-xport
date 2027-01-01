#ifndef GT_MENU_RESOURCES_H
#define GT_MENU_RESOURCES_H

#include "game_state.h"

void simulation_run(void);
void menu_archive_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity);
ARCHIVE_TABLE menu_archive_open(const char *name, uint8 *buffer, uint32 capacity);
void menu_glyph_expand16(uint32 *pixels, const uint8 *bitmap, uint32 colors, sint32 pitch);
MENU_DATA menu_image_read(const char *name);
MENU_READER menu_sequence_find(const char *name);
void menu_database_read(const char *name, uint8 *output, uint32 bytes);
uint32 trade_open(void);
uint32 menu_back(void);
void event_callback_invoke(const MENU_EVENT *event);
uint32 debug_message(const char *text);
uint32 debug_integer(const char *format, sint32 value);
sint32 ascii_lower(sint32 character);

#endif
