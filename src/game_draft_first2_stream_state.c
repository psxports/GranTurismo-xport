#include <string.h>
#include "game_stream_requests.h"
#include "game_stream_sync.h"
#include "game_stream_request.h"
#include "game_stream_publish.h"
#include "game_first2_registry.h"
#include "game_draft_registry.h"
#include "psx_spu.h"

static uint32 gtmain_sync_filter(void);

static void stream_status_error(uint8 status, uint32 response)
{
    /* GTMAIN.EXE 8006FB2C with the authorized fixed-disc policy */
    if (status != 5u || (response & 0x10u))
        return;
    if (response & 1u)
    {
        if (r_u8(0x800994C2u) == 15u)
            w_u8(0x800994C2u, 16u);
        else
            (void)gtmain_stream_stop_request();
    }
}

/* GTMAIN.EXE 8006FA28 */
/* Original: GTMAIN.EXE:sub_8006FA28. */ sint32 gtmain_stream_stop_request(void)
{
    FUNCTION_MARKER(0x8006FA28, "GTMAIN.EXE");
    return gt_stream_pause_state(0x800994C2, 9, gtmain_stream_pause);
}

/* GTMAIN.EXE 8006FA54 */
/* Original: GTMAIN.EXE:sub_8006FA54. */ sint32 gtmain_stream_restart_request(void)
{
    FUNCTION_MARKER(0x8006FA54, "GTMAIN.EXE");
    return gt_stream_pause_state(0x800994C2, 10, gtmain_stream_pause);
}

static uint32 gtmain_stream_position_stop(void)
{
    return gtmain_stream_stop_request();
}

static uint32 gtmain_stream_position_restart(void)
{
    return gtmain_stream_restart_request();
}

static const GT_STREAM_POSITION_PROFILE gtmain_stream_position_profile = {0x800C00A8, 0x800994B4, 0x800994C0, 0x800994C2, gtmain_stream_position_stop, gtmain_stream_position_restart};

/* GTMAIN.EXE 8006FA80 */
/* Original: GTMAIN.EXE:sub_8006FA80. */ sint32 gtmain_stream_position_update(const uint8 *position)
{
    FUNCTION_MARKER(0x8006FA80, "GTMAIN.EXE");
    return gt_stream_position_update((uint32)CdPosToInt((CdlLOC *)position), &gtmain_stream_position_profile);
}

/* GTMAIN.EXE 8006FE9C */
sint32 gtmain_stream_state_active(uint32 state)
{
    /* original occurrences
     * GTEND.EXE:0x800149C8
     * GTMAIN.EXE:0x8006FE9C
     * GTOS.EXE:0x80030DEC
     */
    return state == 0u || state - 9u < 10u;
}

/* GTMAIN.EXE 8006FEBC */
/* Original: GTMAIN.EXE:sub_8006FEBC. */ static uint32 gtmain_stream_request_pending(void)
{
    return gtmain_cd_pending_command();
}

static void gtmain_stream_request_stop(uint32 stop)
{
    (void)gtmain_cd_stop_status(stop);
}

const GT_STREAM_REQUEST_PROFILE gtmain_stream_request_profile = {0x800994C2, 0x800994BF, 0x800C00A0, 0x800C00A8, gtmain_stream_request_pending, gtmain_stream_request_stop, gtmain_stream_callbacks_install, gtmain_sync_filter};

sint32 gtmain_stream_begin(void)
{
    FUNCTION_MARKER(0x8006FEBC, "GTMAIN.EXE");
    return gt_stream_request_begin(&gtmain_stream_request_profile);
}

/* GTMAIN.EXE 8006FBA8 */
/* Original: GTMAIN.EXE:sub_8006FBA8. */ static uint32 gtmain_sync_restore(void)
{
    return gtmain_stream_callbacks_restore();
}

static uint32 gtmain_sync_filter(void)
{
    return gtmain_stream_filter_apply();
}

static uint32 gtmain_sync_position(uint32 packet, const uint8 *response)
{
    return gtmain_stream_position_update(response);
}

static const GT_STREAM_SYNC_PROFILE gtmain_stream_sync_profile = {0x800994BE, 0x800C00C0, 0x800C00A0, stream_status_error, gtmain_sync_restore, gtmain_sync_filter, gtmain_stream_position_stop, gtmain_stream_position_restart, gtmain_sync_position, gtmain_cd_command_native};

void gtmain_stream_alternate_sync(uint8 status, const uint8 *response)
{
    FUNCTION_MARKER(0x8006FBA8, "GTMAIN.EXE");
    if (!response)
        gt_draft_failure("Native stream sync response unavailable", 0x8006FBA8u);
    if (status == 5 && (response[0] & 0x10))
    {
        return;
    }
    gt_stream_sync(status, 0, response, &gtmain_stream_sync_profile);
}

/* GTMAIN.EXE 80070CB4 */
/* Original: GTMAIN.EXE:sub_80070CB4. */ uint32 gtmain_vector_normalize_xy(XportMemoryRef out, XportMemoryRef input)
{
    uint32 x = (uint32)(sint32)(sint16)(input.kind == XPORT_MEMORY_REF_GUEST ? r_u16(input.guest_address) : (*(uint16 *)memcpy(&(uint16){0}, (uint8 *)input.host_pointer, sizeof(uint16))));
    uint32 y = (uint32)(sint32)(sint16)(input.kind == XPORT_MEMORY_REF_GUEST ? r_u16(input.guest_address + 2u) : (*(uint16 *)memcpy(&(uint16){0}, (uint8 *)input.host_pointer + 2u, sizeof(uint16))));
    uint32 length = 0u;
    if (x || y)
    {
        uint32 abs_x = (sint32)x < 0 ? 0u - x : x;
        uint32 abs_y = (sint32)y < 0 ? 0u - y : y;
        uint32 extent = abs_x < abs_y ? abs_y : abs_x;
        sint32 numerator, divisor;
        while (extent < 4096u)
        {
            extent <<= 1;
            x <<= 1;
            y <<= 1;
        }
        length = gtmain_fixed_sqrt(x * x + y * y, 0u);
        divisor = (sint32)length;
        numerator = (sint32)(x << 12);
        if (!divisor)
            gt_draft_exception(7u);
        if (divisor == -1 && (uint32)numerator == 0x80000000u)
            gt_draft_exception(6u);
        x = (uint32)(numerator / divisor);
        numerator = (sint32)(y << 12);
        if (!divisor)
            gt_draft_exception(7u);
        if (divisor == -1 && (uint32)numerator == 0x80000000u)
            gt_draft_exception(6u);
        y = (uint32)(numerator / divisor);
    }
    (out.kind == XPORT_MEMORY_REF_GUEST ? (void)w_u16(out.guest_address, (uint16)x) : (void)memcpy((uint8 *)out.host_pointer, &(uint16){(uint32)((uint16)x)}, sizeof(uint16)));
    (out.kind == XPORT_MEMORY_REF_GUEST ? (void)w_u16(out.guest_address + 2u, (uint16)y) : (void)memcpy((uint8 *)out.host_pointer + 2u, &(uint16){(uint32)((uint16)y)}, sizeof(uint16)));
    return length;
}

uint32 gt_stream_pause_state(uint32 state, uint8 value, sint32 (*pause)(void))
{
    (void)pause();
    w_u8(state, value);
    return value;
}

uint32 gt_stream_position_update(uint32 sector, const GT_STREAM_POSITION_PROFILE *profile)
{
    uint32 mask = r_u32((profile->base - 4u)), base = r_u32(profile->base);
    uint32 end = r_u32((profile->base + 4u)), next = 16u, completed;
    sector = (sector & ~mask) | (base & mask);
    w_u32((profile->base - 8u), sector);
    if (sector < end)
        completed = 0u;
    else
    {
        sint32 restart = (sint16)r_u16(profile->repeat);
        w_u32((profile->base - 8u), base);
        next = restart ? profile->restart() : profile->stop();
        completed = 1u;
    }
    w_u8(profile->completion, completed);
    w_u8(profile->state, next);
    return (uint8)next;
}

void gt_stream_sync(uint8 status, uint32 packet, const uint8 *response, const GT_STREAM_SYNC_PROFILE *profile)
{
    uint32 response_word, state, request;
    w_u8(profile->status, status);
    if (!packet && !response)
        gt_draft_failure("Native stream sync response unavailable", profile->response_word);
    response_word = packet ? r_u32(packet) : (*(uint32 *)memcpy(&(uint32){0}, response, sizeof(uint32)));
    w_u32(profile->response_word, response_word);
    if (status != 2u)
    {
        profile->error(status, response_word);
        return;
    }
    state = r_u8(profile->status + 4);
    request = r_u8(profile->status + 1);
    if (state != 14u)
    {
        w_u8(profile->status + 1, 0u);
        if (request == 1u)
        {
            if (state == 9u)
                state = 10u;
            else if (state >= 15u && state < 17u)
                state = 17u;
        }
        else if (request == 2u)
        {
            state = state >= 15u && state < 17u ? 18u : 9u;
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
            w_u8(profile->status + 10, r_u8(profile->current + 16));
            state = 12u;
            profile->command(14, psx_addr(profile->status + 10, 1));
            break;
        case 12:
        {
            CdlLOC position;
            CdlLOC *parameter = CdIntToPos(r_s32(profile->current), &position);
            state = 13u;
            profile->command(2, (uint8 *)parameter);
        }
        break;
        case 13:
            profile->command(27, NULL);
            state = 14u;
            break;
        case 14:
            if ((packet ? r_u8(packet) : response[0]) & 32u)
            {
                profile->command(16, NULL);
                state = 15u;
            }
            else
                profile->command(1, NULL);
            break;
        case 15:
            state = profile->position(packet, response);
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
    w_u8(profile->status + 4, state);
}

uint32 gt_stream_request_begin(const GT_STREAM_REQUEST_PROFILE *profile)
{
    uint32 state, base;
    uint32 pending = profile->pending();
    if (pending)
        return pending;
    EnterCriticalSectionPSX();
    state = r_u8(profile->state);
    base = r_u32(profile->base);
    w_u32(profile->current, base);
    if (gtmain_stream_state_active(state))
    {
        if (state)
        {
            profile->stop(1);
            w_u8(profile->request, 1u);
        }
        else
        {
            profile->install();
            profile->filter();
            w_u8(profile->request, 0u);
        }
    }
    ExitCriticalSection();
    return 0;
}
