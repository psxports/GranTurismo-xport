#include "batch.h"

uint32 sub_8007F570(uint32 enabled, uint32 unchanged_result)
{
    FUNCTION_MARKER(0x8007F570, "GTMAIN.EXE");
    if (enabled != 0) {
        return gtmain_sound_voices_reset();
    }
    return unchanged_result;
}

uint32 sub_80030234(uint32 enabled, uint32 unchanged_result)
{
    FUNCTION_MARKER(0x80030234, "GTMENU.EXE");
    if (enabled != 0) {
        return gtmenu_voices_stop_all();
    }
    return unchanged_result;
}

uint32 sub_8003D988(uint32 enabled, uint32 unchanged_result)
{
    FUNCTION_MARKER(0x8003D988, "GTOS.EXE");
    if (enabled != 0) {
        return sub_8003D9AC();
    }
    return unchanged_result;
}

uint32 sub_8004312C(void)
{
    FUNCTION_MARKER(0x8004312C, "GTMENU.EXE");
    w_u32(0x8007B594u, 0x80043160u);
    w_u32(0x8007B598u, 0x80043574u);
    w_u32(0x8007B59Cu, 0x80043234u);
    return 0x80043234u;
}

uint32 sub_8003F310(void)
{
    FUNCTION_MARKER(0x8003F310, "GTOS.EXE");
    w_u32(0x80073A24u, 0x8003F344u);
    w_u32(0x80073A28u, 0x8003F758u);
    w_u32(0x80073A2Cu, 0x8003F418u);
    return 0x8003F418u;
}

uint32 sub_80014BA0(void)
{
    FUNCTION_MARKER(0x80014BA0, "SCUS_941.94");
    w_u32(0x800363ACu, 0x80014BD4u);
    w_u32(0x800363B0u, 0x80014FE8u);
    w_u32(0x800363B4u, 0x80014CA8u);
    return 0x80014CA8u;
}

