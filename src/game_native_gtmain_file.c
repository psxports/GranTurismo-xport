#include "psx_spu.h"
#include "game_native_archive.h"
#include "game_first2_registry.h"
#include "game_draft_registry.h"
#include "game_native_assets.h"
#include "batch.h"
#include <stdlib.h>
#include <string.h>

static uint32 cd_path_resolve(uint8 output[128], uint32 source, uint32 current_directory, uint32 error_address)
{
    uint32 length = gtmain_string_length(current_directory), i, seen = 0;
    sint32 character;
    if ((sint32)length >= 124)
    {
        w_u32(error_address, 34);
        return 0;
    }
    for (i = 0; i <= length; ++i)
        output[i] = r_u8(current_directory + i);
    w_u32(error_address, 0);
    if (length != 1)
        output[length++] = 47;
    character = (sint8)r_u8(source);
    while (character)
    {
        if (gtmain_path_separator((sint8)character))
        {
            if (!seen)
            {
                output[0] = 47;
                length = 1;
            }
            ++source;
        }
        else if (character == 46)
        {
            sint32 next = (sint8)r_u8(source + 1);
            if (!next)
                ++source;
            else if (gtmain_path_separator((sint8)next))
                source += 2;
            else if (next == 46)
            {
                if (!gtmain_path_separator((sint8)r_u8(source + 2)))
                    break;
                while ((sint32)length >= 2)
                {
                    --length;
                    if (gtmain_path_separator((sint8)output[length - 1]))
                        break;
                }
                source += 3;
            }
            else
                goto CopyPart;
        }
        else
        {
        CopyPart:
            for (;;)
            {
                character = (sint8)r_u8(source);
                if (!character)
                    break;
                if ((sint32)length >= 124)
                {
                    w_u32(error_address, 78);
                    return 0;
                }
                ++source;
                if (character == 92)
                    character = 47;
                output[length++] = (uint8)character;
                if (character == 47)
                    break;
            }
        }
        character = (sint8)r_u8(source);
        seen = 1;
    }
    output[length] = 0;
    w_u32(error_address, 0);
    return 1;
}

static const GT_NATIVE_DISC_FILE *gt_native_file_lookup(uint32 guest_path, uint32 current_directory, uint32 error_address)
{
    const GT_NATIVE_DISC_FILE *file;
    uint8 path[128];
    size_t actual_size;
    w_u32(error_address, 5);
    if (!cd_path_resolve(path, guest_path, current_directory, error_address))
    {
        if (r_u32(error_address) == 34)
        {
            w_u32(error_address, 5);
        }
        return NULL;
    }
    file = gt_native_disc_find_path((const char *)path);
    if (!file || !xport_file_size(file->path, &actual_size))
    {
        w_u32(error_address, 2);
        return NULL;
    }
    return file;
}

/* native DATA metadata boundary; retain the existing native descriptor ABI */
sint32 gtmain_cd_file_query(uint32 guest_path, uint8 descriptor[24])
{
    const GT_NATIVE_DISC_FILE *file;
    CdlLOC location;
    if (!descriptor)
    {
        gt_draft_failure("Native file query descriptor", 0x8007196C);
    }
    file = gt_native_file_lookup(guest_path, 0x800B1B54, 0x800B1AB0);
    if (!file)
    {
        return -1;
    }
    CdIntToPos(file->sector, &location);
    descriptor[0] = location.minute;
    descriptor[1] = location.second;
    descriptor[2] = location.sector;
    /* byte 3 and bytes beyond the original name-copy extent are untouched */
    memcpy(descriptor + 4, &file->bytes, 4);
    memcpy(descriptor + 8, file->descriptor_name, file->descriptor_name_copy);
    w_u32(0x800B1AB0, 0);
    return 0;
}

/* guest descriptor stores retain their scalar width and original write extent */
static sint32 gt_native_file_query_guest(uint32 guest_path, uint32 descriptor, uint32 current_directory, uint32 error_address)
{
    const GT_NATIVE_DISC_FILE *file = gt_native_file_lookup(guest_path, current_directory, error_address);
    CdlLOC location;
    uint32 index;
    if (!file)
    {
        return -1;
    }
    CdIntToPos(file->sector, &location);
    w_u8(descriptor + 2, location.sector);
    w_u8(descriptor + 1, location.second);
    w_u8(descriptor, location.minute);
    w_u32(descriptor + 4, file->bytes);
    for (index = 0; index < file->descriptor_name_copy; ++index)
    {
        w_u8(descriptor + 8 + index, file->descriptor_name[index]);
    }
    w_u32(error_address, 0);
    return 0;
}

/* native GTEND file boundary with image-specific working directory and errno */
sint32 sub_80013678(uint32 filename, uint32 descriptor)
{
    return gt_native_file_query_guest(filename, descriptor, 0x80040AE8, 0x80040A48);
}

/* native GTOS file boundary with image-specific working directory and errno */
sint32 sub_8002C2BC(uint32 filename, uint32 descriptor)
{
    return gt_native_file_query_guest(filename, descriptor, 0x80073B64, 0x80073AC0);
}

/* native DATA read boundary; keep the caller's bounded native destination */
static sint32 gt_native_file_read(uint8 *destination, uint32 capacity, uint32 sector, uint32 bytes, uint32 error_address, uint32 fault_address)
{
    const GT_NATIVE_DISC_FILE *file;
    FILE *stream;
    uint32 offset;
    sint32 ok;
    if (bytes > capacity || (!destination && bytes))
    {
        gt_draft_failure("Native file read destination bound", fault_address);
    }
    w_u32(error_address, 5);
    file = gt_native_disc_find_sector(sector);
    if (!file)
    {
        return -1;
    }
    offset = (sector - file->sector) * 2048;
    if (offset > file->bytes || bytes > file->bytes - offset)
    {
        return -1;
    }
    stream = gt_native_disc_open(file, offset, error_address);
    if (!stream)
    {
        w_u32(error_address, 5);
        return -1;
    }
    ok = !bytes || xport_fread(destination, 1, bytes, stream) == bytes;
    fclose(stream);
    w_u32(error_address, ok ? 0 : 5);
    return ok ? 0 : -1;
}

/* reuse the reviewed LZ algorithm after the exact extracted-file input read */
static sint32 gt_native_file_decode(uint8 *destination, uint32 capacity, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes, uint32 error_address, uint32 completion_address, uint32 fault_address)
{
    const GT_NATIVE_DISC_FILE *file;
    FILE *stream = NULL;
    uint8 *input = NULL;
    uint32 offset, input_capacity;
    sint32 result = -1;
    if (output_bytes > capacity || (!destination && output_bytes) || output_bytes > 0x7FFFFFFF)
    {
        gt_draft_failure("Native file decode destination bound", fault_address);
    }
    w_u32(error_address, 5);
    if (!output_bytes)
    {
        result = 0;
        goto finish;
    }
    file = gt_native_disc_find_sector(byte_offset >> 11);
    if (!file)
    {
        goto finish;
    }
    offset = byte_offset - file->sector * 2048;
    if (offset > file->bytes || compressed_bytes > file->bytes - offset)
    {
        goto finish;
    }
    stream = gt_native_disc_open(file, offset, error_address);
    if (!stream)
    {
        w_u32(error_address, 5);
        goto finish;
    }
    input = gt_native_disc_read_packed(stream, compressed_bytes, output_bytes, &input_capacity, error_address);
    if (!input)
    {
        goto finish;
    }
    gtmain_lz_decode(destination, capacity, input, input_capacity, output_bytes);
    result = 0;
finish:
    free(input);
    if (stream)
    {
        fclose(stream);
    }
    if (!result)
    {
        w_u32(error_address, 0);
    }
    w_u8(completion_address, 1);
    return result;
}

/* retain the existing GTMAIN native buffer and capacity ABI */
sint32 gtmain_cd_file_read(uint8 *destination, uint32 capacity, uint32 sector, uint32 bytes)
{
    return gt_native_file_read(destination, capacity, sector, bytes, 0x800B1AB0, 0x80071AE0);
}

sint32 gtmain_cd_file_decode(uint8 *destination, uint32 capacity, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes)
{
    return gt_native_file_decode(destination, capacity, byte_offset, compressed_bytes, output_bytes, 0x800B1AB0, 0x800994C0, 0x80071CA4);
}

/* native GTEND boundary for a bounded guest file-read destination */
sint32 sub_8001508C(uint32 destination, uint32 sector, uint32 bytes)
{
    uint8 *output = bytes ? psx_addr(destination, bytes) : NULL;
    return gt_native_file_read(output, bytes, sector, bytes, 0x80040A48, 0x8001508C);
}

/* native GTEND boundary for a bounded guest LZ destination */
sint32 sub_80015250(uint32 destination, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes)
{
    uint8 *output = output_bytes ? psx_addr(destination, output_bytes) : NULL;
    return gt_native_file_decode(output, output_bytes, byte_offset, compressed_bytes, output_bytes, 0x80040A48, 0x80025FD8, 0x80015250);
}

/* native GTOS boundary for a bounded guest file-read destination */
sint32 sub_8002FEB0(uint32 destination, uint32 sector, uint32 bytes)
{
    uint8 *output = bytes ? psx_addr(destination, bytes) : NULL;
    return gt_native_file_read(output, bytes, sector, bytes, 0x80073AC0, 0x8002FEB0);
}

/* native GTOS boundary for a bounded guest LZ destination */
sint32 sub_80030074(uint32 destination, uint32 byte_offset, uint32 compressed_bytes, uint32 output_bytes)
{
    uint8 *output = output_bytes ? psx_addr(destination, output_bytes) : NULL;
    return gt_native_file_decode(output, output_bytes, byte_offset, compressed_bytes, output_bytes, 0x80073AC0, 0x8004F6A4, 0x80030074);
}

/* native model cancellation; synchronous DATA reads leave no pending CD transfer */
void sub_800189F8(void)
{
    w_u8(0x8004E2D0, 0);
}

/* reuse the GTOS path and errno contract for native sector metadata */
sint32 gtos_native_file_location(uint32 guest_path, uint32 *sector)
{
    const GT_NATIVE_DISC_FILE *file;
    if (!sector)
    {
        gt_draft_failure("GTOS native file location output", 0x80029D78);
    }
    file = gt_native_file_lookup(guest_path, 0x80073B64, 0x80073AC0);
    if (!file)
    {
        return -1;
    }
    *sector = file->sector;
    w_u32(0x80073AC0, 0);
    return 0;
}

/* native DATA load with the original overlay heap and ownership rules */
static uint32 gt_native_file_load_guest(uint32 guest_path, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes, uint32 current_directory, uint32 error_address, uint32 completion_address, uint32 fault_address, uint32 (*allocate)(uint32), uint32 (*release)(uint32))
{
    const GT_NATIVE_DISC_FILE *file;
    uint32 allocation_size, capacity, output_bytes;
    sint32 allocated = 0, status;
    uint8 *output;

    file = gt_native_file_lookup(guest_path, current_directory, error_address);
    if (!file)
    {
        return 0;
    }
    if (!requested_bytes)
    {
        requested_bytes = decoded_bytes ? decoded_bytes : file->bytes;
    }
    allocation_size = requested_bytes;
    if (!destination)
    {
        destination = allocate(allocation_size);
        if (!destination)
        {
            w_u32(error_address, 12);
            return 0;
        }
        allocated = 1;
    }
    if (file->bytes < requested_bytes)
    {
        requested_bytes = file->bytes;
    }
    output_bytes = decoded_bytes ? decoded_bytes : requested_bytes;
    capacity = allocated ? (allocation_size + 15u) & ~15u : output_bytes;
    if (output_bytes > capacity)
    {
        gt_draft_failure("Native overlay file allocation extent", fault_address);
    }
    output = output_bytes ? psx_addr(destination, output_bytes) : NULL;
    if (decoded_bytes)
    {
        status = gt_native_file_decode(output, capacity, file->sector << 11, requested_bytes, decoded_bytes, error_address, completion_address, fault_address);
    }
    else
    {
        status = gt_native_file_read(output, capacity, file->sector, requested_bytes, error_address, fault_address);
    }
    if (status == -1 && allocated)
    {
        (void)release(destination);
        destination = 0;
    }
    return r_u32(error_address) ? 0 : destination;
}

/* native GTEND file load; preserve its independent heap and errno */
uint32 sub_80013820(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes)
{
    return gt_native_file_load_guest(filename, destination, requested_bytes, decoded_bytes, 0x80040AE8, 0x80040A48, 0x80025FD8, 0x80013820, gtend_8001d3c8, gtend_8001d478);
}

/* native GTOS file load; preserve its independent heap and errno */
uint32 sub_8002F1B0(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes)
{
    return gt_native_file_load_guest(filename, destination, requested_bytes, decoded_bytes, 0x80073B64, 0x80073AC0, 0x8004F6A4, 0x8002F1B0, sub_80041DA4, sub_80042164);
}

/* a fixed DATA source cannot recover through the original drive retry loop */
uint32 sub_80011D5C(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes)
{
    uint32 result = sub_80013820(filename, destination, requested_bytes, decoded_bytes);
    if (!result && r_u32(0x80040A48) != 12)
    {
        gt_draft_failure("Required GTEND DATA file", 0x80011D5C);
    }
    return result;
}

/* preserve the out-of-memory return and fail on a persistent file error */
uint32 sub_80029DD4(uint32 filename, uint32 destination, uint32 requested_bytes, uint32 decoded_bytes)
{
    uint32 result = sub_8002F1B0(filename, destination, requested_bytes, decoded_bytes);
    if (!result && r_u32(0x80073AC0) != 12)
    {
        gt_draft_failure("Required GTOS DATA file", 0x80029DD4);
    }
    return result;
}

/* music location uses mounted DATA metadata instead of drive retries */
uint32 gtend_80011d00(void)
{
    const GT_NATIVE_DISC_FILE *file;
    uint32 path;
    (void)gtend_80015f08(1);
    if (!gtend_music_enabled())
    {
        return 0;
    }
    path = gtend_music_path();
    if (!path)
    {
        w_u32(0x80040A48, 2);
        gt_draft_failure("GTEND configured music path", 0x80011D00);
    }
    file = gt_native_file_lookup(path, 0x80040AE8, 0x80040A48);
    if (!file)
    {
        gt_draft_failure("GTEND required music DATA file", 0x80011D00);
    }
    w_u32(0x80040A48, 0);
    w_u32(0x80025FC8, file->sector);
    return file->sector;
}

static const GT_NATIVE_DISC_FILE *gtend_archive_find(uint32 name, uint32 sector, uint32 workspace)
{
    const GT_NATIVE_DISC_FILE *file;
    if (name)
    {
        return gt_native_file_lookup(name, 0x80040AE8, 0x80040A48);
    }
    file = gt_native_disc_find_sector(sector);
    if (!file)
    {
        w_u32(0x80040A48, 2);
    }
    return file;
}

static sint32 gtend_archive_decode(FILE *stream, uint32 destination, uint32 packed_bytes, uint32 decoded_bytes)
{
    return gt_native_archive_decode(stream, destination, packed_bytes, decoded_bytes, 0x80040A48, 0x80025FD8);
}

static void gtend_archive_retry(uint32 owner)
{
    gt_draft_failure("Required GTEND DATA archive", owner);
}

static const GT_NATIVE_ARCHIVE_PROFILE gtend_archive_profile = {0x80040A48, gtend_local_stack_push, gtend_local_stack_pop, gtend_8001d3c8, gtend_8001d478, gtend_archive_find, gtend_archive_decode, gtend_archive_retry};

/* native GTEND archive directory with original guest output ownership */
uint32 gtend_archive_table_load_native(uint32 path, uint32 sector_out, uint32 buffer, uint32 capacity)
{
    return gt_native_archive_table(path, sector_out, buffer, capacity, &gtend_archive_profile, 0x8001396C);
}

/* native GTEND section read with original two stack arguments */
uint32 gtend_archive_section_load_native(uint32 path, uint32 directory, uint32 sector, uint32 index, uint32 destination, uint32 capacity)
{
    return gt_native_archive_section(path, directory, sector, (sint32)index, destination, capacity, &gtend_archive_profile, 0x80013AA8);
}

static const GT_NATIVE_DISC_FILE *gtos_archive_find(uint32 name, uint32 sector, uint32 workspace)
{
    const GT_NATIVE_DISC_FILE *file;
    if (name)
    {
        return gt_native_file_lookup(name, 0x80073B64, 0x80073AC0);
    }
    file = gt_native_disc_find_sector(sector);
    if (!file)
    {
        w_u32(0x80073AC0, 2);
    }
    return file;
}

static sint32 gtos_archive_decode(FILE *stream, uint32 destination, uint32 packed_bytes, uint32 decoded_bytes)
{
    sint32 result;
    if (!decoded_bytes)
    {
        w_u8(0x8004F6A4, 1);
        return 1;
    }
    result = gt_native_archive_decode(stream, destination, packed_bytes, decoded_bytes, 0x80073AC0, 0x8004F6A4);
    if (!result && r_u32(0x80073AC0) == 12)
    {
        w_u8(0x8004F6A4, 1);
    }
    return result;
}

static void gtos_archive_retry(uint32 owner)
{
    gt_draft_failure("Required GTOS DATA archive", owner);
}

static const GT_NATIVE_ARCHIVE_PROFILE gtos_archive_profile = {0x80073AC0, gtos_local_stack_push, gtos_local_stack_pop, sub_80041DA4, sub_80042164, gtos_archive_find, gtos_archive_decode, gtos_archive_retry};

uint32 sub_8002B720(uint32 name, uint32 sector_out, uint32 destination, uint32 capacity)
{
    return gt_native_archive_table(name, sector_out, destination, capacity, &gtos_archive_profile, 0x8002B720);
}

uint32 sub_8002B85C(uint32 name, uint32 directory, uint32 sector, uint32 index, uint32 destination, uint32 capacity)
{
    if (!name)
    {
        w_u32(0x80073AC0, 2);
        gt_draft_failure("GTOS archive section filename", 0x8002B85C);
    }
    return gt_native_archive_section(name, directory, sector, (sint32)index, destination, capacity, &gtos_archive_profile, 0x8002B85C);
}
