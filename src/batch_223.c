#include "batch.h"

void gtos_restore_loader_context(GTMainStartupState *state)
{
    gt_loader_restore(state, 0x8004D92C);
}

void gtend_restore_loader_context(GTMainStartupState *state)
{
    gt_loader_restore(state, 0x80025610);
}

void sub_80010000_gtend(GTMainStartupState *state)
{
    uint32 result;
    FUNCTION_MARKER(0x80010000, "GTEND.EXE");
    gt_loader_prepare(state, 0x80025610, 0x80023840, 0x80025610, 0x80042378, 0x8005D864);
    sub_8001D260();
    result = gtend_main();
    state->result = sub_8001D100(result);
}
