#include "batch.h"

/* the original sound arguments are the nonnegative constants zero, one and six */
static uint32 gtos_saved_entry_sound(sint32 effect)
{
    return sub_8001409C(effect);
}

sint32 sub_8002065C(uint32 owner, uint32 input)
{
    FUNCTION_MARKER(0x8002065C, "GTOS.EXE");
    return gt_settings_saved_entry_input(owner, input, 0x800762F0,
        0x8004E840, 0x8004C3B4, gtos_saved_entry_sound,
        sub_80022AE4, sub_800203F8);
}
