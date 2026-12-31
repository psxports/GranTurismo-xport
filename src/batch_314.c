#include "batch.h"

static void gtos_init_error(void)
{
    (void)sub_8002FB98();
}

static void scus_init_error(void)
{
    (void)sub_80012C14();
}

static void gtos_init_callback(uint8 status, uint8 *result)
{
    sub_8002AB38(status, result);
}

static void scus_init_callback(uint8 status, uint8 *result)
{
    sub_80011E64(status, result);
}

static void gtos_init_command(uint8 command, uint32 parameter)
{
    (void)sub_8002FC7C(command, parameter);
}

static void scus_init_command(uint8 command, uint32 parameter)
{
    (void)sub_80012CF8(command, parameter);
}

static const GT_CD_INIT_PROFILE gtos_init_profile = {
    0x8004F6A7, 0x8004F6A2, 0x8004F6A6, 0x80079EF8,
    0x8004F6C0, 0x80079F20, 0x8004F6A8, 0x8004F6A5,
    0x8004F6C8, 0x8004F6C4,
    gtos_init_error, gtend_bcd_decode, sub_8002FC10,
    gtos_init_callback, gtos_init_command
};

static const GT_CD_INIT_PROFILE scus_init_profile = {
    0x8003623B, 0x80036236, 0x8003623A, 0x800A36A0,
    0x800362E8, 0x800A3800, 0x8003623C, 0x80036239,
    0x800362F0, 0x800362EC,
    scus_init_error, gtend_bcd_decode, sub_80012C8C,
    scus_init_callback, scus_init_command
};

void sub_8002AB38(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x8002AB38, "GTOS.EXE");
    gt_cd_init_sync(status, result, &gtos_init_profile);
}

uint32 sub_8002AD20(void)
{
    FUNCTION_MARKER(0x8002AD20, "GTOS.EXE");
    return gt_cd_init_pending(&gtos_init_profile);
}

void sub_80011E64(uint8 status, const uint8 *result)
{
    FUNCTION_MARKER(0x80011E64, "SCUS_941.94");
    gt_cd_init_sync(status, result, &scus_init_profile);
}

uint32 sub_8001204C(void)
{
    FUNCTION_MARKER(0x8001204C, "SCUS_941.94");
    return gt_cd_init_pending(&scus_init_profile);
}
