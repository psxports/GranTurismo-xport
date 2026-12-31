#include "batch.h"
#include "game_frame_bind.h"

uint32 gtend_80012534(uint32 alternate)
{
    FUNCTION_MARKER(0x80012534, "GTEND.EXE");
    return gt_frame_draw_apply(alternate, 0x80058C58, 0x80058C5C, 0x80058BA0);
}

uint32 sub_80012590_gtend(uint32 first, uint32 second, uint32 count)
{
    FUNCTION_MARKER(0x80012590, "GTEND.EXE");
    gtend_ordering_initialize(first, second, count);
    return gtend_ordering_clear(2);
}

uint32 sub_800125B8(uint32 first, uint32 second, uint32 capacity)
{
    FUNCTION_MARKER(0x800125B8, "GTEND.EXE");
    return gt_packet_buffers_publish(first, second, capacity, 0x80058A58);
}
