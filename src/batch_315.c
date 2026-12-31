#include "batch.h"

uint32 sub_800130D4(uint32 state, uint32 packet)
{
    FUNCTION_MARKER(0x800130D4, "SCUS_941.94");
    return gt_input_decode_with(state, packet, gtend_controller_buttons_clear,
        gtend_controller_buttons_update, gtend_controller_repeat);
}
