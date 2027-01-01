#include <string.h>
#include <stdlib.h>

#include "save.h"
#include "arcade_audio.h"
#include "arcade_scenes.h"
#include "game_services.h"
#include "menu_versus.h"
#include "game_runtime.h"
#include "xport_trace.h"
#include "game_state.h"

uint32 profile_autoload_reset(void)
{
    arcade_selection.autoload_complete = 0;
    return 0;
}

sint32 profile_load(void)
{
    PROFILE_FILE *payload = temp_acquire(sizeof(PROFILE_FILE));
    sint32 size, copied;

    size = save_section_load(SAVE_CAREER, payload, 27560);
    if (size != 27560)
    {
        temp_release(payload);
        return size ? -1 : 0;
    }
    copied = arcade_profile_import(payload);
    temp_release(payload);
    if (!copied)
        return -1;
    arcade_volume_apply();
    return 1;
}

sint32 profile_action(uint32 loading)
{
    if (loading)
        return profile_load();
    arcade_profile_export();
    return save_section_store(SAVE_CAREER, &arcade_status.profile, 27560);
}

uint32 profile_autoload(void)
{
    sint32 loaded;
    if (arcade_selection.autoload_complete)
        return 4;
    loaded = profile_load();
    arcade_selection.autoload_complete = 1;
    return (loaded > 0 ? 3 : loaded == 0 ? 4 : 5);
}

void autoload_begin(uint8 restore)
{
    profile_autoload_reset();
    profile_autoload();
    if (!restore)
    {
        arcade_selection.language = arcade_status.language ? arcade_status.language : 1;
    }
}

sint32 menu_save_execute(uint32 writing)
{
    PROFILE_FILE *payload;
    sint32 result, count;
    payload = temp_acquire(sizeof(*payload));
    if (writing)
    {
        count = (sint16)menu_status.profile.career.count;
        if (count < 0 || count > 100 || menu_status.profile.career.selected < -1 || menu_status.profile.career.selected >= count)
            result = -1;
        else
        {
            save_payload_export(payload);
            result = save_section_store(SAVE_CAREER, payload, sizeof(*payload));
        }
    }
    else
    {
        result = save_section_load(SAVE_CAREER, payload, sizeof(*payload));
        if (result > 0)
        {
            if (result != 27560 || !save_payload_valid(payload))
                result = -1;
            else
            {
                count = (sint16)payload->career.count;
                if (count < 0 || count > 100 || payload->career.selected < -1 || payload->career.selected >= count && !(!count && !payload->career.selected && !payload->career.sessions))
                    result = -1;
                else
                {
                    loaded_payload_apply(payload);
                    result = 1;
                }
            }
        }
    }
    temp_release(payload);
    return result;
}

uint32 versus_cancel_retry(VERSUS_MENU *state, uint32 column, uint8 *ordering, MENU_BOX rectangle)
{
    VERSUS_PLAYER *slot;
    if (column >= 2)
        game_failure("Versus native save player", column);
    slot = &state->players[column];
    /* cancel the omitted card retry prompt through the existing game exit state */
    if (slot->phase == 1)
    {
        slot->choice = 1;
        slot->phase = 4;
    }
    return 0;
}

sint32 race_settings_execute(uint32 loading)
{
    uint8 payload[100];
    CAR_SETUP *current = &race_roster.setup[0];
    uint32 checksum;
    if (loading)
    {
        sint32 result = save_section_load(SAVE_SETTINGS, payload, sizeof(payload));
        if (result <= 0)
            return result;
        if (result != (sint32)sizeof(payload))
            return -1;
        memcpy(&checksum, payload + sizeof(*current), sizeof(checksum));
        if (data_checksum(payload, sizeof(*current)) != checksum)
            return -1;
        SAVED_SETUP entry;
        memcpy(&entry.setup, payload, sizeof(entry.setup));
        return saved_setting_restore(&entry, 0) ? 1 : -1;
    }
    memcpy(payload, current, sizeof(*current));
    checksum = data_checksum(payload, sizeof(*current));
    memcpy(payload + sizeof(*current), &checksum, sizeof(checksum));
    return save_section_store(SAVE_SETTINGS, payload, sizeof(payload));
}

#define GT_SAVE_HEADER_BYTES 28u
#define GT_SAVE_SECTION_LIMIT 2097152u
#define GT_SAVE_STORAGE_LIMIT (GT_SAVE_HEADER_BYTES + 3u * GT_SAVE_SECTION_LIMIT)

static const uint8 gt_save_magic[8] = {'G', 'T', 'S', 'A', 'V', 'E', '0', '1'};

static uint32 save_word_read(const uint8 *bytes)
{
    return bytes[0] | (uint32)bytes[1] << 8 | (uint32)bytes[2] << 16 | (uint32)bytes[3] << 24;
}

static void save_word_write(uint8 *bytes, uint32 value)
{
    bytes[0] = value;
    bytes[1] = value >> 8;
    bytes[2] = value >> 16;
    bytes[3] = value >> 24;
}

static sint32 save_sections_parse(const uint8 *storage, uint32 bytes, const uint8 **sections, uint32 *lengths)
{
    uint32 index, offset;
    for (index = 0; index < 3; ++index)
    {
        sections[index] = NULL;
        lengths[index] = 0;
    }
    if (!bytes)
        return 1;
    if (bytes >= 8 && !memcmp(storage, gt_save_magic, 8))
    {
        if (bytes < GT_SAVE_HEADER_BYTES || save_word_read(storage + 8) != bytes || save_word_read(storage + 12) != 3)
            return 0;
        offset = GT_SAVE_HEADER_BYTES;
        for (index = 0; index < 3; ++index)
        {
            uint32 length = save_word_read(storage + 16 + 4 * index);
            if (length > GT_SAVE_SECTION_LIMIT || length > bytes - offset || !index && length && length != 27560)
                return 0;
            sections[index] = storage + offset;
            lengths[index] = length;
            offset += length;
        }
        return offset == bytes;
    }
    /* retain the existing raw career payload */
    if (bytes != 27560)
        return 0;
    sections[SAVE_CAREER] = storage;
    lengths[SAVE_CAREER] = bytes;
    return 1;
}

sint32 save_section_load(uint32 kind, void *destination, sint32 capacity)
{
    uint8 *storage;
    const uint8 *sections[3];
    uint32 lengths[3];
    sint32 bytes, result;

    if (kind >= 3 || !destination || capacity <= 0)
        return -1;
    storage = malloc(GT_SAVE_STORAGE_LIMIT);
    if (!storage)
        return -1;
    bytes = xport_load(storage, GT_SAVE_STORAGE_LIMIT);
    result = bytes;
    if (bytes > 0)
    {
        if (!save_sections_parse(storage, bytes, sections, lengths) || lengths[kind] > (uint32)capacity)
            result = -1;
        else
        {
            result = lengths[kind];
            if (result)
                memcpy(destination, sections[kind], lengths[kind]);
        }
    }
    free(storage);
    return result;
}

sint32 save_section_store(uint32 kind, const void *payload, sint32 size)
{
    uint8 *storage, *output;
    const uint8 *sections[3];
    uint32 lengths[3];
    uint32 index, total, offset;
    /* a null replay payload removes that section */
    uint32 clearing = kind == SAVE_REPLAY && !payload && size == 0;
    sint32 bytes, result;

    if (kind >= 3 || !clearing && (!payload || size <= 0) || (uint32)size > GT_SAVE_SECTION_LIMIT || kind == SAVE_CAREER && size != 27560)
        return -1;
    storage = malloc(GT_SAVE_STORAGE_LIMIT);
    if (!storage)
        return -1;
    bytes = xport_load(storage, GT_SAVE_STORAGE_LIMIT);
    if (bytes < 0 || !save_sections_parse(storage, bytes, sections, lengths))
    {
        free(storage);
        return -1;
    }
    if (clearing && !lengths[kind])
    {
        free(storage);
        return 0;
    }
    sections[kind] = payload;
    lengths[kind] = size;
    if (!lengths[SAVE_SETTINGS] && !lengths[SAVE_REPLAY] && lengths[SAVE_CAREER])
    {
        result = xport_save(sections[SAVE_CAREER], lengths[SAVE_CAREER]);
        free(storage);
        return result;
    }
    total = GT_SAVE_HEADER_BYTES;
    total += lengths[0];
    total += lengths[1];
    total += lengths[2];
    output = malloc(total);
    if (!output)
    {
        free(storage);
        return -1;
    }
    memcpy(output, gt_save_magic, 8);
    save_word_write(output + 8, total);
    save_word_write(output + 12, 3);
    offset = GT_SAVE_HEADER_BYTES;
    for (index = 0; index < 3; ++index)
    {
        save_word_write(output + 16 + 4 * index, lengths[index]);
        if (lengths[index])
            memcpy(output + offset, sections[index], lengths[index]);
        offset += lengths[index];
    }
    result = xport_save(output, total);
    free(output);
    free(storage);
    return result;
}
