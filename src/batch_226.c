#include "batch.h"
#include "game_cd_stop.h"

static sint32 gtend_cd_stop_query(uint32 stop)
{
    return sub_800124A0(stop);
}

static sint32 gtos_cd_stop_query(uint32 stop)
{
    return sub_8002FAD8(stop);
}

sint32 sub_80013D88(void)
{
    FUNCTION_MARKER(0x80013D88, "GTEND.EXE");
    return gt_cd_stop_request(0x80025FD7, gtend_cd_stop_query);
}

sint32 sub_8002FB6C(void)
{
    FUNCTION_MARKER(0x8002FB6C, "GTOS.EXE");
    return gt_cd_stop_request(0x8004F6A3, gtos_cd_stop_query);
}

uint32 sub_8002BA84(uint32 wait)
{
    FUNCTION_MARKER(0x8002BA84, "GTOS.EXE");
    return gt_cd_stop_wait(wait, sub_8002FB6C, gtos_cd_stop_query);
}
