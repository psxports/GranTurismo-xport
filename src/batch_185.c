#include "batch.h"
#include "psx_press.h"
#include "psx_spu.h"

uint32 sub_80010204(void)
{
    FUNCTION_MARKER(0x80010204, "GTMENU.EXE");
    ResetCallback();
    CdInit();
    gtmenu_voices_initialize();
    sub_80040674();
    ResetGraph(3);
    DecDCTReset(0);
    InitGeom();
    sub_800406B8(1);
    w_u32(0x80070E90, 0x8007D240);
    sub_8003089C(2);
    sub_800308F0(0x8004F850, 0x800A8850, 0x4000);
    sub_80030A50(0x8009B820);
    sub_8001057C();
    return sub_80011F54();
}

sint32 sub_800102CC(void)
{
    FUNCTION_MARKER(0x800102CC, "GTMENU.EXE");
    sub_80011FBC();
    sub_80040980();
    sub_800409E4();
    return StopCallback();
}
