#include "batch.h"

uint32 gtend_80011f40(uint32 image)
{
    uint32 stack_base;
    FUNCTION_MARKER(0x80011F40, "GTEND.EXE");
    EnterCriticalSectionPSX();
    FlushCache();
    stack_base = r_u32(0x80025FF0);
    return sub_80011EBC(image, stack_base);
}
