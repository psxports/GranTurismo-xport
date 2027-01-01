#ifndef GT_DISC_FILES_H
#define GT_DISC_FILES_H

#include "xport.h"
#include <stdio.h>

typedef struct
{
    const uint8 *data;
    uint32 sector;
    uint32 file_size;
    uint32 entries;
    uint16 flags;
} ARCHIVE_TABLE;

extern uint32 race_file_error, arcade_file_error, ending_file_error, menu_file_error;

typedef struct
{
    const char *path;
    uint32 sector;
    uint32 bytes;
    uint8 descriptor_name[16];
    uint32 descriptor_name_copy;
} DISC_FILE;

const DISC_FILE *disc_find_path(const char *path);
const DISC_FILE *disc_find_sector(uint32 sector);
void disc_mount(void);
FILE *disc_open(const DISC_FILE *file, uint32 offset, uint32 *error);
uint8 *disc_read_packed(FILE *stream, uint32 packed_bytes, uint32 decoded_bytes, uint32 *input_capacity, uint32 *error);

sint32 file_location(const char *guest_path, uint32 *sector);
sint32 ending_file_query(const char *filename, uint8 descriptor[24]);
sint32 arcade_file_query(const char *filename, uint8 descriptor[24]);
ARCHIVE_TABLE arcade_archive_open(const char *name, uint8 *buffer, uint32 capacity);
void arcade_archive_read(const char *name, const ARCHIVE_TABLE *table, uint32 index, uint8 *output, uint32 capacity);
void arcade_load_cancel(void);

#endif
