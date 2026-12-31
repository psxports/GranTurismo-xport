#include "batch.h"
#include "game_stream_sync.h"

static void gtend_sync_error(uint8 status, uint32 response)
{
    (void)sub_80014658(status, response);
}

static void gtos_sync_error(uint8 status, uint32 response)
{
    if (status == 5u && !(response & 0x10u))
    {
        (void)sub_80030A7C(status, response);
    }
}

static uint32 gtend_sync_position(uint32 packet, const uint8 *response)
{
    return sub_800145AC(packet);
}

static uint32 gtos_sync_position(uint32 packet, const uint8 *response)
{
    return sub_800309D0(packet);
}

static const GT_STREAM_SYNC_PROFILE gtend_stream_sync_profile = {0x80025FD6, 0x80058A38, 0x80058C84, gtend_sync_error, sub_80014498, sub_800144FC, sub_80014554, sub_80014580, gtend_sync_position, CdControlF};

static const GT_STREAM_SYNC_PROFILE gtos_stream_sync_profile = {0x8004F6A2, 0x80079EF8, 0x8007A164, gtos_sync_error, sub_800308BC, sub_80030920, sub_80030978, sub_800309A4, gtos_sync_position, gtmain_cd_command_native};

void sub_800146D4(uint8 status, uint32 packet)
{
    FUNCTION_MARKER(0x800146D4, "GTEND.EXE");
    gt_stream_sync(status, packet, psx_addr(packet, 4), &gtend_stream_sync_profile);
}

void sub_80030AF8(uint8 status, uint32 packet)
{
    FUNCTION_MARKER(0x80030AF8, "GTOS.EXE");
    gt_stream_sync(status, packet, psx_addr(packet, 4), &gtos_stream_sync_profile);
}
