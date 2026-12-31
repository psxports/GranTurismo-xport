#include "batch.h"
#include "game_stream_callbacks.h"

static void gtend_stream_ready_guest(uint8 status, uint32 packet)
{
    (void)sub_800148D0(status, packet);
}

static void gtend_stream_sync_native(uint8 status, uint8 *result)
{
    gt_stream_callback_guest(status, result, sub_800146D4,
        gtend_local_stack_push, gtend_local_stack_pop, 0x800146D4);
}

static void gtend_stream_ready_native(uint8 status, uint8 *result)
{
    gt_stream_callback_guest(status, result, gtend_stream_ready_guest,
        gtend_local_stack_push, gtend_local_stack_pop, 0x800148D0);
}

static void gtos_stream_sync_native(uint8 status, uint8 *result)
{
    gt_stream_callback_guest(status, result, sub_80030AF8,
        gtos_local_stack_push, gtos_local_stack_pop, 0x80030AF8);
}

static void gtos_stream_ready_guest(uint8 status, uint32 packet)
{
    (void)sub_80030CF4(status, packet);
}

static void gtos_stream_ready_native(uint8 status, uint8 *result)
{
    if (status == 5u && result && (result[0] & 0x10u)) {
        return;
    }
    gt_stream_callback_guest(status, result, gtos_stream_ready_guest,
        gtos_local_stack_push, gtos_local_stack_pop, 0x80030CF4);
}

void sub_80014458(void)
{
    FUNCTION_MARKER(0x80014458, "GTEND.EXE");
    gt_stream_callbacks_install(0x80025FD8, gtend_stream_sync_native, gtend_stream_ready_native);
}

void sub_8003087C(void)
{
    FUNCTION_MARKER(0x8003087C, "GTOS.EXE");
    gt_stream_callbacks_install(0x8004F6A4, gtos_stream_sync_native, gtos_stream_ready_native);
}
