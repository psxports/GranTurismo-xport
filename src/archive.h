#ifndef GT_ARCHIVE_H
#define GT_ARCHIVE_H

#include "disc_files.h"
#include "game_state.h"

ARCHIVE_TABLE archive_table_read(const DISC_FILE *file, uint8 *buffer, uint32 capacity, uint32 *error, sint32 compressed);
void archive_section_read(const DISC_FILE *file, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity, uint32 *error);

uint32 system_catalog_load(void);
uint8 *sections_read_retry(const char *path, uint8 *destination, uint32 capacity);
uint32 resource_sections_load(void);

#endif
