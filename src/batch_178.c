#include "batch.h"
#include "psx.h"
#include "psx_spu.h"

/* original SCUS_941.94:800102DC, full MIPS and pseudocode */
uint32 sub_800102DC(void)
{
    FUNCTION_MARKER(0x800102DC, "SCUS_941.94");
    sub_80016144();
    ResetCallback();
    CdInit();
    sub_80012E80();
    ResetGraph(3);
    InitGeom();
    sub_80012EC4(1);
    sub_8007BD58(0x80048190, 0, 0xB3C0);
    w_u32(0x80048190, 0x47546F73);
    w_u16(0x8004ECEA, 0x0EE1);
    w_u16(0x8004ECE8, 0xD6);
    w_u8(0x8004ECED, 2);
    w_u8(0x8004ECF7, 255);
    w_u8(0x8004ECF8, 255);
    w_u8(0x8004ECFB, 1);
    w_u8(0x8004ED06, 1);
    w_u8(0x8004ECFD, 1);
    w_u8(0x8004ED09, 1);
    w_u8(0x800481CD, 6);
    w_u8(0x8004ECF3, 1);
    sub_80010B98(0x8004ED12);
    sub_80010B98(0x8004ED3B);
    sub_80010298();
    sub_80010C84(0x8001E308, 0x800A84A0, 0, 0);
    sub_80010A44();
    while (sub_80010CB4()) {}
    SpuInit();
    sub_80010DC8(0x80048190);
    scus_spu_shutdown();
    sub_80012F90();
    sub_80012FF4();
    StopCallback();
    return sub_80010F18(0x800A84A0);
}
