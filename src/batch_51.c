#include "batch.h"

uint32 sub_8003A474(uint32 index)
{
    uint32 count, table;
    FUNCTION_MARKER(0x8003A474, "GTOS.EXE");
    count = r_u32(0x8007A160);
    table = r_u32(0x8007A154 + index * 4);
    return count * 4 + table - 4;
}

uint32 sub_8003EA48(void)
{
    uint32 result;
    FUNCTION_MARKER(0x8003EA48, "GTOS.EXE");
    result = r_u32(0x80073A74);
    w_u32(0x80073A74, 0);
    return result;
}
