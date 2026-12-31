#include "batch.h"
#include "game_directory_state.h"

uint32 sub_80014E60(void)
{
    FUNCTION_MARKER(0x80014E60, "GTEND.EXE");
    return gt_cd_directory_reset(0x8003FA40, 0x8003FA30, 0x800594A0);
}

sint32 sub_80030680(void)
{
    FUNCTION_MARKER(0x80030680, "GTMENU.EXE");
    return gt_cd_directory_reset(0x80070E98, 0x80070E88, 0x800A83B0);
}

sint32 sub_8003121C(void)
{
    FUNCTION_MARKER(0x8003121C, "GTOS.EXE");
    return gt_cd_directory_reset(0x8006CC30, 0x8006CC20, 0x8007A980);
}

sint32 sub_8001230C(void)
{
    FUNCTION_MARKER(0x8001230C, "SCUS_941.94");
    return gt_cd_directory_reset(0x80036304, 0x800362F4, 0x800A40D0);
}
