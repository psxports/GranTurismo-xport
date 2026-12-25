#include "batch.h"

uint32 sub_80040420(uint32 index)
{
    uint32 packet, bytes;
    FUNCTION_MARKER(0x80040420, "GTMENU.EXE");
    packet = r_u32(0x800A8440 + index * 4);
    bytes = r_u32(0x800A8430);
    w_u32(0x800A8448, index);
    w_u32(0x800A8434, packet);
    packet += bytes;
    w_u32(0x800A8438, packet);
    return packet;
}

uint32 sub_8003E618(uint32 alternate)
{
    uint32 index;
    FUNCTION_MARKER(0x8003E618, "GTMENU.EXE");
    index = r_u32(alternate ? 0x800A854C : 0x800A8548);
    return sub_80040420(index);
}

uint32 sub_80034C24(sint32 mode)
{
    FUNCTION_MARKER(0x80034C24, "GTMENU.EXE");
    gtmenu_display_buffers_clear(mode);
    return sub_8003E618(mode);
}

uint32 sub_8002394C(sint32 mode)
{
    FUNCTION_MARKER(0x8002394C, "GTMENU.EXE");
    sub_80034C24(mode);
    return gtmenu_input_update();
}
