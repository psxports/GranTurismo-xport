#include "batch.h"
#include "game_pad_poll.h"

static uint32 gtend_step_notify(uint32 token, uint32 value)
{
    return gt_pad_poll_notify(token, value, 0x80017508, 0x80040884, gt_native_pad_next_port);
}

static uint32 gtmenu_step_notify(uint32 token, uint32 value)
{
    return gt_pad_poll_notify(token, value, 0x80041C04, 0x8007B5CC, gt_native_pad_next_port);
}

static uint32 gtos_step_notify(uint32 token, uint32 value)
{
    return gt_pad_poll_notify(token, value, 0x8003DDE8, 0x80073A5C, gt_native_pad_next_port);
}

static uint32 scus_step_notify(uint32 token, uint32 value)
{
    return gt_pad_poll_notify(token, value, 0x80013678, 0x800363E4, gt_native_pad_next_port);
}

static const GT_PAD_STEP_PROFILE gtend_pad_step_profile = {
    0x80040884, 0x800596A0, gtend_pad_stage_callback, gtend_step_notify,
    gt_native_pad_set_rc2_wait, gt_native_pad_clear_sio0_irq
};
static const GT_PAD_STEP_PROFILE gtmenu_pad_step_profile = {
    0x8007B5CC, 0x800A8830, gtmenu_pad_stage_callback, gtmenu_step_notify,
    gt_native_pad_set_rc2_wait, gt_native_pad_clear_sio0_irq
};
static const GT_PAD_STEP_PROFILE gtos_pad_step_profile = {
    0x80073A5C, 0x8007AB90, gtos_pad_stage_callback, gtos_step_notify,
    gt_native_pad_set_rc2_wait, gt_native_pad_clear_sio0_irq
};
static const GT_PAD_STEP_PROFILE scus_pad_step_profile = {
    0x800363E4, 0x800A42D0, scus_pad_stage_callback, scus_step_notify,
    gt_native_pad_set_rc2_wait, gt_native_pad_clear_sio0_irq
};

uint32 sub_800184A0(uint32 port)
{
    FUNCTION_MARKER(0x800184A0, "GTEND.EXE");
    return gt_pad_protocol_step(port, &gtend_pad_step_profile);
}

uint32 sub_80042B9C(uint32 port)
{
    FUNCTION_MARKER(0x80042B9C, "GTMENU.EXE");
    return gt_pad_protocol_step(port, &gtmenu_pad_step_profile);
}

uint32 sub_8003ED80(uint32 port)
{
    FUNCTION_MARKER(0x8003ED80, "GTOS.EXE");
    return gt_pad_protocol_step(port, &gtos_pad_step_profile);
}

uint32 sub_80014610(uint32 port)
{
    FUNCTION_MARKER(0x80014610, "SCUS_941.94");
    return gt_pad_protocol_step(port, &scus_pad_step_profile);
}
