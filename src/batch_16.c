#include "batch.h"

uint32 sub_80010F68(uint32 flags)
{
    FUNCTION_MARKER(0x80010F68, "GTOS.EXE");
    return sub_8002AE80(0x800757A8, 4112, 0x801716AC, 2048, flags);
}

uint32 sub_80010FA0(uint32 destination, uint32 workspace, uint32 size)
{
    FUNCTION_MARKER(0x80010FA0, "GTOS.EXE");
    return sub_8002AE80(destination, 182272, workspace, size, 2);
}

uint32 sub_80010FD8(uint32 index)
{
    uint32 table;
    FUNCTION_MARKER(0x80010FD8, "GTOS.EXE");
    table = r_u32(0x800757C4);
    return sub_8002AF44(table + index * 20, 0);
}

uint32 sub_80011010(uint32 index, sint32 gain, uint32 pan, sint32 priority)
{
    uint32 table;
    FUNCTION_MARKER(0x80011010, "GTOS.EXE");
    table = r_u32(0x800757C4);
    return sub_80029920(table + index * 20, gain, pan, priority);
}

uint32 sub_800113F8(uint32 selection)
{
    uint32 slot;
    FUNCTION_MARKER(0x800113F8, "GTOS.EXE");
    for (slot = 0; slot < 4; ++slot) {
        uint32 image = ((selection & 1) << 2) + slot;
        LoadImagePSX((PSX_RECT *)psx_addr(0x8004D9F0 + slot * 8, 8),
            (uint32 *)psx_addr(0x8008CF7C + image * 27840, 27840));
        DrawSync(0);
        selection >>= 1;
    }
    return 0;
}

uint32 sub_80011494(void)
{
    uint32 value, shift, selection;
    FUNCTION_MARKER(0x80011494, "GTOS.EXE");
    value = r_s32(0x8004DA10) >= 5;
    shift = r_u32(0x8004DA14) & 31;
    selection = (value << shift) | ~((uint32)1 << shift);
    return sub_800113F8(selection);
}

uint32 sub_80011634(void)
{
    FUNCTION_MARKER(0x80011634, "GTOS.EXE");
    return r_u32(0x8004DA1C);
}

void sub_80011780(void)
{
    FUNCTION_MARKER(0x80011780, "GTOS.EXE");
    VSync(0);
    sub_8002A704(0);
}
