#include "batch.h"
#include "game_cd_init.h"

static void gtend_cd_init_error(void)
{
    (void)sub_800140F8();
}

static void gtend_cd_init_command(uint8 command, uint32 parameter)
{
    (void)sub_800141DC(command, parameter);
}

static const GT_CD_INIT_PROFILE gtend_cd_init_profile = {
    0x80025FDB, 0x80025FD6, 0x80025FDA, 0x80058A38,
    0x80025FE4, 0x80058A70, 0x80025FDC, 0x80025FD9,
    0x80025FEC, 0x80025FE8,
    gtend_cd_init_error, gtend_bcd_decode, gtend_bcd_encode,
    sub_800127F0, gtend_cd_init_command
};

/* original GTEND.EXE:800127F0 */
void sub_800127F0(uint8 status, uint8 *result)
{
    FUNCTION_MARKER(0x800127F0, "GTEND.EXE");
    gt_cd_init_sync(status, result, &gtend_cd_init_profile);
}

/* original GTEND.EXE:800129D8 */
uint32 sub_800129D8(void)
{
    FUNCTION_MARKER(0x800129D8, "GTEND.EXE");
    return gt_cd_init_pending(&gtend_cd_init_profile);
}
