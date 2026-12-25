#include "batch.h"

sint32 sub_8002F17C(void)
{
    FUNCTION_MARKER(0x8002F17C, "GTOS.EXE");
    return r_s16(0x801B16D2);
}

uint32 sub_80038DB8(uint32 strings, uint32 index)
{
    /* original occurrences
     * GTOS.EXE:0x8002E7DC
     * GTOS.EXE:0x80038DB8
     */
    return gtend_packed_bytes_entry(strings, index) + 1;
}

uint32 sub_80038DAC(uint32 index)
{
    uint32 strings;
    FUNCTION_MARKER(0x80038DAC, "GTOS.EXE");
    strings = r_u32(0x801B16F4);
    return sub_80038DB8(strings, index);
}

uint32 sub_8003A438(uint32 index)
{
    uint32 packet, bytes, end;
    FUNCTION_MARKER(0x8003A438, "GTOS.EXE");
    packet = r_u32(0x8007A030 + (index << 2));
    bytes = r_u32(0x8007A020);
    w_u32(0x8007A038, index);
    w_u32(0x8007A024, packet);
    end = packet + bytes;
    w_u32(0x8007A028, end);
    return end;
}

uint32 sub_80038CA0(uint32 draw)
{
    uint32 index;
    FUNCTION_MARKER(0x80038CA0, "GTOS.EXE");
    if (draw) index = r_u32(0x8007A13C);
    else index = r_u32(0x8007A138);
    return sub_8003A438(index);
}

uint32 sub_80038D54(uint32 callback)
{
    uint32 previous;
    FUNCTION_MARKER(0x80038D54, "GTOS.EXE");
    previous = r_u32(0x8004FB40);
    if (!callback) callback = 0x8002C7FC;
    w_u32(0x8004FB40, callback);
    return previous;
}
