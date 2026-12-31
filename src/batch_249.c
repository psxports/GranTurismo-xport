#include "batch.h"
#include "game_pad_poll.h"

static const GT_PAD_EXCHANGE_PROFILE gtend_pad_exchange_profile = {
    0x80040884, 0x800596A0,
    gt_native_pad_set_rc2_wait, gt_native_pad_check_rc2_wait
};
static const GT_PAD_EXCHANGE_PROFILE gtmenu_pad_exchange_profile = {
    0x8007B5CC, 0x800A8830,
    gt_native_pad_set_rc2_wait, gt_native_pad_check_rc2_wait
};
static const GT_PAD_EXCHANGE_PROFILE gtos_pad_exchange_profile = {
    0x80073A5C, 0x8007AB90,
    gt_native_pad_set_rc2_wait, gt_native_pad_check_rc2_wait
};
static const GT_PAD_EXCHANGE_PROFILE scus_pad_exchange_profile = {
    0x800363E4, 0x800A42D0,
    gt_native_pad_set_rc2_wait, gt_native_pad_check_rc2_wait
};

sint32 sub_80018740(uint32 port, uint8 outgoing)
{
    FUNCTION_MARKER(0x80018740, "GTEND.EXE");
    return gt_pad_exchange_timed(port, outgoing, &gtend_pad_exchange_profile);
}

sint32 sub_80042E3C(uint32 port, uint8 outgoing)
{
    FUNCTION_MARKER(0x80042E3C, "GTMENU.EXE");
    return gt_pad_exchange_timed(port, outgoing, &gtmenu_pad_exchange_profile);
}

sint32 sub_8003F020(uint32 port, uint8 outgoing)
{
    FUNCTION_MARKER(0x8003F020, "GTOS.EXE");
    return gt_pad_exchange_timed(port, outgoing, &gtos_pad_exchange_profile);
}

sint32 sub_800148B0(uint32 port, uint8 outgoing)
{
    FUNCTION_MARKER(0x800148B0, "SCUS_941.94");
    return gt_pad_exchange_timed(port, outgoing, &scus_pad_exchange_profile);
}
