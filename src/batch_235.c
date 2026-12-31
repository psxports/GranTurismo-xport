#include "batch.h"
#include "game_stream_publish.h"

static sint32 gt_stream_sdk_pause(void)
{
    return CdControlF(9, NULL);
}

static sint32 gtos_stream_sdk_pause(void)
{
    return gtmain_cd_command_native(9, NULL);
}

static void gtend_pause_scale(uint32 shift)
{
    (void)sub_800157BC(shift);
}

static void gtos_pause_scale(uint32 shift)
{
    (void)sub_800299F0(shift);
}

void sub_80013D14(uint32 first, uint32 second, uint32 mode)
{
    FUNCTION_MARKER(0x80013D14, "GTEND.EXE");
    gt_cd_buffers_publish(first, second, mode, 0x80058C8C);
}

void sub_8002FA64(uint32 first, uint32 second, uint32 mode)
{
    FUNCTION_MARKER(0x8002FA64, "GTOS.EXE");
    gt_cd_buffers_publish(first, second, mode, 0x8007A16C);
}

uint32 sub_80014498(void)
{
    FUNCTION_MARKER(0x80014498, "GTEND.EXE");
    return gt_stream_callbacks_restore(0x80025FDA, sub_80015778);
}

uint32 sub_800308BC(void)
{
    FUNCTION_MARKER(0x800308BC, "GTOS.EXE");
    return gt_stream_callbacks_restore(0x8004F6A6, sub_80031460);
}

sint32 sub_800144D0(void)
{
    FUNCTION_MARKER(0x800144D0, "GTEND.EXE");
    return gt_stream_pause(gtend_pause_scale, gt_stream_sdk_pause);
}

sint32 sub_800308F4(void)
{
    FUNCTION_MARKER(0x800308F4, "GTOS.EXE");
    return gt_stream_pause(gtos_pause_scale, gtos_stream_sdk_pause);
}

uint32 sub_80014554(void)
{
    FUNCTION_MARKER(0x80014554, "GTEND.EXE");
    return gt_stream_pause_state(0x80025FDA, 9, sub_800144D0);
}

uint32 sub_80014580(void)
{
    FUNCTION_MARKER(0x80014580, "GTEND.EXE");
    return gt_stream_pause_state(0x80025FDA, 10, sub_800144D0);
}

uint32 sub_80030978(void)
{
    FUNCTION_MARKER(0x80030978, "GTOS.EXE");
    return gt_stream_pause_state(0x8004F6A6, 9, sub_800308F4);
}

uint32 sub_800309A4(void)
{
    FUNCTION_MARKER(0x800309A4, "GTOS.EXE");
    return gt_stream_pause_state(0x8004F6A6, 10, sub_800308F4);
}
