#include "batch.h"

static void gtos_frame_tick_dispatch(uint32 callback)
{
    if (callback != 0x8002A474) {
        gt_draft_failure("GTOS frame tick callback identity", callback);
    }
    gtend_runtime_noop();
}

static void scus_frame_tick_dispatch(uint32 callback)
{
    if (callback != 0x80011548) {
        gt_draft_failure("SCUS frame tick callback identity", callback);
    }
    gtend_runtime_noop();
}

void sub_8002A47C(void)
{
    FUNCTION_MARKER(0x8002A47C, "GTOS.EXE");
    gt_frame_counter_tick(0x80079F0C, 0x80079F00, 0x80079F04,
        gtos_frame_tick_dispatch);
}

void sub_80011550(void)
{
    FUNCTION_MARKER(0x80011550, "SCUS_941.94");
    gt_frame_counter_tick(0x800A3690, 0x800A3684, 0x800A3688,
        scus_frame_tick_dispatch);
}
