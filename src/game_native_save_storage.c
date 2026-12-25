#include "batch.h"
#include <stdlib.h>
#include <string.h>

#define GT_SAVE_HEADER_BYTES 28u
#define GT_SAVE_SECTION_LIMIT 2097152u
#define GT_SAVE_STORAGE_LIMIT (GT_SAVE_HEADER_BYTES + 3u * GT_SAVE_SECTION_LIMIT)

static const uint8 gt_save_magic[8] = {'G', 'T', 'S', 'A', 'V', 'E', '0', '1'};

static uint32 gt_save_word(const uint8 *bytes)
{
    return bytes[0] | ((uint32)bytes[1] << 8) | ((uint32)bytes[2] << 16) |
        ((uint32)bytes[3] << 24);
}

static void gt_save_write_word(uint8 *bytes, uint32 value)
{
    bytes[0] = value;
    bytes[1] = value >> 8;
    bytes[2] = value >> 16;
    bytes[3] = value >> 24;
}

static sint32 gt_save_sections(const uint8 *storage, uint32 bytes,
    const uint8 **sections, uint32 *lengths)
{
    uint32 index, offset;
    for (index = 0; index < 3; ++index) {
        sections[index] = NULL;
        lengths[index] = 0;
    }
    if (!bytes) return 1;
    if (bytes >= 8 && !memcmp(storage, gt_save_magic, 8)) {
        if (bytes < GT_SAVE_HEADER_BYTES || gt_save_word(storage + 8) != bytes ||
            gt_save_word(storage + 12) != 3) return 0;
        offset = GT_SAVE_HEADER_BYTES;
        for (index = 0; index < 3; ++index) {
            uint32 length = gt_save_word(storage + 16 + 4 * index);
            if (length > GT_SAVE_SECTION_LIMIT || length > bytes - offset ||
                (!index && length && length != 27560)) return 0;
            sections[index] = storage + offset;
            lengths[index] = length;
            offset += length;
        }
        return offset == bytes;
    }
    /* retain the existing raw career payload */
    if (bytes != 27560) return 0;
    sections[GT_NATIVE_SAVE_CAREER] = storage;
    lengths[GT_NATIVE_SAVE_CAREER] = bytes;
    return 1;
}

sint32 gt_native_load_payload(uint32 kind, void *destination, sint32 capacity)
{
    uint8 *storage;
    const uint8 *sections[3];
    uint32 lengths[3];
    sint32 bytes, result;

    if (kind >= 3 || !destination || capacity <= 0) return -1;
    storage = malloc(GT_SAVE_STORAGE_LIMIT);
    if (!storage) return -1;
    bytes = xport_load(storage, GT_SAVE_STORAGE_LIMIT);
    result = bytes;
    if (bytes > 0) {
        if (!gt_save_sections(storage, bytes, sections, lengths) ||
            lengths[kind] > (uint32)capacity) result = -1;
        else {
            result = lengths[kind];
            if (result) memcpy(destination, sections[kind], lengths[kind]);
        }
    }
    free(storage);
    return result;
}

sint32 gt_native_save_payload(uint32 kind, const void *payload, sint32 size)
{
    uint8 *storage, *output;
    const uint8 *sections[3];
    uint32 lengths[3];
    uint32 index, total, offset;
    /* a null replay payload removes that section */
    uint32 clearing = kind == GT_NATIVE_SAVE_REPLAY && !payload && size == 0;
    sint32 bytes, result;

    if (kind >= 3 || (!clearing && (!payload || size <= 0)) ||
        (uint32)size > GT_SAVE_SECTION_LIMIT ||
        (kind == GT_NATIVE_SAVE_CAREER && size != 27560)) return -1;
    storage = malloc(GT_SAVE_STORAGE_LIMIT);
    if (!storage) return -1;
    bytes = xport_load(storage, GT_SAVE_STORAGE_LIMIT);
    if (bytes < 0 || !gt_save_sections(storage, bytes, sections, lengths)) {
        free(storage);
        return -1;
    }
    if (clearing && !lengths[kind]) {
        free(storage);
        return 0;
    }
    sections[kind] = payload;
    lengths[kind] = size;
    if (!lengths[GT_NATIVE_SAVE_SETTINGS] && !lengths[GT_NATIVE_SAVE_REPLAY] &&
        lengths[GT_NATIVE_SAVE_CAREER]) {
        result = xport_save(sections[GT_NATIVE_SAVE_CAREER], lengths[GT_NATIVE_SAVE_CAREER]);
        free(storage);
        return result;
    }
    total = GT_SAVE_HEADER_BYTES;
    for (index = 0; index < 3; ++index) {
        total += lengths[index];
    }
    output = malloc(total);
    if (!output) {
        free(storage);
        return -1;
    }
    memcpy(output, gt_save_magic, 8);
    gt_save_write_word(output + 8, total);
    gt_save_write_word(output + 12, 3);
    offset = GT_SAVE_HEADER_BYTES;
    for (index = 0; index < 3; ++index) {
        gt_save_write_word(output + 16 + 4 * index, lengths[index]);
        if (lengths[index]) memcpy(output + offset, sections[index], lengths[index]);
        offset += lengths[index];
    }
    result = xport_save(output, total);
    free(output);
    free(storage);
    return result;
}
