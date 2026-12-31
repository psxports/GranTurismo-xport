#include "batch.h"
#include "game_stream_request.h"

static const GT_STREAM_POSITION_PROFILE gtend_stream_position_profile = {
    0x80058C8C, 0x8002BB28, 0x80025FD8, 0x80025FDA,
    sub_80014554, sub_80014580
};

static const GT_STREAM_POSITION_PROFILE gtos_stream_position_profile = {
    0x8007A16C, 0x800671F0, 0x8004F6A4, 0x8004F6A6,
    sub_80030978, sub_800309A4
};

uint32 sub_800144FC(void)
{
    FUNCTION_MARKER(0x800144FC, "GTEND.EXE");
    return gt_stream_filter_apply(0x8002BB2C, 0x80025FD8, 0x80025FDA,
        sub_800157BC, CdControlF);
}

uint32 sub_80030920(void)
{
    FUNCTION_MARKER(0x80030920, "GTOS.EXE");
    return gt_stream_filter_apply(0x800671F4, 0x8004F6A4, 0x8004F6A6,
        sub_800299F0, gtmain_cd_command_native);
}

uint32 sub_800145AC(uint32 sector_position)
{
    FUNCTION_MARKER(0x800145AC, "GTEND.EXE");
    return gt_stream_position_update((uint32)CdPosToInt((CdlLOC *)psx_addr(sector_position, sizeof(CdlLOC))),
        &gtend_stream_position_profile);
}

uint32 sub_800309D0(uint32 sector_position)
{
    FUNCTION_MARKER(0x800309D0, "GTOS.EXE");
    return gt_stream_position_update((uint32)CdPosToInt((CdlLOC *)psx_addr(sector_position, sizeof(CdlLOC))),
        &gtos_stream_position_profile);
}
