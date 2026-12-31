#include "batch.h"

uint32 sub_80030FA8(uint32 context)
{
    uint32 stack_address, return_address;
    FUNCTION_MARKER(0x80030FA8, "GTMENU.EXE");
    stack_address = r_u32(context + 20);
    return_address = r_u32(context + 24);
    w_u32(0x800566AC, stack_address);
    w_u32(0x800566B0, return_address);
    gtend_memory_copy(0x800566B4, context + 28, 4);
    return sub_8001004C(0);
}
