#include "batch.h"

sint32 sub_80018240(sint32 selected, uint32 player)
{
    sint32 previous;
    FUNCTION_MARKER(0x80018240, "GTOS.EXE");
    previous = r_s8(0x800762D2 + player);
    if (previous != selected) {
        w_u8(0x800762D2 + player, selected);
        w_u8(0x800762D6 + player, 0);
    }
    return previous;
}

uint32 sub_8001AA2C(void)
{
    uint32 unlocked;
    FUNCTION_MARKER(0x8001AA2C, "GTOS.EXE");
    unlocked = r_u8(0x8007ABDD);
    return sub_8001AA34(unlocked);
}

uint32 sub_8001AB3C(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x8001AB3C, "GTOS.EXE");
    sub_80019924();
    sub_800197E4(0);
    selected = r_s8(0x8004E415);
    sub_80018240(selected, 0);
    return 0;
}
