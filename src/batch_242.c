#include "batch.h"
#include "game_stream_requests.h"

static void gtend_stream_request_stop(uint32 stop)
{
    (void)sub_800124A0(stop);
}

static void gtos_stream_request_stop(uint32 stop)
{
    (void)sub_8002FAD8(stop);
}

static const GT_STREAM_REQUEST_PROFILE gtend_stream_request_profile = {
    0x80025FDA, 0x80025FD7, 0x80058C84, 0x80058C8C,
    sub_800129D8, gtend_stream_request_stop, sub_80014458, sub_800144FC
};

static const GT_STREAM_REQUEST_PROFILE gtos_stream_request_profile = {
    0x8004F6A6, 0x8004F6A3, 0x8007A164, 0x8007A16C,
    sub_8002AD20, gtos_stream_request_stop, sub_8003087C, sub_80030920
};

uint32 sub_800149E8(void)
{
    FUNCTION_MARKER(0x800149E8, "GTEND.EXE");
    return gt_stream_request_begin(&gtend_stream_request_profile);
}

uint32 sub_80014A80(void)
{
    FUNCTION_MARKER(0x80014A80, "GTEND.EXE");
    return gt_stream_request_pause(&gtend_stream_request_profile);
}

uint32 sub_80030E0C(void)
{
    FUNCTION_MARKER(0x80030E0C, "GTOS.EXE");
    return gt_stream_request_begin(&gtos_stream_request_profile);
}
