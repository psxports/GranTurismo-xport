#include <string.h>

#include "game_state.h"
#include "psx_gpu.h"
#include "stream.h"
#include "car_catalog.h"
#include "menu_resources.h"
#include "menu_session.h"
#include "render.h"
#include "game_services.h"

static uint8 car_database[483804];
CAR_INFO car_info;

const uint8 *part_record(const PART_SECTION *section, uint32 id)
{
    if (!id || id > section->count)
        game_failure("part id", id);
    return section->records + (id - 1) * section->stride;
}

const char *car_model_code(uint32 id)
{
    const char *code = (const char *)part_record(&car_info.sections[13], id);
    if (code[5])
        game_failure("model code length", id);
    return code;
}

/* GTMAIN.EXE 80072220 */
const char *car_archive_path_get(void)
{
    static char path[32];
    return environment_field_get("carinf.file", 0, path, sizeof(path));
}

/* GTMAIN.EXE 80072250 */
sint32 car_archive_decoded_size(void)
{
    char size[16];
    const char *value = environment_field_get("carinf.file", 1, size, sizeof(size));
    return value ? string_decimal_parse(value) : 0;
}

/* GTMAIN.EXE 80031E04 */
void race_instrument_bank_load(SOUND_BANK *bank)
{
    race_instrument_load(bank, 0x2C800, 2);
}

static void race_database_read(const char *path, uint8 *output, uint32 size)
{
    while (!cd_file_load(path, output, size, size, size))
    {
        if (race_file_error == 12)
            game_failure("car database memory", size);
        cd_file_retry_hook();
    }
}

/* GTMAIN.EXE 8006C144 */
void car_archive_records_load(void)
{
    const char *path = car_archive_path_get();
    uint32 size = car_archive_decoded_size();
    car_database_load(path, size, race_database_read, resource_section_relocate);
}

void car_database_load(const char *path, uint32 size, void (*read_file)(const char *, uint8 *, uint32), void (*bind)(PART_SECTION *, const uint8 *, uint32))
{
    if (size != sizeof(car_database))
        game_failure("car database size", size);
    read_file(path, car_database, size);
    uint16 count;
    memcpy(&count, car_database + 14, 2);
    if (count != 39)
        game_failure("car database sections", count);
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 offset, bytes;
        memcpy(&offset, car_database + 16 + 12 * i, 4);
        memcpy(&bytes, car_database + 20 + 12 * i, 4);
        if (offset > size || bytes > size - offset)
            game_failure("car section range", i);
        PART_SECTION *section = &car_info.sections[i];
        bind(section, car_database + offset, bytes);
        static const uint16 strides[39] = {108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 108, 424, 20, 32, 24, 28, 24, 24, 32, 32, 20, 68, 32, 20, 36, 36, 32, 20, 32, 20, 20, 72, 20, 56, 200, 8, 84};
        if (section->stride != strides[i])
            game_failure("model record size", i);
    }
}

static void projection_normalize(uint32 *scratch)
{
    sint16 pair[2];
    memcpy(pair, scratch, sizeof(pair));
    vector_normalize_xy(pair);
    memcpy(scratch, pair, sizeof(pair));
}

static void stream_alternate_sync(uint8 status, uint8 *response)
{
    race_stream_alternate_sync(status, response);
}

static void stream_default_sync(uint8 status, uint8 *response)
{
    race_cd_default_sync(status, response);
}

/* GTMAIN.EXE 8007A368 */
void frame_display_apply(uint32 alternate)
{
    PutDispEnv(&race_frame.screens[alternate ? race_frame.draw : race_frame.display]);
}

/* GTMAIN.EXE 8006F7DC */
void frame_draw_apply(uint32 alternate, FRAME_BUFFERS *frame)
{
    PutDrawEnv(&frame->canvases[alternate ? frame->draw : frame->display]);
}

/* GTMAIN.EXE 8006F7DC */
void race_frame_draw_apply(uint32 alternate)
{
    FUNCTION_MARKER(0x8006F7DC, "GTMAIN.EXE");
    frame_draw_apply(alternate, &race_frame);
}

/* GTMAIN.EXE 8007A1D4 */
void frame_environments_apply(void)
{
    frame_display_apply(0);
    race_frame_draw_apply(1);
}

/* GTMAIN.EXE 8006F838 */
sint32 race_ordering_node_insert(ORDERING_LAYER *node)
{
    FUNCTION_MARKER(0x8006F838, "GTMAIN.EXE");
    if (!ordering_node_insert(node, &race_frame.ordering))
        return 0;
    race_ordering_partition();
    return 1;
}

/* GTMAIN.EXE 8007A04C */
sint32 projection_horizontal(SCENE_VIEW *context)
{
    uint32 scratch[8];
    sint32 left = context->left, right = context->right;
    sint32 center = context->center_x, margin = context->margin_x;
    sint32 depth = context->distance;
    right = right - center + margin;
    scratch[0] = (uint16)(left - center - margin) | (uint32)(uint16)depth << 16;
    projection_normalize(scratch);
    context->horizontal.v[1] = 0;
    context->horizontal.v[0] = (uint16)(scratch[0] >> 16);
    context->horizontal.v[2] = (uint16) - ((sint16)scratch[0]);
    scratch[0] = (uint16)right | (uint32)(uint16)depth << 16;
    projection_normalize(scratch);
    context->horizontal.v[4] = 0;
    context->horizontal.v[6] = 0;
    context->horizontal.v[7] = 0;
    context->horizontal.v[8] = 4096;
    context->horizontal.v[3] = (uint16) - ((sint16)(scratch[0] >> 16));
    context->horizontal.v[5] = (uint16)scratch[0];
    return 4096;
}

/* GTMAIN.EXE 8007A110 */
sint32 projection_vertical(SCENE_VIEW *context)
{
    uint32 scratch[8];
    sint32 top = context->top, bottom = context->bottom;
    sint32 center = context->center_y, margin = context->margin_y;
    sint32 depth = context->distance;
    bottom = bottom - center + margin;
    scratch[0] = (uint16)(top - center - margin) | (uint32)(uint16)depth << 16;
    projection_normalize(scratch);
    context->vertical.v[0] = 0;
    context->vertical.v[1] = (uint16)(scratch[0] >> 16);
    context->vertical.v[2] = (uint16) - ((sint16)scratch[0]);
    scratch[0] = (uint16)bottom | (uint32)(uint16)depth << 16;
    projection_normalize(scratch);
    context->vertical.v[3] = 0;
    context->vertical.v[6] = 0;
    context->vertical.v[7] = 0;
    context->vertical.v[8] = 0xF000;
    context->vertical.v[4] = (uint16) - ((sint16)(scratch[0] >> 16));
    context->vertical.v[5] = (uint16)scratch[0];
    return -4096;
}

/* GTMAIN.EXE 8007A314 */
const char *cd_directory_name_get(uint32 entry)
{
    return catalog_music(entry)->code;
}

/* GTMAIN.EXE 8007A3BC */
void pad_system_init(void)
{
    pad_bus = (PAD_BUS){0};
    PadInitDirect(pad_bus.live[0], pad_bus.live[1]);
    xport_input_init();
    PadStartCom();
}

/* GTMAIN.EXE 8006F92C */
void race_stream_callbacks_install(void)
{
    FUNCTION_MARKER(0x8006F92C, "GTMAIN.EXE");
    stream_callbacks_install(&race_stream.complete, stream_alternate_sync, race_stream_ready);
}

/* GTMAIN.EXE 8006F96C */
sint32 race_stream_callbacks_restore(void)
{
    FUNCTION_MARKER(0x8006F96C, "GTMAIN.EXE");
    return stream_callbacks_restore(&race_stream.state, stream_default_sync);
}

static void race_pause_scale(uint32 shift)
{
    audio_output_scale(shift);
}

static sint32 pause_command(void)
{
    return cd_command_send(9, NULL);
}

/* GTMAIN.EXE 8006F9A4 */
sint32 race_stream_pause(void)
{
    FUNCTION_MARKER(0x8006F9A4, "GTMAIN.EXE");
    return stream_pause(race_pause_scale, pause_command);
}

/* GTMAIN.EXE 8006F9D0 */
sint32 race_stream_filter_apply(void)
{
    FUNCTION_MARKER(0x8006F9D0, "GTMAIN.EXE");
    return stream_filter_apply(&race_stream, audio_output_scale, cd_command_send);
}

RENDER_LAYERS render_layers;

void ordering_init(ORDERING_TABLE *table, uint32 *storage, uint32 count)
{
    if (!count || count > 0x80000 || !gpu_register_packet_range(storage, count * 8))
        game_failure("ordering storage", count);
    *table = (ORDERING_TABLE){
        .base = {(uint8 *)storage, (uint8 *)(storage + count)},
          .capacity = count
    };
}

uint8 *ordering_end(const ORDERING_TABLE *table, uint32 index)
{
    if (index >= 2)
        game_failure("ordering table index", index);
    return table->base[index] + 4 * table->capacity - 4;
}

void ordering_partition(ORDERING_TABLE *table)
{
    uint32 offset = 0;
    for (ORDERING_LAYER *layer = table->head; layer; layer = layer->next)
    {
        layer->current = layer->base[0] = table->base[0] + offset;
        layer->base[1] = table->base[1] + offset;
        offset += layer->count * 4;
    }
}

uint32 ordering_select(ORDERING_TABLE *table, uint32 index, uint32 empty_result)
{
    if (index >= 2)
        game_failure("ordering layer index", index);
    for (ORDERING_LAYER *layer = table->head; layer; layer = layer->next)
    {
        layer->current = layer->base[index];
    }
    return table->head ? index * 4 : empty_result;
}

uint32 ordering_node_insert(ORDERING_LAYER *layer, ORDERING_TABLE *table)
{
    ORDERING_LAYER *previous = NULL, *next = table->head;
    if (table->capacity < table->used + layer->count)
        return 0;
    table->used += layer->count;
    while (next && next->priority <= layer->priority)
    {
        previous = next;
        next = next->next;
    }
    if (previous)
        previous->next = layer;
    else
        table->head = layer;
    if (next)
        next->previous = layer;
    layer->previous = previous;
    layer->next = next;
    return 1;
}

uint32 stream_callbacks_restore(uint8 *state, void (*sync)(uint8 status, uint8 *result))
{
    CdSyncCallback(sync);
    CdReadyCallback(NULL);
    *state = 0;
    return 0;
}

sint32 stream_pause(void (*scale)(uint32 shift), sint32 (*command)(void))
{
    scale(7);
    return command();
}

void stream_callbacks_install(uint8 *complete, void (*sync)(uint8 status, uint8 *result), void (*ready)(uint8 status, uint8 *result))
{
    *complete = 0;
    CdSyncCallback(sync);
    CdReadyCallback(ready);
}

uint32 stream_filter_apply(CD_STREAM *stream, sint32 (*scale)(uint32 shift), sint32 (*command)(uint8 command, uint8 *parameter))
{
    uint8 parameter[8];
    parameter[0] = stream->filter;
    parameter[1] = stream->channel;
    scale(0u);
    command(13u, parameter);
    stream->complete = 0;
    stream->state = 11;
    return 11;
}

/* GTMAIN.EXE 8007C09C */
/* GTMENU.EXE 80045C78 */
sint32 string_decimal_parse(const char *source)
{
    sint32 value = (sint8)*source, sign;
    uint32 result = 0;
    while (value == 9 || value == 32)
    {
        value = (sint8) * ++source;
    }
    sign = value;
    if (sign == 43 || sign == 45)
        ++source;
    for (;;)
    {
        value = (sint8)*source++;
        if (value - 48u >= 10)
            break;
        result = 10 * result - 48 + value;
    }
    return (sign == 45 ? 0 - result : result);
}

/* GTMAIN.EXE 8007D344 */
const char *environment_find(const char *name, uint32 length)
{
    return catalog_setting(name, length);
}

/* GTMAIN.EXE 8007BCB4 */
const char *environment_value_get(const char *name)
{
    uint32 length = (uint32)strlen(name);
    const char *entry = environment_find(name, length);
    return entry ? entry + length + 1 : NULL;
}

/* GTMAIN.EXE 8007C13C */
const char *environment_field_get(const char *name, sint32 index, char *destination, uint32 capacity)
{
    const char *source = environment_value_get(name);
    return catalog_field(source, index, destination, capacity);
}

/* GTMAIN.EXE 8007D06C */
sint32 race_path_separator(sint8 character)
{
    return character == 47 || character == 92;
}

/* GTMAIN.EXE 8007D320 */
uint32 environment_reset(void)
{
    FUNCTION_MARKER(0x8007D320, "GTMAIN.EXE");
    return runtime_environment_reset();
}

uint32 runtime_environment_reset(void)
{
    system_catalog.settings[0] = 0;
    system_catalog.course_count = system_catalog.model_count = 0;
    system_catalog.music_count = system_catalog.video_count = 0;
    return 1;
}

sint32 menu_car_lookup(const char *name)
{
    FUNCTION_MARKER(0x80031380, "GTMENU.EXE");
    return car_find(name);
}

const CAR_INFO *menu_car_archive_load(void)
{
    FUNCTION_MARKER(0x80031590, "GTMENU.EXE");
    const char *path = menu_car_archive_path_get();
    uint32 size = menu_car_archive_size();
    car_database_load(path, size, menu_database_read, menu_car_section_bind);
    return &car_info;
}

const char *menu_car_archive_path_get(void)
{
    FUNCTION_MARKER(0x800368B0, "GTMENU.EXE");
    static char path[32];
    return menu_setting_field("carinf.file", 0, path, sizeof(path));
}

sint32 menu_car_archive_size(void)
{
    FUNCTION_MARKER(0x800368E0, "GTMENU.EXE");
    char size[16];
    const char *value = menu_setting_field("carinf.file", 1, size, sizeof(size));
    return value ? string_decimal_parse(value) : 0;
}

void menu_car_section_bind(PART_SECTION *section, const uint8 *data, uint32 bytes)
{
    FUNCTION_MARKER(0x80036914, "GTMENU.EXE");
    resource_section_relocate(section, data, bytes);
}
