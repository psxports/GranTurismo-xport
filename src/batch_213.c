#include "psx_spu.h"
#include "batch.h"
#include <stdio.h>

void sub_8001022C(void)
{
    uint32 heap, size, end;
    FUNCTION_MARKER(0x8001022C, "GTOS.EXE");
    sub_80040CA4();
    heap = r_u32(0x80073ABC);
    size = r_u32(0x80073AB8);
    end = heap + size;
    printf("Heap: area = %08X, size = %08X, end = %08X\n", heap, size, end);
    printf("Menu: other = %08X\n", 0x28730);
    if (end > 0x801EFF00)
    {
        printf("Warning: not enough memory.\n");
    }
    ResetCallback();
    CdInit();
    sub_8003CBE0();
    InitCARD(0);
    StartCARD();
    sub_8003A6AC();
    _bu_init();
    ResetGraph(3);
    DecDCTReset(0);
    InitGeom();
    sub_8003A6F0(1);
    sub_8003A874();
    sub_80029A10(0x8007ABA0);
    w_u32(0x800756D8, 0x80010154);
    w_u32(0x800756DC, 0xFFFFFFFF);
    sub_8003A8F8(0x800756D0);
    sub_8003CC90();
    sub_8003CC5C(60);
    sub_8003CD30(60);
    /* mode four does not consume the optional delay or feedback arguments */
    sub_8003CD40(4, 0, 0);
    gtend_sound_reverb_enable(1);
    sub_8001017C();
    w_u8(0x80081795, 0);
    sub_80029AAC(0x80081722);
    sub_80029AAC(0x8008174B);
    sub_80029B98(0x8004B2E0, 0x801B16C0, 0x4000);
    sub_80029CF8();
    sub_80010F68(0);
    sub_80029D78();
    gtend_80015f08(1);
    if (!r_u8(0x8007ABDC))
    {
        w_u8(0x8007ABDC, 1);
        sub_800106A0();
        sub_800109A0();
    }
    gtmain_spu_master_volume(0x2AAA, 0x2AAA);
    sub_800117A8();
}
