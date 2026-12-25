#include "batch.h"
#include <stdio.h>

uint32 sub_8004A328(uint32 data, uint32 index, uint32 text)
{
    FUNCTION_MARKER(0x8004A328, "GTMAIN.EXE");
    return gtmain_string_copy(data + index * 52 + 520, text);
}

uint32 sub_8004A86C(uint32 data, uint32 text, uint32 index)
{
    FUNCTION_MARKER(0x8004A86C, "GTMAIN.EXE");
    return sub_8004A328(data, index, text);
}

sint32 sub_8004A894(uint32 data)
{
    uint32 checksum;
    FUNCTION_MARKER(0x8004A894, "GTMAIN.EXE");
    printf((const char *)psx_addr(0x8008DCDC, 31));
    w_u32(data + 5896, 0);
    checksum = gtmain_data_checksum(data, 6016);
    w_u32(data + 5896, checksum);
    return printf((const char *)psx_addr(0x8008DCFC, 20), checksum);
}

uint32 sub_8004E3A0(uint32 ordering, uint32 x, uint32 y, uint8 red, uint8 green, uint8 blue)
{
    uint32 top = y << 16;
    uint32 color = red | ((uint32)green << 8) | ((uint32)blue << 16) | 0x01000000;
    FUNCTION_MARKER(0x8004E3A0, "GTMAIN.EXE");
    gtmain_packet_sprite(ordering, (x & 65535) | top, 0x3FF00000, 0x00F00100, color);
    gtmain_packet_page(ordering, 684);
    gtmain_packet_sprite(ordering, ((x + 256) & 65535) | top, 0x3FF00000, 0x00F00040, color);
    return gtmain_packet_page(ordering, 686);
}

sint32 sub_8004E07C(uint32 ordering, uint32 x, uint32 y, sint32 intensity)
{
    uint8 half = intensity >> 1;
    FUNCTION_MARKER(0x8004E07C, "GTMAIN.EXE");
    sub_8004E3A0(ordering + 8000, x, y, half, half, half);
    return gtmain_menu_stream_check();
}
