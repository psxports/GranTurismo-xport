#include "game_frame_wait.h"
#include "batch.h"

void sub_8002FCD0(uint32 draw)
{
    uint32 index, environment;
    FUNCTION_MARKER(0x8002FCD0, "GTOS.EXE");
    index = r_u32(draw ? 0x8007A13C : 0x8007A138);
    environment = 0x8007A058 + index * 20;
    PutDispEnv((DISPENV *)psx_addr(environment, sizeof(DISPENV)));
}

void sub_8002FD24(uint32 draw)
{
    uint32 index, environment;
    FUNCTION_MARKER(0x8002FD24, "GTOS.EXE");
    index = r_u32(draw ? 0x8007A13C : 0x8007A138);
    environment = 0x8007A080 + index * 92;
    PutDrawEnv((DRAWENV *)psx_addr(environment, sizeof(DRAWENV)));
}

void sub_8002B224(void)
{
    FUNCTION_MARKER(0x8002B224, "GTOS.EXE");
    sub_8002FCD0(0);
    sub_8002FD24(1);
}

void sub_80038CE0(void)
{
    FUNCTION_MARKER(0x80038CE0, "GTOS.EXE");
    gt_frame_wait(0x8007A144);
}

void sub_80038D2C(uint32 index)
{
    uint32 ordering;
    FUNCTION_MARKER(0x80038D2C, "GTOS.EXE");
    ordering = sub_8003A474(index);
    DrawOTag((uint32 *)psx_addr(ordering, 4));
}

void sub_8002F3E4(void)
{
    FUNCTION_MARKER(0x8002F3E4, "GTOS.EXE");
    ResetGraph(1);
    sub_8002B224();
}

uint32 sub_8002F40C(uint32 draw)
{
    FUNCTION_MARKER(0x8002F40C, "GTOS.EXE");
    sub_8002F2F8((sint32)draw);
    return sub_80038CA0(draw);
}

void sub_8002F438(uint32 mode)
{
    uint32 drawing, display;
    FUNCTION_MARKER(0x8002F438, "GTOS.EXE");
    drawing = r_u32(0x8007A13C);
    display = r_u32(0x8007A138);
    w_u32(0x8007A138, drawing);
    w_u32(0x8007A13C, display);
    if (mode == 2) DrawSync(0);
    if (mode == 1 || mode == 2) sub_80038CE0();
    sub_8002B224();
    if (!r_u32(0x8007A140)) sub_8002A704(1);
}

void sub_8002F4C0(uint32 draw)
{
    uint32 index;
    FUNCTION_MARKER(0x8002F4C0, "GTOS.EXE");
    index = r_u32(draw ? 0x8007A13C : 0x8007A138);
    sub_80038D2C(index);
}
