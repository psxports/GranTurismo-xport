#include "game_frame_wait.h"
#include "batch.h"

uint32 sub_80011D1C(sint32 mode)
{
    FUNCTION_MARKER(0x80011D1C, "SCUS_941.94");
    sub_80011C08(mode);
    return sub_80012B38(mode);
}

void sub_80011D48(uint32 mode)
{
    uint32 drawing, display;
    FUNCTION_MARKER(0x80011D48, "SCUS_941.94");
    drawing = r_u32(0x800A37CC);
    display = r_u32(0x800A37C8);
    w_u32(0x800A37C8, drawing);
    w_u32(0x800A37CC, display);
    if (mode == 2) DrawSync(0);
    if (mode == 1 || mode == 2) sub_80012B78();
    sub_80012B10();
    if (!r_u32(0x800A37D0)) sub_80012BC4(1);
}

void sub_80011DD0(uint32 draw)
{
    uint32 index;
    FUNCTION_MARKER(0x80011DD0, "SCUS_941.94");
    index = r_u32(draw ? 0x800A37CC : 0x800A37C8);
    sub_80012BEC(index);
}

void sub_80012B10(void)
{
    FUNCTION_MARKER(0x80012B10, "SCUS_941.94");
    sub_80012D6C(0);
    sub_80012DC0(1);
}

uint32 sub_80012B38(uint32 draw)
{
    uint32 index;
    FUNCTION_MARKER(0x80012B38, "SCUS_941.94");
    index = r_u32(draw ? 0x800A37CC : 0x800A37C8);
    return sub_80012E1C(index);
}

void sub_80012B78(void)
{
    FUNCTION_MARKER(0x80012B78, "SCUS_941.94");
    gt_frame_wait(0x800A37D4);
}

void sub_80012BC4(uint32 mode)
{
    FUNCTION_MARKER(0x80012BC4, "SCUS_941.94");
    w_u32(0x800A37D0, mode);
    SetDispMask(mode != 0);
}

void sub_80012BEC(uint32 index)
{
    uint32 ordering;
    FUNCTION_MARKER(0x80012BEC, "SCUS_941.94");
    ordering = sub_80012E58(index);
    DrawOTag((uint32 *)psx_addr(ordering, 4));
}

void sub_80012D6C(uint32 draw)
{
    uint32 index, environment;
    FUNCTION_MARKER(0x80012D6C, "SCUS_941.94");
    index = r_u32(draw ? 0x800A37CC : 0x800A37C8);
    environment = 0x800A36E8 + index * 20;
    PutDispEnv((DISPENV *)psx_addr(environment, sizeof(DISPENV)));
}

void sub_80012DC0(uint32 draw)
{
    uint32 index, environment;
    FUNCTION_MARKER(0x80012DC0, "SCUS_941.94");
    index = r_u32(draw ? 0x800A37CC : 0x800A37C8);
    environment = 0x800A3710 + index * 92;
    PutDrawEnv((DRAWENV *)psx_addr(environment, sizeof(DRAWENV)));
}

uint32 sub_80012E1C(uint32 index)
{
    uint32 packet, bytes, end;
    FUNCTION_MARKER(0x80012E1C, "SCUS_941.94");
    packet = r_u32(0x800A36B8 + index * 4);
    bytes = r_u32(0x800A36A8);
    w_u32(0x800A36C0, index);
    w_u32(0x800A36AC, packet);
    end = packet + bytes;
    w_u32(0x800A36B0, end);
    return end;
}

uint32 sub_80012E58(uint32 index)
{
    uint32 count, table;
    FUNCTION_MARKER(0x80012E58, "SCUS_941.94");
    count = r_u32(0x800A37F0);
    table = r_u32(0x800A37E4 + index * 4);
    return count * 4 + table - 4;
}
