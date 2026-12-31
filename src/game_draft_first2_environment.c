#include "game_stream_request.h"
#include "batch.h"
#include "game_stream_callbacks.h"
#include "game_stream_publish.h"
#include "game_render_list.h"
#include "game_first2_registry.h"
#include "game_draft_registry.h"
#include <string.h>

static void projection_normalize(uint32 *scratch)
{
    gtmain_vector_normalize_xy(xport_host_ref(scratch), xport_host_ref(scratch));
}

static void stream_alternate_sync(uint8 status, uint8 *response)
{
    gtmain_stream_alternate_sync(status, response);
}

static void stream_alternate_ready_guest(uint8 status, uint32 packet)
{
    (void)sub_8006FDA4(status, packet);
}

static void stream_alternate_ready(uint8 status, uint8 *response)
{
    if (status == 5u && response && (response[0] & 0x10u))
    {
        return;
    }
    gt_stream_callback_guest(status, response, stream_alternate_ready_guest, gt_local_stack_push, gt_local_stack_pop, 0x8006FDA4);
}

static void stream_default_sync(uint8 status, uint8 *response)
{
    gtmain_cd_default_sync(status, response);
}

/* GTMAIN.EXE 8007A368 */
/* Original: GTMAIN.EXE:sub_8007A368. */ uint32 gtmain_frame_display_apply(uint32 alternate)
{
    uint32 index = r_u32(alternate ? 0x800BFF6Cu : 0x800BFF68u);
    uint32 address = 0x800BFE88u + 20u * index;
    PutDispEnv((DISPENV *)psx_addr(address, sizeof(DISPENV)));
    return address;
}

/* GTMAIN.EXE 8006F7DC */
uint32 gt_frame_draw_apply(uint32 alternate, uint32 current_slot, uint32 alternate_slot, uint32 environments)
{
    uint32 index = r_u32(alternate ? alternate_slot : current_slot);
    uint32 address = environments + 92u * index;
    PutDrawEnv((DRAWENV *)psx_addr(address, sizeof(DRAWENV)));
    return address;
}

/* Original: GTMAIN.EXE:sub_8006F7DC. */ uint32 gtmain_frame_draw_apply(uint32 alternate)
{
    FUNCTION_MARKER(0x8006F7DC, "GTMAIN.EXE");
    return gt_frame_draw_apply(alternate, 0x800BFF68, 0x800BFF6C, 0x800BFEB0);
}

/* GTMAIN.EXE 8007A1D4 */
/* Original: GTMAIN.EXE:sub_8007A1D4. */ uint32 gtmain_frame_environments_apply(void)
{
    gtmain_frame_display_apply(0u);
    return gtmain_frame_draw_apply(1u);
}

static void gtmain_ordering_partition_apply(void)
{
    (void)gtmain_audio_buffers_relocate();
}

/* GTMAIN.EXE 8006F838 */
/* Original: GTMAIN.EXE:sub_8006F838. */ sint32 gtmain_ordering_node_insert(uint32 node)
{
    FUNCTION_MARKER(0x8006F838, "GTMAIN.EXE");
    return gt_ordering_node_insert(node, 0x800C00E0, gtmain_ordering_partition_apply);
}

/* GTMAIN.EXE 8007A04C */
/* Original: GTMAIN.EXE:sub_8007A04C. */ sint32 gtmain_projection_horizontal(uint32 context)
{
    uint32 scratch[8];
    sint32 left = (sint16)r_u16(context), right = (sint16)r_u16(context + 4u);
    sint32 center = (sint16)r_u16(context + 8u), margin = (sint16)r_u16(context + 14u);
    sint32 depth = (sint16)r_u16(context + 12u), first, second;
    right = right - center + margin;
    scratch[0] = (uint16)(left - center - margin) | ((uint32)(uint16)depth << 16);
    projection_normalize(scratch);
    first = (sint16)scratch[0];
    second = (sint16)(scratch[0] >> 16);
    w_u16(context + 78u, 0u);
    w_u16(context + 76u, (uint16)second);
    w_u16(context + 80u, (uint16)(0u - (uint32)first));
    scratch[0] = (uint16)right | ((uint32)(uint16)depth << 16);
    projection_normalize(scratch);
    first = (sint16)scratch[0];
    second = (sint16)(scratch[0] >> 16);
    w_u16(context + 84u, 0u);
    w_u16(context + 88u, 0u);
    w_u16(context + 90u, 0u);
    w_u16(context + 92u, 4096u);
    w_u16(context + 82u, (uint16)(0u - (uint32)second));
    w_u16(context + 86u, (uint16)first);
    return 4096;
}

/* GTMAIN.EXE 8007A110 */
/* Original: GTMAIN.EXE:sub_8007A110. */ sint32 gtmain_projection_vertical(uint32 context)
{
    uint32 scratch[8];
    sint32 top = (sint16)r_u16(context + 2u), bottom = (sint16)r_u16(context + 6u);
    sint32 center = (sint16)r_u16(context + 10u), margin = (sint16)r_u16(context + 16u);
    sint32 depth = (sint16)r_u16(context + 12u), first, second;
    bottom = bottom - center + margin;
    scratch[0] = (uint16)(top - center - margin) | ((uint32)(uint16)depth << 16);
    projection_normalize(scratch);
    first = (sint16)scratch[0];
    second = (sint16)(scratch[0] >> 16);
    w_u16(context + 96u, 0u);
    w_u16(context + 98u, (uint16)second);
    w_u16(context + 100u, (uint16)(0u - (uint32)first));
    scratch[0] = (uint16)bottom | ((uint32)(uint16)depth << 16);
    projection_normalize(scratch);
    first = (sint16)scratch[0];
    second = (sint16)(scratch[0] >> 16);
    w_u16(context + 102u, 0u);
    w_u16(context + 108u, 0u);
    w_u16(context + 110u, 0u);
    w_u16(context + 112u, 0xF000u);
    w_u16(context + 104u, (uint16)(0u - (uint32)second));
    w_u16(context + 106u, (uint16)first);
    return -4096;
}

/* GTMAIN.EXE 8007A314 */
/* Original: GTMAIN.EXE:sub_8007A314. */ uint32 gtmain_cd_directory_name(uint32 entry)
{
    return gtmain_packed_bytes_entry(r_u32(0x800C0C24u), entry) + 1u;
}

/* GTMAIN.EXE 8007A3BC */
/* Original: GTMAIN.EXE:sub_8007A3BC. */ void gtmain_pad_system_init(void)
{
    memset(psx_addr(0x800C0A90u, 96u), 0, 96u);
    PadInitDirectPSX(0x800C0AF0u, 0x800C0B30u);
    PadStartCom();
}

/* GTMAIN.EXE 8006F92C */
/* Original: GTMAIN.EXE:sub_8006F92C. */ void gtmain_stream_callbacks_install(void)
{
    FUNCTION_MARKER(0x8006F92C, "GTMAIN.EXE");
    gt_stream_callbacks_install(0x800994C0, stream_alternate_sync, stream_alternate_ready);
}

/* GTMAIN.EXE 8006F96C */
/* Original: GTMAIN.EXE:sub_8006F96C. */ sint32 gtmain_stream_callbacks_restore(void)
{
    FUNCTION_MARKER(0x8006F96C, "GTMAIN.EXE");
    return gt_stream_callbacks_restore(0x800994C2, stream_default_sync);
}

static void gtmain_pause_scale(uint32 shift)
{
    (void)gtmain_audio_output_scale(shift);
}

static sint32 gtmain_pause_command(void)
{
    return gtmain_cd_command_native(9, NULL);
}

/* GTMAIN.EXE 8006F9A4 */
/* Original: GTMAIN.EXE:sub_8006F9A4. */ sint32 gtmain_stream_pause(void)
{
    FUNCTION_MARKER(0x8006F9A4, "GTMAIN.EXE");
    return gt_stream_pause(gtmain_pause_scale, gtmain_pause_command);
}

/* GTMAIN.EXE 8006F9D0 */
/* Original: GTMAIN.EXE:sub_8006F9D0. */ sint32 gtmain_stream_filter_apply(void)
{
    FUNCTION_MARKER(0x8006F9D0, "GTMAIN.EXE");
    return gt_stream_filter_apply(0x800994B8, 0x800994C0, 0x800994C2, gtmain_audio_output_scale, gtmain_cd_command_native);
}

uint32 gt_ordering_node_insert(uint32 node, uint32 state, void (*partition)(void))
{
    uint32 used = r_u32((state + 12u)), count = r_u32(node + 12u);
    uint32 capacity = r_u32((state + 16u)), previous = 0u, current;
    sint32 priority;
    if (capacity < used + count)
        return 0;
    used = r_u32((state + 12u));
    count = r_u32(node + 12u);
    current = r_u32(state);
    w_u32((state + 12u), used + count);
    if (current)
    {
        priority = (sint32)r_u32(node + 8u);
        do
        {
            if (priority < (sint32)r_u32(current + 8u))
                break;
            previous = current;
            current = r_u32(current + 4u);
        } while (current);
    }
    if (previous)
        w_u32(previous + 4u, node);
    else
        w_u32(state, node);
    if (current)
        w_u32(current, node);
    w_u32(node, previous);
    w_u32(node + 4u, current);
    partition();
    return 1;
}

uint32 gt_stream_callbacks_restore(uint32 state, void (*sync)(uint8 status, uint8 *result))
{
    CdSyncCallback(sync);
    CdReadyCallback(NULL);
    w_u8(state, 0);
    return 0;
}

sint32 gt_stream_pause(void (*scale)(uint32 shift), sint32 (*command)(void))
{
    scale(7);
    return command();
}

void gt_stream_callbacks_install(uint32 completion_address, void (*sync)(uint8 status, uint8 *result), void (*ready)(uint8 status, uint8 *result))
{
    w_u8(completion_address, 0);
    CdSyncCallback(sync);
    CdReadyCallback(ready);
}

void gt_stream_callback_guest(uint8 status, uint8 *result, void (*receive)(uint8 status, uint32 packet), GT_LOCAL_STACK_FRAME (*push)(uint32 bytes, uint32 owner), void (*pop)(GT_LOCAL_STACK_FRAME frame), uint32 owner)
{
    GT_LOCAL_STACK_FRAME frame;
    if (!result)
    {
        gt_draft_failure("Native stream callback response missing", owner);
    }
    frame = push(8, owner);
    if (!xport_guest_copy(xport_guest_ref(frame.address), xport_host_ref(result), 8))
    {
        gt_draft_failure("Native stream callback response copy", owner);
    }
    receive(status, frame.address);
    if (!xport_guest_copy(xport_host_ref(result), xport_guest_ref(frame.address), 8))
    {
        gt_draft_failure("Native stream callback response writeback", owner);
    }
    pop(frame);
}

uint32 gt_stream_filter_apply(uint32 filter, uint32 completion, uint32 state, sint32 (*scale)(uint32 shift), sint32 (*command)(uint8 command, uint8 *parameter))
{
    uint8 parameter[8];
    parameter[0] = r_u8(filter);
    parameter[1] = r_u8((filter + 1u));
    scale(0u);
    command(13u, parameter);
    w_u8(completion, 0u);
    w_u8(state, 11u);
    return 11;
}
