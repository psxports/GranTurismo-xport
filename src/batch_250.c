#include "batch.h"
#include "game_pad_poll.h"

static const GT_PAD_START_PROFILE gtend_pad_start_profile = {
    0x80040884, gt_pad_packet_invoke, gt_native_pad_sio_rw
};
static const GT_PAD_START_PROFILE gtmenu_pad_start_profile = {
    0x8007B5CC, gt_pad_packet_invoke, gt_native_pad_sio_rw
};
static const GT_PAD_START_PROFILE gtos_pad_start_profile = {
    0x80073A5C, gt_pad_packet_invoke, gt_native_pad_sio_rw
};
static const GT_PAD_START_PROFILE scus_pad_start_profile = {
    0x800363E4, gt_pad_packet_invoke, gt_native_pad_sio_rw
};

sint32 sub_800198D0(uint32 port)
{
    FUNCTION_MARKER(0x800198D0, "GTEND.EXE");
    return gt_pad_packet_start(port, &gtend_pad_start_profile);
}

sint32 sub_80043FCC(uint32 port)
{
    FUNCTION_MARKER(0x80043FCC, "GTMENU.EXE");
    return gt_pad_packet_start(port, &gtmenu_pad_start_profile);
}

sint32 sub_800401B0(uint32 port)
{
    FUNCTION_MARKER(0x800401B0, "GTOS.EXE");
    return gt_pad_packet_start(port, &gtos_pad_start_profile);
}

sint32 sub_80015A40(uint32 port)
{
    FUNCTION_MARKER(0x80015A40, "SCUS_941.94");
    return gt_pad_packet_start(port, &scus_pad_start_profile);
}
