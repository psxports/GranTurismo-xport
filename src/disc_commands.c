#include <string.h>

#include "game_services.h"
#include "cd.h"
#include "stream.h"
#include "game_state.h"
#include "psx_spu.h"

uint32 cd_init(void)
{
    uint32 attempt;
    for (attempt = 0; attempt < 5; ++attempt)
    {
        if (CdReset(1) == 1)
        {
            return 1;
        }
    }
    game_failure("CD reset retries", attempt);
    return 0;
}

CD_STREAM race_stream = {.pending = 4, .phase = 1, .filter = 1, .volume = 32767};
CD_STREAM arcade_stream = {.pending = 4, .phase = 1, .filter = 1, .volume = 32767};
CD_STREAM ending_stream = {.pending = 4, .phase = 1, .filter = 1, .volume = 32767};
CD_STREAM menu_stream = {.pending = 4, .phase = 1};
CD_STREAM boot_stream = {.pending = 4, .phase = 1};

__declspec(noreturn) void game_failure(const char *boundary, uint32 address);

static uint32 cd_response(const uint8 *result)
{
    uint32 response;
    memcpy(&response, result, sizeof(response));
    return response;
}

static void cd_unselected_error(void)
{
    /* User-authorized fixed disc has no shell-open transition */
}

static void cd_init_sync_thunk(uint8 status, uint8 *result)
{
    race_cd_init_sync_filtered(status, result);
}

static void race_cd_init_command(uint8 command, uint8 *parameter)
{
    cd_command(command, parameter);
}

static const GT_CD_INIT_PROFILE race_cd_init_profile = {&race_stream, cd_unselected_error, race_bcd_decode, race_bcd_encode, cd_init_sync_thunk, race_cd_init_command};

/* GTMAIN.EXE 8007A248 */
uint32 race_bcd_decode(uint32 packed)
{
    uint32 shift = 32, value = 0;
    do
    {
        shift -= 4;
        value = value * 10 + (packed >> shift & 15u);
    } while (shift);
    return value;
}

/* GTMAIN.EXE 8007A278 */
uint32 race_bcd_encode(uint32 value)
{
    uint32 shift = 0, packed = 0;
    while (value && shift < 32)
    {
        packed |= (value / 10 % 10 * 16 + value % 10) << shift;
        value /= 100;
        shift += 8;
    }
    return packed;
}

/* GTMAIN.EXE 80078C30 */
void race_cd_default_sync(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x80078C30, "GTMAIN.EXE");
    if (result && result[0] & 0x10)
    {
        return;
    }
    cd_default_sync(status, result, &race_stream, cd_unselected_error, 0x80078C30);
}

static void cd_init_original_error(void)
{
    race_cd_reset();
}

void race_cd_init_sync(uint8 status, const uint8 *result)
{
    GT_CD_INIT_PROFILE profile;
    FUNCTION_MARKER(0x80078CDC, "GTMAIN.EXE");
    profile = race_cd_init_profile;
    profile.error = cd_init_original_error;
    cd_init_sync(status, result, &profile);
}

void race_cd_init_sync_filtered(uint8 status, const uint8 *result)
{
    if (result && result[0] & 0x10)
    {
        return;
    }
    race_cd_init_sync(status, result);
}

/* GTMAIN.EXE 80078EC4 */
sint32 cd_pending_command(void)
{
    FUNCTION_MARKER(0x80078EC4, "GTMAIN.EXE");
    cd_poll();
    return cd_init_pending(&race_cd_init_profile);
}

static void race_cd_stop_location_request(void)
{
    cd_command(16, 0);
}

sint32 cd_stop_state(uint32 stop, uint8 *state_slot, void (*request)(void))
{
    uint32 state;
    sint32 value = 2;
    EnterCriticalSectionPSX();
    state = *state_slot;
    if (!state)
        value = 0;
    else if (state == 16)
    {
        if (stop)
        {
            *state_slot = 15;
            request();
        }
        value = 1;
    }
    ExitCriticalSection();
    return value;
}

/* GTMAIN.EXE 80078FD0 */
sint32 cd_stop_update(uint32 stop)
{
    FUNCTION_MARKER(0x80078FD0, "GTMAIN.EXE");
    if (cd_pending_command())
    {
        return 3;
    }
    return cd_stop_state(stop, &race_stream.state, race_cd_stop_location_request);
}

/* GTMAIN.EXE 800790D4 */
/* GTOS.EXE 8003086C */
uint32 cd_sector_end(uint32 sector, uint32 size)
{
    return sector + ((size + 2047) >> 11);
}

/* GTMAIN.EXE 800790E4 */
void cd_mode(uint8 mode)
{
    race_stream.read_mode = (uint8)(mode ^ 0x68);
}

/* GTMAIN.EXE 800790F8 */
void cd_filter(uint8 file, uint8 channel)
{
    race_stream.filter = file;
    race_stream.channel = channel;
}

/* GTMAIN.EXE 80079110 */
void cd_parameter(uint16 value)
{
    race_stream.repeat = value;
}

/* GTMAIN.EXE 80079120 */
void cd_buffers(uint32 first, uint32 second, uint32 mode)
{
    FUNCTION_MARKER(0x80079120, "GTMAIN.EXE");
    cd_buffers_publish(first, second, mode, &race_stream);
}

/* GTMAIN.EXE 80079224 */
sint32 cd_stop_request(uint8 *request, sint32 (*query)(uint32 stop))
{
    *request = 2;
    return query(1u);
}

/* GTMAIN.EXE 80079224 */
sint32 cd_stop(void)
{
    FUNCTION_MARKER(0x80079224, "GTMAIN.EXE");
    return cd_stop_request(&race_stream.request, cd_stop_update);
}

/* GTMAIN.EXE 80079854 */
sint32 race_cd_directory_reset(void)
{
    FUNCTION_MARKER(0x80079854, "GTMAIN.EXE");
    return cd_directory_reset(&race_stream);
}

void cd_init_sync(uint8 status, const uint8 *result, const GT_CD_INIT_PROFILE *profile)
{
    uint32 phase = profile->stream->phase, response, state;
    profile->stream->status = status;
    response = cd_response(result);
    state = profile->stream->state;
    profile->stream->state = 0;
    profile->stream->response = response;
    if (response & 16)
    {
        profile->error();
        return;
    }
    if (state == 27)
    {
        if (response & 2)
            profile->stream->phase = 2;
        return;
    }
    if (status != 2 && !(status == 5 && state == 32))
        return;
    switch (state)
    {
        case 27u:
            phase = 2;
            break;
        case 28u:
        {
            uint32 first = result[1];
            profile->stream->first_track = (uint8)first;
            response = result[2];
            phase = 3;
            profile->stream->track = (uint8)first;
            profile->stream->last_track = (uint8)response;
            break;
        }
        case 29u:
        {
            uint32 track = profile->stream->track, next;
            if (track)
            {
                track = profile->decode(track);
                next = profile->encode(track + 1);
                if (profile->stream->last_track < (sint32)next)
                    next = 0;
                profile->stream->track = (uint8)next;
            }
            else
            {
                phase = 4;
                track = profile->decode(profile->stream->last_track) + 1;
            }
            if (track > 100)
                game_failure("invalid CD track", track);
            profile->stream->toc[track].minute = result[1];
            profile->stream->toc[track].second = result[2];
            break;
        }
        case 30u:
            phase = 5;
            break;
        case 31u:
            phase = 6;
            break;
        case 32u:
            profile->stream->mode = (response & 0x4001) == 0x4001 ? 1 : 2;
            phase = 7;
            break;
        case 33u:
            profile->stream->pending = 0;
            phase = 0;
            break;
        default:
            break;
    }
    profile->stream->phase = (uint8)phase;
}

uint8 *cd_init_parameter(CD_STREAM *stream, uint32 phase)
{
    static uint8 location[4] = {0, 2, 0, 0};
    static uint8 mode;
    switch (phase)
    {
        case 3:
            return &stream->track;
        case 4:
            return location;
        case 5:
            return &mode;
        default:
            return NULL;
    }
}

uint32 cd_init_pending(const GT_CD_INIT_PROFILE *profile)
{
    uint32 phase, command = 0;
    cd_poll();
    EnterCriticalSectionPSX();
    phase = profile->stream->phase;
    if (!profile->stream->state && phase >= 1 && phase <= 7)
    {
        switch (phase)
        {
            case 1u:
                command = 1;
                break;
            case 2u:
                command = 19;
                break;
            case 3u:
                command = 20;
                break;
            case 4u:
                command = 2;
                break;
            case 5u:
                command = 14;
                break;
            case 6u:
                command = 6;
                break;
            case 7u:
                command = 9;
                break;
        }
        profile->stream->state = (uint8)(26 + phase);
        CdSyncCallback(profile->sync);
        CdReadyCallback(0);
        profile->command((uint8)command, cd_init_parameter(profile->stream, phase));
    }
    ExitCriticalSection();
    return phase;
}

void cd_buffers_publish(uint32 first, uint32 second, uint32 mode, CD_STREAM *stream)
{
    EnterCriticalSectionPSX();
    stream->base = first;
    stream->end = second;
    stream->mask = mode;
    ExitCriticalSection();
}

sint32 cd_directory_reset(CD_STREAM *stream)
{
    stream->directory_valid = 0;
    stream->cached_directory = 0xFFFFFFFF;
    stream->directory_cursor = 0;
    return -1;
}

void cd_default_sync(uint8 status, const uint8 *result, CD_STREAM *stream, void (*error)(void), uint32 owner)
{
    uint32 response;
    stream->status = status;
    if (!result)
    {
        game_failure("Missing native CD status response", owner);
    }
    response = cd_response(result);
    stream->response = response;
    if (response & 16)
        error();
}

__declspec(noreturn) void game_failure(const char *boundary, uint32 address);

typedef struct CD_COMPLETION
{
    CdlCB callback;
    uint8 status;
    uint8 response[8];
} CD_COMPLETION;

static CD_COMPLETION cd_completions[8];
static uint32 cd_completion_read, cd_completion_count, cd_polling;

static void cd_completion_queue(CdlCB callback, sint32 status, const uint8 response[8])
{
    CD_COMPLETION *event;
    if (!callback)
        return;
    if (cd_completion_count == 8)
        game_failure("Native CD completion queue extent", 0x8007A2E4);
    event = &cd_completions[(cd_completion_read + cd_completion_count) % 8];
    event->callback = callback;
    event->status = (uint8)status;
    memcpy(event->response, response, 8);
    ++cd_completion_count;
}

static sint32 cd_control(uint8 command, uint8 *parameter)
{
    uint8 response[8] = {0};
    CdlCB callback;
    sint32 accepted, completion;
    if (command == 19 || command == 20)
    {
        CdlLOC toc[100];
        sint32 tracks;
        uint32 track = 0;
        disc_toc_bind();
        tracks = CdGetToc2(1, toc);
        if (tracks <= 0 || tracks >= 100)
            game_failure("Native mounted disc TOC extent", 0x8007A2E4);
        if (command == 20)
        {
            if (!parameter || (parameter[0] & 15u) > 9 || parameter[0] >> 4 > 9)
                game_failure("Native GetTD BCD track argument", 0x8007A2E4);
            track = (parameter[0] >> 4) * 10 + (parameter[0] & 15);
            if (track > (uint32)tracks)
                game_failure("Native GetTD track outside mounted TOC", 0x8007A2E4);
        }
        callback = CdSyncCallback(NULL);
        accepted = CdControl(1, NULL, response);
        completion = CdSync(0, NULL);
        CdSyncCallback(callback);
        if (accepted)
        {
            if (command == 19)
            {
                response[1] = 1;
                response[2] = (uint8)(tracks / 10u * 16 + tracks % 10u);
            }
            else
            {
                response[1] = toc[track].minute;
                response[2] = toc[track].second;
            }
        }
    }
    else
    {
        /* Deliver actual completion after the caller publishes its next state */
        callback = CdSyncCallback(NULL);
        accepted = CdControl(command, parameter, response);
        completion = CdSync(0, NULL);
        CdSyncCallback(callback);
    }
    cd_completion_queue(callback, completion, response);
    return accepted;
}

sint32 cd_sector(void *destination, sint32 words)
{
    return CdGetSector(destination, words);
}

void cd_poll(void)
{
    if (cd_polling)
        return;
    cd_polling = 1;
    if (cd_completion_count)
    {
        CD_COMPLETION event = cd_completions[cd_completion_read];
        cd_completion_read = (cd_completion_read + 1) % 8;
        --cd_completion_count;
        event.callback(event.status, event.response);
    }
    cd_polling = 0;
}

sint32 cd_command_send(uint8 command, uint8 *parameter)
{
    return cd_control(command, parameter);
}

/* GTMAIN.EXE 8007A2E4 */
sint32 cd_command(uint8 command, uint8 *parameter)
{
    FUNCTION_MARKER(0x8007A2E4, "GTMAIN.EXE");
    return cd_command_publish(command, parameter, &race_stream, cd_control);
}

/* GTMAIN.EXE 80079F10 */
/* GTEND.EXE 80015BE4 */
/* GTMENU.EXE 80035C84 */
/* GTOS.EXE 8002C878 */
/* SCUS_941.94 80012930 */
sint32 cd_stream_can_read(uint32 state)
{
    return state == 0 || state - 1 < 8;
}

sint32 cd_command_publish(uint8 command, uint8 *parameter, CD_STREAM *stream, sint32 (*dispatch)(uint8 command, uint8 *parameter))
{
    stream->command = command;
    stream->parameter = parameter;
    return dispatch(command, parameter);
}

void cd_stream_start(void)
{
    uint8 response[8] = {0}, filter[2];
    CdlLOC location;
    uint32 pending;
    if (cd_dispatch())
        return;
    pending = arcade_stream.state;
    arcade_stream.current = arcade_stream.base;
    if (pending && pending - 9 >= 10)
        return;
    if (pending)
    {
        /* TODO Resume an already active stream command sequence */
        game_failure("active CD stream resume unsupported", pending);
        return;
    }
    CdSyncCallback(NULL);
    CdReadyCallback(NULL);
    arcade_stream.complete = (uint8)0;
    filter[0] = arcade_stream.filter;
    filter[1] = arcade_stream.channel;
    cd_audio_output_scale(arcade_stream.volume, 0, 0x8002FAD8);
    if (!CdControl(13, filter, response))
        goto failed;
    arcade_stream.state = (uint8)11;
    arcade_stream.cache = arcade_stream.read_mode;
    filter[0] = arcade_stream.cache;
    if (!CdControl(14, filter, response))
        goto failed;
    arcade_stream.state = (uint8)12;
    if (!CdIntToPos(arcade_stream.current, &location) || !CdControl(2, (uint8 *)&location, response))
        goto failed;
    arcade_stream.state = (uint8)13;
    if (!CdControl(27, NULL, response))
        goto failed;
    arcade_stream.state = (uint8)14;
    arcade_stream.request = (uint8)0;
    arcade_stream.status = (uint8)(CdlComplete);
    arcade_stream.response = response[0];
    return;
failed:
    game_failure("CD stream command failed", arcade_stream.state);
}

/* fixed USA v1.0 disc; lead-out followed by track 1 */
static const CdlLOC arcade_toc[2] = {
    {0x65, 0x34, 0x27, 0},
    {0x00, 0x02, 0x00, 0},
};
static uint32 toc_loaded;

static void toc_load(void)
{
    if (toc_loaded)
    {
        return;
    }
    if (!CdSetToc(arcade_toc, 1))
    {
        game_failure("CD table of contents", 1);
        return;
    }
    toc_loaded = 1;
}

void disc_toc_bind(void)
{
    toc_load();
}

static void cd_sync(uint8 status, uint8 *result)
{
    if (!result)
    {
        game_failure("missing CD initialization response", status);
    }
    if (!(result[0] & 0x10))
    {
        arcade_cd_init_sync(status, result);
    }
}

uint32 cd_dispatch(void)
{
    static const uint8 commands[8] = {0, 1, 19, 20, 2, 14, 6, 9};
    uint32 state = arcade_stream.phase;
    if (!arcade_stream.state && state >= 1 && state <= 7)
    {
        uint8 *parameter = cd_init_parameter(&arcade_stream, state);
        arcade_stream.state = (uint8)(26 + state);
        uint8 response[8] = {0};
        sint32 accepted;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        arcade_stream.command = commands[state];
        arcade_stream.parameter = parameter;
        if (state == 2 || state == 3)
        {
            toc_load();
            response[0] = 2;
            if (state == 2)
            {
                response[1] = 1;
                response[2] = 1;
            }
            else
            {
                uint32 track = *parameter;
                track = (track >> 4) * 10 + (track & 15);
                if (track > 1)
                    game_failure("CD track", track);
                response[1] = arcade_toc[track].minute;
                response[2] = arcade_toc[track].second;
            }
            accepted = 1;
        }
        else
            accepted = CdControl(commands[state], parameter, response);
        if (!accepted)
            game_failure("CD control", commands[state]);
        cd_sync(CdlComplete, response);
    }
    return state;
}

uint32 cd_mode_set(uint32 mode, uint8 *cache)
{
    uint32 changed;
    changed = (*cache ^ mode) & 0x80;
    *cache = (uint8)mode;
    if (!changed)
    {
        return 0;
    }
    CdControlBPSX(CdlSetmode, cache, NULL);
    VSync(0);
    return VSync(3);
}

uint32 arcade_cd_mode_set(uint32 mode)
{
    FUNCTION_MARKER(0x8002AE2C, "GTOS.EXE");
    return cd_mode_set(mode, &arcade_stream.cache);
}

void cd_movie_mode(void)
{
    arcade_cd_mode_set(0x80);
}
