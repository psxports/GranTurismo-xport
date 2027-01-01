#include <string.h>

#include "game_state.h"
#include "game_services.h"
#include "psx_spu.h"
#include "stream.h"

/* GTMAIN.EXE 8002AD3C */
void race_stream_resume(void)
{
    stream_mode_set(0);
    race_stream_start(((sint8)race_session.stream_entry), ((sint8)race_session.stream_parameter));
    race_sound_callbacks_active();
}

/* GTMAIN.EXE 80083908 */
sint32 cd_descriptor_sector(const uint8 *descriptor)
{
    uint32 minute = descriptor[0], second = descriptor[1];
    uint32 seconds = 60 * (10 * (minute >> 4) + (minute & 15));
    seconds += 10 * (second >> 4) + (second & 15);
    return seconds * 75 + 10 * ((uint32)descriptor[2] >> 4) + (descriptor[2] & 15) - 150;
}

/* GTMAIN.EXE 8006EFDC */
sint32 music_sector_init(void)
{
    uint8 descriptor[24];
    sint32 result;
    spu_control_bit(1);
    result = music_track_count_get();
    if (result)
    {
        do
        {
            const char *path = music_file();
            result = cd_file_query(path, descriptor);
        } while (result);
        result = cd_descriptor_sector(descriptor);
        race_stream.music_sector = result;
    }
    return result;
}

/* GTMAIN.EXE 8002AD7C */
sint32 race_audio_stop_wait(void)
{
    race_sound_callbacks_stopped();
    return stream_stop_wait(1);
}

/* GTMAIN.EXE 80070E9C */
const char *race_sound_path_get(void)
{
    return environment_value_get("sound");
}

/* GTMAIN.EXE 8007DE18 */
void sound_voice_tick_if_enabled(void)
{
    if (menu_mixer.enabled)
        voices_commit();
}

static uint32 sync_filter(void);

/* GTMAIN.EXE 8006FB2C */
static void stream_status_error(uint8 status, uint32 response)
{
    /* apply the fixed-disc policy */
    if (status != 5 || response & 0x10)
        return;
    if (response & 1)
    {
        if (race_stream.state == 15)
            race_stream.state = (uint8)16;
        else
            stream_stop_request();
    }
}

/* GTMAIN.EXE 8006FA28 */
sint32 stream_stop_request(void)
{
    FUNCTION_MARKER(0x8006FA28, "GTMAIN.EXE");
    return stream_pause_state(&race_stream.state, 9, race_stream_pause);
}

/* GTMAIN.EXE 8006FA54 */
sint32 stream_restart_request(void)
{
    FUNCTION_MARKER(0x8006FA54, "GTMAIN.EXE");
    return stream_pause_state(&race_stream.state, 10, race_stream_pause);
}

static uint32 stream_position_stop(void)
{
    return stream_stop_request();
}

static uint32 stream_position_restart(void)
{
    return stream_restart_request();
}

static const GT_STREAM_POSITION_PROFILE race_stream_position_profile = {&race_stream, stream_position_stop, stream_position_restart};

/* GTMAIN.EXE 8006FA80 */
sint32 race_stream_position_update(const uint8 *position)
{
    FUNCTION_MARKER(0x8006FA80, "GTMAIN.EXE");
    return stream_position_update(CdPosToInt((CdlLOC *)position), &race_stream_position_profile);
}

/* GTMAIN.EXE 8006FE9C */
/* GTEND.EXE 800149C8 */
/* GTOS.EXE 80030DEC */
sint32 stream_state_active(uint32 state)
{
    return state == 0 || state - 9 < 10;
}

static uint32 stream_request_pending(void)
{
    return cd_pending_command();
}

static void race_stream_request_stop(uint32 stop)
{
    cd_stop_update(stop);
}

const GT_STREAM_REQUEST_PROFILE race_stream_request_profile = {&race_stream, stream_request_pending, race_stream_request_stop, race_stream_callbacks_install, sync_filter};

sint32 stream_begin(void)
{
    FUNCTION_MARKER(0x8006FEBC, "GTMAIN.EXE");
    return stream_request_begin(&race_stream_request_profile);
}

static uint32 sync_restore(void)
{
    return race_stream_callbacks_restore();
}

static uint32 sync_filter(void)
{
    return race_stream_filter_apply();
}

static uint32 sync_position(const uint8 *response)
{
    return race_stream_position_update(response);
}

static const GT_STREAM_SYNC_PROFILE race_stream_sync_profile = {&race_stream, stream_status_error, sync_restore, sync_filter, stream_position_stop, stream_position_restart, sync_position, cd_command_send};

void race_stream_alternate_sync(uint8 status, const uint8 *response)
{
    FUNCTION_MARKER(0x8006FBA8, "GTMAIN.EXE");
    if (!response)
        game_failure("Native stream sync response unavailable", 0x8006FBA8);
    if (status == 5 && response[0] & 0x10)
    {
        return;
    }
    stream_sync(status, response, &race_stream_sync_profile);
}

/* GTMAIN.EXE 80070CB4 */
uint32 vector_normalize_xy(sint16 vector[2])
{
    uint32 x = vector[0];
    uint32 y = vector[1];
    uint32 length = 0;
    if (x || y)
    {
        uint32 abs_x = (sint32)x < 0 ? 0 - x : x;
        uint32 abs_y = (sint32)y < 0 ? 0 - y : y;
        uint32 extent = abs_x < abs_y ? abs_y : abs_x;
        sint32 numerator, divisor;
        while (extent < 4096)
        {
            extent <<= 1;
            x <<= 1;
            y <<= 1;
        }
        length = fixed_sqrt(x * x + y * y, 0);
        divisor = length;
        numerator = x << 12;
        if (!divisor)
            arithmetic_failure(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000)
            arithmetic_failure(6);
        x = numerator / divisor;
        numerator = y << 12;
        if (!divisor)
            arithmetic_failure(7);
        if (divisor == -1 && (uint32)numerator == 0x80000000)
            arithmetic_failure(6);
        y = numerator / divisor;
    }
    vector[0] = (sint16)x;
    vector[1] = (sint16)y;
    return length;
}

uint32 stream_pause_state(uint8 *state, uint8 value, sint32 (*pause)(void))
{
    (void)pause();
    *state = value;
    return value;
}

uint32 stream_position_update(uint32 sector, const GT_STREAM_POSITION_PROFILE *profile)
{
    uint32 mask = profile->stream->mask, base = profile->stream->base;
    uint32 end = profile->stream->end, next = 16, completed;
    sector = sector & ~mask | base & mask;
    profile->stream->current = sector;
    if (sector < end)
        completed = 0;
    else
    {
        sint32 restart = (sint16)profile->stream->repeat;
        profile->stream->current = base;
        next = restart ? profile->restart() : profile->stop();
        completed = 1;
    }
    profile->stream->complete = (uint8)completed;
    profile->stream->state = (uint8)next;
    return (uint8)next;
}

void stream_sync(uint8 status, const uint8 *response, const GT_STREAM_SYNC_PROFILE *profile)
{
    uint32 response_word, state, request;
    profile->stream->status = status;
    if (!response)
        game_failure("Native stream sync response unavailable", status);
    memcpy(&response_word, response, sizeof(response_word));
    profile->stream->response = response_word;
    if (status != 2)
    {
        profile->error(status, response_word);
        return;
    }
    state = profile->stream->state;
    request = profile->stream->request;
    if (state != 14)
    {
        profile->stream->request = 0;
        if (request == 1)
        {
            if (state == 9)
                state = 10;
            else if (state >= 15 && state < 17)
                state = 17;
        }
        else if (request == 2)
        {
            state = state >= 15 && state < 17 ? 18 : 9;
        }
    }
    switch (state)
    {
        case 9:
            state = profile->restore();
            break;
        case 10:
            state = profile->filter();
            break;
        case 11:
            profile->stream->cache = profile->stream->read_mode;
            state = 12;
            profile->command(14, &profile->stream->cache);
            break;
        case 12:
        {
            CdlLOC position;
            CdlLOC *parameter = CdIntToPos(profile->stream->current, &position);
            state = 13;
            profile->command(2, (uint8 *)parameter);
        }
        break;
        case 13:
            profile->command(27, NULL);
            state = 14;
            break;
        case 14:
            if (response[0] & 32)
            {
                profile->command(16, NULL);
                state = 15;
            }
            else
                profile->command(1, NULL);
            break;
        case 15:
            state = profile->position(response);
            break;
        case 17:
            state = profile->restart();
            break;
        case 18:
            state = profile->stop();
            break;
        default:
            break;
    }
    profile->stream->state = (uint8)state;
}

uint32 stream_request_begin(const GT_STREAM_REQUEST_PROFILE *profile)
{
    uint32 state, base;
    uint32 pending = profile->pending();
    if (pending)
        return pending;
    EnterCriticalSectionPSX();
    state = profile->stream->state;
    base = profile->stream->base;
    profile->stream->current = base;
    if (stream_state_active(state))
    {
        if (state)
        {
            profile->stop(1);
            profile->stream->request = (uint8)1;
        }
        else
        {
            profile->install();
            profile->filter();
            profile->stream->request = (uint8)0;
        }
    }
    ExitCriticalSection();
    return 0;
}
