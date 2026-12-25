#include "batch.h"
#include <stdio.h>

static uint32 scus_file_window(char path[132], uint32 *offset, uint32 *bytes, uint32 *queued)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 source, cursor = 5, character, requested;
    uint64 start;
    size_t size;
    frame = scus_local_stack_push(128, 0x80010CB4);
    source = sub_800163F4_scus(frame.address, r_u32(0x800A3670));
    if (!source) {
        scus_local_stack_pop(frame);
        return 2;
    }
    path[0] = 'D'; path[1] = 'A'; path[2] = 'T'; path[3] = 'A'; path[4] = '/';
    while (r_u8(source) == '/') ++source;
    while ((character = r_u8(source++)) != 0 && character != ';') {
        if (cursor >= 131) {
            scus_local_stack_pop(frame);
            return 2;
        }
        if (character >= 'a' && character <= 'z') character -= 'a' - 'A';
        path[cursor++] = character;
    }
    path[cursor] = 0;
    scus_local_stack_pop(frame);
    if (!xport_file_size(path, &size) || size > 0xFFFFFFFF) {
        w_u32(0x80036430, 2);
        return 2;
    }
    start = (uint64)r_u32(0x800A3678) * 2048;
    if (start > size || start > 0x7FFFFFFF) return 3;
    *offset = start;
    *bytes = size - *offset;
    *queued = 1;
    requested = r_u32(0x800A367C);
    if (requested && requested < *bytes) {
        *bytes = requested;
        *queued = 4;
    }
    return 0;
}

/* original SCUS_941.94:80010CB4, full MIPS and pseudocode with native file access */
uint32 sub_80010CB4(void)
{
    sint32 phase;
    uint32 result = 0, status, offset, bytes, queued;
    char path[132];
    FILE *file;
    size_t received;
    FUNCTION_MARKER(0x80010CB4, "SCUS_941.94");
    phase = r_s16(0x800A3680);
    if (!phase) {
        status = scus_file_window(path, &offset, &bytes, &queued);
        if (status)
            result = status;
        else {
            phase = 1;
            result = queued;
        }
    } else if (phase == 1) {
        status = scus_file_window(path, &offset, &bytes, &queued);
        if (status) goto ReadFailed;
        file = xport_fopen(path, "rb");
        if (!file) goto ReadFailed;
        if (fseek(file, offset, SEEK_SET)) {
            fclose(file);
            goto ReadFailed;
        }
        received = bytes ? xport_fread(psx_addr(r_u32(0x800A3674), bytes), 1, bytes, file) : 0;
        status = ferror(file) != 0 || received != bytes;
        fclose(file);
        if (status) goto ReadFailed;
        phase = 2;
    }
    goto Store;
ReadFailed:
    phase = 0;
    result = 3;
Store:
    w_u16(0x800A3680, phase);
    w_u16(0x800A3682, result);
    return result;
}
