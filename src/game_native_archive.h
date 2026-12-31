#ifndef GT_GAME_NATIVE_ARCHIVE_H
#define GT_GAME_NATIVE_ARCHIVE_H

#include "game_native_assets.h"
#include "game_local_stack.h"

typedef struct GT_NATIVE_ARCHIVE_PROFILE {
    uint32 error_address;
    GT_LOCAL_STACK_FRAME (*push)(uint32 bytes, uint32 owner);
    void (*pop)(GT_LOCAL_STACK_FRAME frame);
    uint32 (*allocate)(uint32 bytes);
    uint32 (*release)(uint32 allocation);
    const GT_NATIVE_DISC_FILE *(*find)(uint32 name, uint32 sector, uint32 workspace);
    sint32 (*decode)(FILE *stream, uint32 destination, uint32 packed_bytes, uint32 decoded_bytes);
    void (*retry)(uint32 owner);
} GT_NATIVE_ARCHIVE_PROFILE;

uint32 gt_native_archive_table(uint32 name, uint32 sector_address, uint32 destination, uint32 bytes,
    const GT_NATIVE_ARCHIVE_PROFILE *profile, uint32 owner);
uint32 gt_native_archive_section(uint32 name, uint32 archive, uint32 sector, sint32 index,
    uint32 destination, uint32 capacity, const GT_NATIVE_ARCHIVE_PROFILE *profile, uint32 owner);
sint32 gt_native_archive_decode(FILE *stream, uint32 destination,
    uint32 packed_bytes, uint32 decoded_bytes, uint32 error_address, uint32 completion_address);

#endif
