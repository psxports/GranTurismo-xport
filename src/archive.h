#ifndef GT_ARCHIVE_H
#define GT_ARCHIVE_H

#include "disc_files.h"
#include "game_state.h"

typedef struct ARCHIVE_PROFILE
{
    uint32 *error;
    const DISC_FILE *(*find)(const char *name, uint32 sector);
    sint32 (*decode)(FILE *stream, uint8 *output, uint32 packed_bytes, uint32 decoded_bytes);
    void (*retry)(uint32 owner);
} ARCHIVE_PROFILE;

ARCHIVE_TABLE archive_table_read(const char *name, uint8 *buffer, uint32 capacity, const ARCHIVE_PROFILE *profile, uint32 owner);
void archive_section_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity, const ARCHIVE_PROFILE *profile, uint32 owner);
sint32 archive_decode(FILE *stream, uint8 *output, uint32 packed_bytes, uint32 decoded_bytes, uint32 *error, uint8 *complete);

uint32 system_catalog_load(void);
uint8 *sections_read_retry(const char *path, uint8 *destination, uint32 capacity);
uint32 resource_sections_load(void);

#endif
