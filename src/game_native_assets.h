#ifndef GT_NATIVE_ASSETS_H
#define GT_NATIVE_ASSETS_H

#include "xport.h"
#include <stdio.h>

typedef struct
{
    const char *path;
    uint32 sector;
    uint32 bytes;
    uint8 descriptor_name[16];
    uint32 descriptor_name_copy;
} GT_NATIVE_DISC_FILE;

const GT_NATIVE_DISC_FILE *gt_native_disc_find_path(const char *path);
const GT_NATIVE_DISC_FILE *gt_native_disc_find_sector(uint32 sector);
void gt_native_disc_mount(void);
sint32 gt_native_disc_read_guest(uint32 path, uint32 buffer, uint32 capacity, size_t *size);
FILE *gt_native_disc_open(const GT_NATIVE_DISC_FILE *file, uint32 offset, uint32 error_address);
uint8 *gt_native_disc_read_packed(FILE *stream, uint32 packed_bytes, uint32 decoded_bytes, uint32 *input_capacity, uint32 error_address);

#endif
