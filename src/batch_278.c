#include "batch.h"

static void gtmenu_cd_init_error(void)
{
    (void)sub_8003E8BC();
}

static void gtmenu_cd_init_sync_native(uint8 status, uint8 *result)
{
    if (result && (result[0] & 0x10)) {
        return;
    }
    sub_8003E904(status, result);
}

static void gtmenu_cd_init_command(uint8 command, uint32 parameter)
{
    (void)sub_800404F8(command, parameter);
}

static const GT_CD_INIT_PROFILE gtmenu_cd_init_profile = {
    0x80073E2B, 0x80073E26, 0x80073E2A, 0x800A8570,
    0x80075440, 0x800A85C0, 0x80073E2C, 0x80073E29,
    0x80075448, 0x80075444,
    gtmenu_cd_init_error, gtend_bcd_decode, sub_8004048C,
    gtmenu_cd_init_sync_native, gtmenu_cd_init_command
};

void sub_8003E904(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x8003E904, "GTMENU.EXE");
    gt_cd_init_sync(status, result, &gtmenu_cd_init_profile);
}

uint32 sub_8003EAEC(void)
{
    FUNCTION_MARKER(0x8003EAEC, "GTMENU.EXE");
    return gt_cd_init_pending(&gtmenu_cd_init_profile);
}

uint32 sub_8004048C(uint32 value)
{
    uint32 shift = 0, packed = 0;
    FUNCTION_MARKER(0x8004048C, "GTMENU.EXE");
    while (value && shift < 32) {
        uint32 pair = r_u8(0x80077474 + value % 100);
        packed |= pair << shift;
        value /= 100;
        shift += 8;
    }
    return packed;
}

uint32 sub_8002FC10(uint32 value)
{
    uint32 shift = 0, packed = 0;
    FUNCTION_MARKER(0x8002FC10, "GTOS.EXE");
    while (value && shift < 32) {
        uint32 pair = r_u8(0x80052768 + value % 100);
        packed |= pair << shift;
        value /= 100;
        shift += 8;
    }
    return packed;
}

uint32 sub_80012C8C(uint32 value)
{
    uint32 shift = 0, packed = 0;
    FUNCTION_MARKER(0x80012C8C, "SCUS_941.94");
    while (value && shift < 32) {
        uint32 pair = r_u8(0x8003630C + value % 100);
        packed |= pair << shift;
        value /= 100;
        shift += 8;
    }
    return packed;
}
