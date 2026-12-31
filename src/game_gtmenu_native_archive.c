#include "game_native_archive.h"
#include "batch.h"
#include "game_native_assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef GT_NATIVE_DISC_FILE GT_MENU_ARCHIVE_FILE;

static const GT_MENU_ARCHIVE_FILE *gtmenu_archive_find(uint32 name, uint32 sector, uint32 path_workspace)
{
    const GT_MENU_ARCHIVE_FILE *file;
    if (name)
    {
        char path[128];
        uint32 length;
        if (!sub_80045958(path_workspace, name))
        {
            return NULL;
        }
        for (length = 0; length < sizeof(path); ++length)
        {
            path[length] = r_u8(path_workspace + length);
            if (!path[length])
            {
                break;
            }
        }
        if (length == sizeof(path))
        {
            w_u32(0x8007B630, 78);
            return NULL;
        }
        file = gt_native_disc_find_path(path);
    }
    else
    {
        file = gt_native_disc_find_sector(sector);
    }
    if (!file)
    {
        w_u32(0x8007B630, 2);
    }
    return file;
}

static sint32 gtmenu_archive_read_guest(FILE *stream, uint32 destination, uint32 bytes)
{
    uint8 block[2048];
    while (bytes)
    {
        uint32 count = bytes < sizeof(block) ? bytes : sizeof(block);
        if (xport_fread(block, 1, count, stream) != count || !xport_guest_copy(xport_guest_ref(destination), xport_host_ref(block), count))
        {
            return 0;
        }
        destination += count;
        bytes -= count;
    }
    return 1;
}

uint32 gt_native_archive_table(uint32 name, uint32 sector_address, uint32 destination, uint32 bytes, const GT_NATIVE_ARCHIVE_PROFILE *profile, uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame = profile->push(128, owner);
    const sint32 supplied_buffer = destination && bytes;
    uint32 result = 0;
    for (;;)
    {
        const GT_MENU_ARCHIVE_FILE *file;
        FILE *stream = NULL;
        uint32 sector = name ? 0 : r_u32(sector_address);
        uint32 offset, allocation = 0, read_bytes = bytes;
        w_u32(profile->error_address, 5);
        file = profile->find(name, sector, frame.address);
        if (!file)
        {
            goto retry;
        }
        if (name)
        {
            sector = file->sector;
            w_u32(sector_address, sector);
        }
        offset = (sector - file->sector) * 2048;
        stream = gt_native_disc_open(file, offset, profile->error_address);
        if (!stream)
        {
            goto retry;
        }
        if (!supplied_buffer)
        {
            uint8 header[16];
            sint16 records;
            if (sizeof(header) > file->bytes - offset || xport_fread(header, 1, sizeof(header), stream) != sizeof(header))
            {
                goto read_failed;
            }
            memcpy(&records, header + 14, sizeof(records));
            read_bytes = (uint32)(sint32)records * 12 + 16;
            allocation = profile->allocate(read_bytes);
            if (!allocation)
            {
                w_u32(profile->error_address, 12);
                fclose(stream);
                break;
            }
            if (fseek(stream, (long)offset, SEEK_SET))
            {
                goto read_failed;
            }
            destination = allocation;
        }
        if (read_bytes > file->bytes - offset || !gtmenu_archive_read_guest(stream, destination, read_bytes))
        {
            goto read_failed;
        }
        fclose(stream);
        w_u32(profile->error_address, 0);
        result = destination;
        break;
    read_failed:
        w_u32(profile->error_address, 5);
    retry:
        if (stream)
        {
            fclose(stream);
        }
        if (allocation)
        {
            profile->release(allocation);
        }
        profile->retry(owner);
    }
    profile->pop(frame);
    return result;
}

sint32 gt_native_archive_decode(FILE *stream, uint32 destination, uint32 packed_bytes, uint32 decoded_bytes, uint32 error_address, uint32 completion_address)
{
    uint32 input_capacity;
    uint8 *input = gt_native_disc_read_packed(stream, packed_bytes, decoded_bytes, &input_capacity, error_address);
    if (!input)
    {
        if (r_u32(error_address) != 12)
        {
            w_u8(completion_address, 1);
        }
        return 0;
    }
    if (decoded_bytes)
    {
        uint8 *output = psx_addr(destination, decoded_bytes);
        gtmain_lz_decode(output, decoded_bytes, input, input_capacity, decoded_bytes);
    }
    free(input);
    w_u8(completion_address, 1);
    return 1;
}

uint32 gt_native_archive_section(uint32 name, uint32 archive, uint32 sector, sint32 index, uint32 destination, uint32 capacity, const GT_NATIVE_ARCHIVE_PROFILE *profile, uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame = profile->push(128, owner);
    uint32 result = 0, owned = 0;
    for (;;)
    {
        const GT_MENU_ARCHIVE_FILE *file;
        FILE *stream = NULL;
        uint32 decoded, offset, packed, flags = 0, base_sector = sector;
        uint64 file_offset;
        w_u32(profile->error_address, 5);
        file = profile->find(name, sector, frame.address);
        if (!file)
        {
            goto retry;
        }
        if (archive)
        {
            uint32 record = archive + (uint32)index * 12;
            decoded = r_u32(record + 24);
            offset = r_u32(record + 16);
            packed = r_u32(record + 20);
        }
        else
        {
            uint8 header[16], record[12];
            uint32 record_offset = (uint32)index * 12 + 16;
            base_sector = file->sector;
            stream = gt_native_disc_open(file, 0, profile->error_address);
            if (!stream)
            {
                goto retry;
            }
            if (file->bytes < sizeof(header) || xport_fread(header, 1, sizeof(header), stream) != sizeof(header))
            {
                goto read_failed;
            }
            if (index < 0 || record_offset > file->bytes || sizeof(record) > file->bytes - record_offset || fseek(stream, (long)record_offset, SEEK_SET) || xport_fread(record, 1, sizeof(record), stream) != sizeof(record))
            {
                goto read_failed;
            }
            /* read the true header and full record across sector boundaries */
            memcpy(&flags, header + 12, 2);
            memcpy(&decoded, record + 8, 4);
            memcpy(&offset, record, 4);
            memcpy(&packed, record + 4, 4);
            fclose(stream);
            stream = NULL;
        }
        if (capacity && capacity < decoded)
        {
            decoded = capacity;
        }
        if (!destination)
        {
            destination = profile->allocate(decoded);
            if (!destination)
            {
                w_u32(profile->error_address, 12);
                break;
            }
            owned = 1;
        }
        if (archive)
        {
            flags = r_u16(archive + 12);
        }
        if (base_sector < file->sector)
        {
            goto read_failed;
        }
        file_offset = (uint64)(base_sector - file->sector) * 2048;
        file_offset += flags & 0x8000 ? offset : offset & ~2047u;
        if (file_offset > file->bytes || (flags & 0x8000 ? packed : decoded) > file->bytes - file_offset)
        {
            goto read_failed;
        }
        stream = gt_native_disc_open(file, (uint32)file_offset, profile->error_address);
        if (!stream)
        {
            goto retry;
        }
        if (flags & 0x8000)
        {
            if (!profile->decode(stream, destination, packed, decoded))
            {
                if (r_u32(profile->error_address) == 12)
                {
                    fclose(stream);
                    if (owned)
                    {
                        profile->release(destination);
                    }
                    break;
                }
                goto retry;
            }
        }
        else if (!gtmenu_archive_read_guest(stream, destination, decoded))
        {
            goto read_failed;
        }
        fclose(stream);
        w_u32(profile->error_address, 0);
        result = destination;
        break;
    read_failed:
        w_u32(profile->error_address, 5);
    retry:
        if (stream)
        {
            fclose(stream);
        }
        profile->retry(owner);
    }
    profile->pop(frame);
    return result;
}

static sint32 gtmenu_archive_decode(FILE *stream, uint32 destination, uint32 packed_bytes, uint32 decoded_bytes)
{
    return gt_native_archive_decode(stream, destination, packed_bytes, decoded_bytes, 0x8007B630, 0x80073E28);
}

static void gtmenu_archive_retry(uint32 owner)
{
    gtend_runtime_noop();
}

static const GT_NATIVE_ARCHIVE_PROFILE gtmenu_archive_profile = {0x8007B630, gtmenu_local_stack_push, gtmenu_local_stack_pop, sub_800452F8, sub_8004526C, gtmenu_archive_find, gtmenu_archive_decode, gtmenu_archive_retry};

uint32 sub_80030FF8(uint32 name, uint32 sector_address, uint32 destination, uint32 bytes)
{
    return gt_native_archive_table(name, sector_address, destination, bytes, &gtmenu_archive_profile, 0x80030FF8);
}

uint32 sub_80031134(uint32 name, uint32 archive, uint32 sector, sint32 index, uint32 destination, uint32 capacity)
{
    return gt_native_archive_section(name, archive, sector, index, destination, capacity, &gtmenu_archive_profile, 0x80031134);
}
