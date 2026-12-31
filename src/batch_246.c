#include "batch.h"
#include "game_pad_poll.h"

static void gtend_poll_notify(uint32 token, uint32 value)
{
    gt_pad_poll_notify(token, value, 0x80017508, 0x80040884, gt_native_pad_next_port);
}

static void gtmenu_poll_notify(uint32 token, uint32 value)
{
    gt_pad_poll_notify(token, value, 0x80041C04, 0x8007B5CC, gt_native_pad_next_port);
}

static void gtos_poll_notify(uint32 token, uint32 value)
{
    gt_pad_poll_notify(token, value, 0x8003DDE8, 0x80073A5C, gt_native_pad_next_port);
}

static void scus_poll_notify(uint32 token, uint32 value)
{
    gt_pad_poll_notify(token, value, 0x80013678, 0x800363E4, gt_native_pad_next_port);
}

static const GT_PAD_POLL_PROFILE gtend_pad_poll_profile = {
    0x80040884, 0x800452DC, sub_8001828C, sub_800184A0, gtend_poll_notify
};
static const GT_PAD_POLL_PROFILE gtmenu_pad_poll_profile = {
    0x8007B5CC, 0x8009B600, sub_80042988, sub_80042B9C, gtmenu_poll_notify
};
static const GT_PAD_POLL_PROFILE gtos_pad_poll_profile = {
    0x80073A5C, 0x80076C8C, sub_8003EB6C, sub_8003ED80, gtos_poll_notify
};
static const GT_PAD_POLL_PROFILE scus_pad_poll_profile = {
    0x800363E4, 0x80037FD0, sub_800143FC, sub_80014610, scus_poll_notify
};

uint32 sub_80017FFC(void)
{
    FUNCTION_MARKER(0x80017FFC, "GTEND.EXE");
    return gt_pad_poll(&gtend_pad_poll_profile);
}

uint32 sub_800426F8(void)
{
    FUNCTION_MARKER(0x800426F8, "GTMENU.EXE");
    return gt_pad_poll(&gtmenu_pad_poll_profile);
}

uint32 sub_8003E8DC(void)
{
    FUNCTION_MARKER(0x8003E8DC, "GTOS.EXE");
    return gt_pad_poll(&gtos_pad_poll_profile);
}

uint32 sub_8001416C(void)
{
    FUNCTION_MARKER(0x8001416C, "SCUS_941.94");
    return gt_pad_poll(&scus_pad_poll_profile);
}
