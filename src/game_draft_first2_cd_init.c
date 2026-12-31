#include "game_directory_state.h"
#include "game_stream_publish.h"
#include "game_cd_stop.h"
#include "game_cd_init.h"
#include "batch.h"
#include <string.h>

__declspec(noreturn) void gt_draft_failure(const char *boundary, uint32 address);

static uint32 gtmain_cd_response(const uint8 *result)
{
    uint32 response;
    memcpy(&response, result, sizeof(response));
    return response;
}

static void gtmain_cd_unselected_error(void)
{
    /* User-authorized fixed disc has no shell-open transition */
}

static void gtmain_cd_init_sync_thunk(uint8 status, uint8 *result)
{
    gtmain_cd_init_sync(status, result);
}

static void gtmain_cd_init_command(uint8 command, uint32 parameter)
{
    (void)gtmain_cd_command(command, parameter);
}

static const GT_CD_INIT_PROFILE gtmain_cd_init_profile = {0x800994C3, 0x800994BE, 0x800994C2, 0x800C00C0, 0x800AD964, 0x800C0100, 0x800994C4, 0x800994C1, 0x800AD96C, 0x800AD968, gtmain_cd_unselected_error, gtmain_bcd_decode, gtmain_bcd_encode, gtmain_cd_init_sync_thunk, gtmain_cd_init_command};

/* GTMAIN.EXE 8007A248 */
/* Original: GTMAIN.EXE:sub_8007A248. */ uint32 gtmain_bcd_decode(uint32 packed)
{
    uint32 shift = 32u, value = 0u;
    do
    {
        shift -= 4u;
        value = value * 10u + ((packed >> shift) & 15u);
    } while (shift);
    return value;
}

/* GTMAIN.EXE 8007A278 */
/* Original: GTMAIN.EXE:sub_8007A278. */ uint32 gtmain_bcd_encode(uint32 value)
{
    uint32 shift = 0u, packed = 0u;
    while (value && shift < 32u)
    {
        packed |= (uint32)r_u8(0x800B19BCu + value % 100u) << shift;
        value /= 100u;
        shift += 8u;
    }
    return packed;
}

/* GTMAIN.EXE 80078C30 */
/* Original: GTMAIN.EXE:sub_80078C30. */ void gtmain_cd_default_sync(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x80078C30, "GTMAIN.EXE");
    if (result && (result[0] & 0x10))
    {
        return;
    }
    gt_cd_default_sync(status, result, 0x800994BE, 0x800C00C0, gtmain_cd_unselected_error, 0x80078C30);
}

static void gtmain_cd_init_original_error(void)
{
    (void)sub_80078C94();
}

void sub_80078CDC(uint8 status, const uint8 *result)
{
    GT_CD_INIT_PROFILE profile;
    FUNCTION_MARKER(0x80078CDC, "GTMAIN.EXE");
    profile = gtmain_cd_init_profile;
    profile.error = gtmain_cd_init_original_error;
    gt_cd_init_sync(status, result, &profile);
}

void gtmain_cd_init_sync(uint8 status, const uint8 *result)
{
    if (result && (result[0] & 0x10u))
    {
        return;
    }
    sub_80078CDC(status, result);
}

/* GTMAIN.EXE 80078EC4 */
/* Original: GTMAIN.EXE:sub_80078EC4. */ sint32 gtmain_cd_pending_command(void)
{
    FUNCTION_MARKER(0x80078EC4, "GTMAIN.EXE");
    gtmain_cd_native_poll();
    return gt_cd_init_pending(&gtmain_cd_init_profile);
}

static void gtmain_cd_stop_location_request(void)
{
    (void)gtmain_cd_command(16, 0);
}

sint32 gt_cd_stop_state(uint32 stop, uint32 state_address, void (*request)(void))
{
    uint32 state;
    sint32 value = 2;
    EnterCriticalSectionPSX();
    state = r_u8(state_address);
    if (!state)
        value = 0;
    else if (state == 16u)
    {
        if (stop)
        {
            w_u8(state_address, 15u);
            request();
        }
        value = 1;
    }
    ExitCriticalSection();
    return value;
}

/* GTMAIN.EXE 80078FD0 */
/* Original: GTMAIN.EXE:sub_80078FD0. */ sint32 gtmain_cd_stop_status(uint32 stop)
{
    FUNCTION_MARKER(0x80078FD0, "GTMAIN.EXE");
    if (gtmain_cd_pending_command())
    {
        return 3;
    }
    return gt_cd_stop_state(stop, 0x800994C2, gtmain_cd_stop_location_request);
}

/* GTMAIN.EXE 800790D4 */
uint32 gtmain_cd_sector_end(uint32 sector, uint32 size)
{
    /* original occurrences
     * GTMAIN.EXE:0x800790D4
     * GTOS.EXE:0x8003086C
     */
    return sector + ((size + 2047u) >> 11u);
}

/* GTMAIN.EXE 800790E4 */
/* Original: GTMAIN.EXE:sub_800790E4. */ void gtmain_cd_mode(uint8 mode)
{
    w_u8(0x800C00B0u, mode ^ 0x68u);
}

/* GTMAIN.EXE 800790F8 */
/* Original: GTMAIN.EXE:sub_800790F8. */ void gtmain_cd_filter(uint8 file, uint8 channel)
{
    w_u8(0x800994B8u, file);
    w_u8(0x800994B9u, channel);
}

/* GTMAIN.EXE 80079110 */
/* Original: GTMAIN.EXE:sub_80079110. */ void gtmain_cd_parameter(uint16 value)
{
    w_u16(0x800994B4u, value);
}

/* GTMAIN.EXE 80079120 */
/* Original: GTMAIN.EXE:sub_80079120. */ void gtmain_cd_buffers(uint32 first, uint32 second, uint32 mode)
{
    FUNCTION_MARKER(0x80079120, "GTMAIN.EXE");
    gt_cd_buffers_publish(first, second, mode, 0x800C00A8);
}

/* GTMAIN.EXE 80079224 */
sint32 gt_cd_stop_request(uint32 request_address, sint32 (*query)(uint32 stop))
{
    w_u8(request_address, 2u);
    return query(1u);
}

/* Original: GTMAIN.EXE:sub_80079224. */ sint32 gtmain_cd_stop(void)
{
    FUNCTION_MARKER(0x80079224, "GTMAIN.EXE");
    return gt_cd_stop_request(0x800994BF, gtmain_cd_stop_status);
}

/* GTMAIN.EXE 80079854 */
/* Original: GTMAIN.EXE:sub_80079854. */ sint32 gtmain_cd_directory_reset(void)
{
    FUNCTION_MARKER(0x80079854, "GTMAIN.EXE");
    return gt_cd_directory_reset(0x800AD9A0, 0x800AD990, 0x800C09D0);
}

void gt_cd_init_sync(uint8 status, const uint8 *result, const GT_CD_INIT_PROFILE *profile)
{
    uint32 phase = r_u8(profile->phase), response, state;
    w_u8(profile->completion, status);
    response = gtmain_cd_response(result);
    state = r_u8(profile->state);
    w_u8(profile->state, 0u);
    w_u32(profile->response, response);
    if (response & 16u)
    {
        profile->error();
        return;
    }
    if (state == 27u)
    {
        if (response & 2u)
            w_u8(profile->phase, 2u);
        return;
    }
    if (status != 2u && !(status == 5u && state == 32u))
        return;
    switch (state)
    {
        case 27u:
            phase = 2u;
            break;
        case 28u:
        {
            uint32 first = result[1];
            w_u8(profile->toc, (uint8)first);
            response = result[2];
            phase = 3u;
            w_u8(profile->track, (uint8)first);
            w_u8(profile->toc + 1u, (uint8)response);
            break;
        }
        case 29u:
        {
            uint32 track = r_u8(profile->track), next;
            if (track)
            {
                track = profile->decode(track);
                next = profile->encode(track + 1u);
                if ((sint32)r_u8(profile->toc + 1u) < (sint32)next)
                    next = 0u;
                w_u8(profile->track, (uint8)next);
            }
            else
            {
                phase = 4u;
                track = profile->decode(r_u8(profile->toc + 1u)) + 1u;
            }
            w_u8(profile->toc + 2u * track, result[1]);
            w_u8(profile->toc + 1u + 2u * track, result[2]);
            break;
        }
        case 30u:
            phase = 5u;
            break;
        case 31u:
            phase = 6u;
            break;
        case 32u:
            w_u8(profile->mode, (response & 0x4001u) == 0x4001u ? 1u : 2u);
            phase = 7u;
            break;
        case 33u:
            w_u8(profile->pending, 0u);
            phase = 0u;
            break;
        default:
            break;
    }
    w_u8(profile->phase, (uint8)phase);
}

uint32 gt_cd_init_pending(const GT_CD_INIT_PROFILE *profile)
{
    uint32 phase, state, command = 0u, parameter = 0u;
    gtmain_cd_native_poll();
    EnterCriticalSectionPSX();
    state = r_u8(profile->state);
    phase = r_u8(profile->phase);
    if (!state && phase >= 1u && phase <= 7u)
    {
        switch (phase)
        {
            case 1u:
                command = 1u;
                break;
            case 2u:
                command = 19u;
                break;
            case 3u:
                command = 20u;
                parameter = profile->track;
                break;
            case 4u:
                command = 2u;
                parameter = profile->location;
                break;
            case 5u:
                command = 14u;
                parameter = profile->read_mode;
                break;
            case 6u:
                command = 6u;
                break;
            case 7u:
                command = 9u;
                break;
        }
        w_u8(profile->state, (uint8)(26u + phase));
        CdSyncCallback(profile->sync);
        CdReadyCallback(0);
        profile->command((uint8)command, parameter);
    }
    ExitCriticalSection();
    return phase;
}

void gt_cd_buffers_publish(uint32 first, uint32 second, uint32 mode, uint32 first_slot)
{
    EnterCriticalSectionPSX();
    w_u32(first_slot, first);
    w_u32(first_slot + 4u, second);
    w_u32(first_slot - 4u, mode);
    ExitCriticalSection();
}

sint32 gt_cd_directory_reset(uint32 valid, uint32 cached, uint32 cursor)
{
    w_u8(valid, 0u);
    w_u32(cached, 0xFFFFFFFFu);
    w_u8(cursor, 0u);
    return -1;
}

void gt_cd_default_sync(uint8 status, const uint8 *result, uint32 status_address, uint32 response_address, void (*error)(void), uint32 owner)
{
    uint32 response;
    w_u8(status_address, status);
    if (!result)
    {
        gt_draft_failure("Missing native CD status response", owner);
    }
    response = gtmain_cd_response(result);
    w_u32(response_address, response);
    if (response & 16u)
        error();
}
