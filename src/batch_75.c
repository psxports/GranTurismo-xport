#include "batch.h"

uint32 sub_80023C00(sint32 competitor)
{
    uint32 cursor, end;
    FUNCTION_MARKER(0x80023C00, "GTOS.EXE");
    if (competitor < 4) return 1;
    cursor = 0x80080DDC + ((uint32)competitor << 2);
    end = cursor + 0x8EF;
    cursor += 0x8EC;
    for (;;) {
        if (!r_u8(cursor)) return 0;
        ++cursor;
        if ((sint32)cursor >= (sint32)end) return 1;
    }
}

uint32 sub_80023C54(void)
{
    uint32 index, total = 0;
    FUNCTION_MARKER(0x80023C54, "GTOS.EXE");
    for (index = 0; index < 4; ++index) total += sub_80023C00(index + 8);
    return total;
}
