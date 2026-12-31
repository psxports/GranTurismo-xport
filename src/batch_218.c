#include "batch.h"

uint32 sub_800212EC(uint32 ordering, sint32 x, sint32 y, sint32 intensity,
    sint32 entry, uint32 selected, sint32 mode, uint32 footer)
{
    uint32 animation, records;
    FUNCTION_MARKER(0x800212EC, "GTOS.EXE");
    animation = r_u8(0x80076329);
    records = r_u32(0x800792C4);
    return sub_800212FC(ordering, x, y, intensity, entry, selected, mode, footer,
        animation, records);
}
