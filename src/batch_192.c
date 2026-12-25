#include "batch.h"

uint32 sub_80049898(uint32 workspace, uint8 mode)
{
    uint32 cursor;
    uint32 index;

    FUNCTION_MARKER(0x80049898, "GTMAIN.EXE");
    w_u32(0x800BEA30, workspace);
    w_u32(0x800BEA34, workspace + 512);
    w_u8(0x800B53B3, mode);
    w_u8(0x800B53B2, 2);
    w_u16(workspace + 514, 0);
    w_u8(workspace + 512, 0);
    cursor = r_u32(0x800BEA34) + 3336;
    for (index = 0; index < 1024; ++index) {
        w_u16(cursor, 1024);
        cursor += 2;
    }
    return cursor;
}
