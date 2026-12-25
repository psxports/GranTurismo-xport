#include "batch.h"
#include "game_local_stack.h"
#include <stdio.h>

uint32 sub_80019974(uint32 ordering, sint32 x, sint32 y, uint32 palette, sint32 intensity)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 corners, color, result;
    FUNCTION_MARKER(0x80019974, "GTOS.EXE");
    frame = gtos_local_stack_push(0x18, 0x80019974);
    corners = frame.address + 0x10;
    w_u16(corners, (uint32)x + 1);
    w_u16(corners + 2, (uint32)y + 1);
    w_u16(corners + 4, (uint32)x + 12);
    w_u16(corners + 6, (uint32)y + 12);
    color = sub_80013CBC(palette, intensity);
    sub_8002A050(ordering, corners, color);
    w_u16(corners, x);
    w_u16(corners + 2, y);
    w_u16(corners + 4, (uint32)x + 13);
    w_u16(corners + 6, (uint32)y + 13);
    result = sub_8002A050(ordering, corners, 0);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_80019A3C(void)
{
    sint32 resource;
    FUNCTION_MARKER(0x80019A3C, "GTOS.EXE");
    w_u8(0x800762E1, 1);
    resource = sub_8002C0DC(23);
    sub_8002C10C(resource, 1);
    return (uint32)printf((const char *)psx_addr(0x8004C0F4, 8));
}

uint32 sub_80019A80(void)
{
    FUNCTION_MARKER(0x80019A80, "GTOS.EXE");
    w_u8(0x800762E1, 0);
    sub_8002BA84(0);
    return (uint32)printf((const char *)psx_addr(0x8004C0FC, 9));
}
