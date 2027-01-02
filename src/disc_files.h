#ifndef GT_DISC_FILES_H
#define GT_DISC_FILES_H

#include "xport.h"
#include <stdio.h>

typedef struct
{
    const char *path;
    uint32 bytes;
} DISC_FILE;

typedef struct
{
    const uint8 *data;
    const DISC_FILE *file;
    uint32 file_size;
    uint32 entries;
    uint16 flags;
} ARCHIVE_TABLE;

extern uint32 race_file_error, arcade_file_error, ending_file_error, menu_file_error;

const DISC_FILE *data_lookup(const char *filename, uint32 *error);
const DISC_FILE *disc_find_path(const char *path);
FILE *disc_open(const DISC_FILE *file, uint32 offset, uint32 *error);
uint8 *disc_read_packed(FILE *stream, uint32 packed_bytes, uint32 decoded_bytes, uint32 *input_capacity, uint32 *error);

ARCHIVE_TABLE arcade_archive_open(const char *name, uint8 *buffer, uint32 capacity);
void arcade_archive_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity);
void arcade_load_cancel(void);

#endif
