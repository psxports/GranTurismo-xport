#include "batch.h"
#include "game_native_assets.h"
#include <string.h>

uint32 sub_80035E34(uint32 name, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes)
{
    GT_LOCAL_STACK_FRAME frame = gtmenu_local_stack_push(128, 0x80035E34);
    char path[128];
    const GT_NATIVE_DISC_FILE *asset;
    FILE *stream = NULL;
    size_t file_size, read_size;
    uint32 allocation_size, input_bytes, index, result = 0;
    uint8 *compressed = NULL;
    sint32 allocated = 0, ok = 0;

    w_u32(0x8007B630, 5);
    if (!sub_80045958(frame.address, name)) goto finish;
    for (index = 0; index < sizeof(path); ++index) {
        path[index] = r_u8(frame.address + index);
        if (!path[index]) break;
    }
    if (index == sizeof(path)) {
        w_u32(0x8007B630, 78);
        goto finish;
    }
    asset = gt_native_disc_find_path(path);
    if (!asset || !xport_file_size(asset->path, &file_size)) {
        w_u32(0x8007B630, 2);
        goto finish;
    }
    if (file_size > 0xFFFFFFF7) {
        w_u32(0x8007B630, 5);
        goto finish;
    }
    allocation_size = requested_bytes ? requested_bytes : decoded_bytes ? decoded_bytes : file_size;
    if (!destination) {
        destination = sub_800452F8(allocation_size);
        if (!destination) {
            w_u32(0x8007B630, 12);
            goto finish;
        }
        allocated = 1;
    }
    input_bytes = allocation_size < file_size ? allocation_size : file_size;
    w_u32(0x8007B630, 5);
    stream = xport_fopen(asset->path, "rb");
    if (!stream) goto finish;
    if (!decoded_bytes) {
        read_size = xport_fread(psx_addr(destination, input_bytes), 1, input_bytes, stream);
        ok = read_size == input_bytes && !ferror(stream);
    } else {
        uint32 input_capacity = (input_bytes + 7) & ~3;
        uint8 *output;
        if (decoded_bytes > 0x200000)
            gt_draft_failure("GTMENU native file decoded extent", 0x80035E34);
        output = psx_addr(destination, decoded_bytes);
        if (input_bytes) {
            compressed = malloc(input_capacity);
            if (!compressed) {
                w_u32(0x8007B630, 12);
                goto finish;
            }
            /* provide bounded alignment lookahead for the existing word decoder */
            memset(compressed, 0, input_capacity);
            read_size = xport_fread(compressed, 1, input_bytes, stream);
            ok = read_size == input_bytes && !ferror(stream);
            if (ok)
                gtmain_lz_decode(output, decoded_bytes, compressed, input_capacity, decoded_bytes);
        }
        w_u8(0x80073E28, 1);
    }
    if (ok) {
        w_u32(0x8007B630, 0);
        result = destination;
        allocated = 0;
    }
finish:
    if (stream) fclose(stream);
    free(compressed);
    if (allocated) sub_8004526C(destination);
    gtmenu_local_stack_pop(frame);
    return result;
}

uint32 sub_80030AEC(uint32 name, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes)
{
    uint32 result;
    for (;;) {
        result = sub_80035E34(name, destination, requested_bytes, decoded_bytes);
        if (result || r_u32(0x8007B630) == 12) return result;
        gt_draft_failure("Required GTMENU DATA file", name);
    }
}
