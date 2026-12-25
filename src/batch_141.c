#include "batch.h"

uint32 sub_8001C204(uint32 unlocked)
{
    uint32 descriptor, count;
    FUNCTION_MARKER(0x8001C204, "GTOS.EXE");
    if (!unlocked) {
        descriptor = r_u32(0x8004E2B4);
        w_u8(descriptor + 8, 8);
    }
    count = sub_80023C54() + 6;
    w_u8(0x8004E2B0, count);
    w_u8(0x8004E2C0, count);
    sub_80019A80();
    sub_80012654(1);
    sub_80019924();
    sub_800198CC(0);
    sub_800198CC(1);
    sub_80018240(0, 0);
    sub_80018240(0, 1);
    w_u8(0x800792B0, 0);
    w_u8(0x800792B1, 0);
    gtmain_menu_selector_reset(0x8004E2B0);
    gtmain_menu_selector_reset(0x8004E2C0);
    return 0;
}

uint32 sub_8001C1FC(void)
{
    uint32 unlocked;
    FUNCTION_MARKER(0x8001C1FC, "GTOS.EXE");
    unlocked = r_u8(0x8007ABDD);
    return sub_8001C204(unlocked);
}
