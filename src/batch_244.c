#include "batch.h"
#include "game_stream_publish.h"

static void gtend_default_sync_error(void)
{
    (void)sub_800140F8();
}

static void gtmenu_default_sync_error(void)
{
    (void)sub_8003E8BC();
}

static void gtos_default_sync_error(void)
{
    (void)sub_8002FB98();
}

static void scus_default_sync_error(void)
{
    (void)sub_80012C14();
}

void sub_80015778(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x80015778, "GTEND.EXE");
    gt_cd_default_sync(status, result, 0x80025FD6, 0x80058A38,
        gtend_default_sync_error, 0x80015778);
}

void sub_8003E878(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x8003E878, "GTMENU.EXE");
    gt_cd_default_sync(status, result, 0x80073E26, 0x800A8570,
        gtmenu_default_sync_error, 0x8003E878);
}

void sub_80031460(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x80031460, "GTOS.EXE");
    gt_cd_default_sync(status, result, 0x8004F6A2, 0x80079EF8,
        gtos_default_sync_error, 0x80031460);
}

void sub_80012D28(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x80012D28, "SCUS_941.94");
    gt_cd_default_sync(status, result, 0x80036236, 0x800A36A0,
        scus_default_sync_error, 0x80012D28);
}

sint32 sub_800157BC(uint32 shift)
{
    FUNCTION_MARKER(0x800157BC, "GTEND.EXE");
    return gt_cd_audio_output_scale(0x80025FD4, shift, 0x800157BC);
}
