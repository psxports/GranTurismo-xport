#include "batch.h"
#include "game_cd_mode.h"

/* original GTEND.EXE:80012AE4 */
uint32 sub_80012AE4(uint32 mode)
{
    FUNCTION_MARKER(0x80012AE4, "GTEND.EXE");
    return gt_cd_mode_set(mode, 0x80025FE0);
}

/* original GTMENU.EXE:8003089C */
uint32 sub_8003089C(uint32 mode)
{
    FUNCTION_MARKER(0x8003089C, "GTMENU.EXE");
    return gt_cd_mode_set(mode, 0x80073E30);
}
