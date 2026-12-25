#include "batch.h"

uint32 sub_8001057C(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 language, archive, result;
    FUNCTION_MARKER(0x8001057C, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(0x830, 0x8001057C);
    language = r_u8(0x8009B85D);
    archive = sub_80030FF8(0x8004F898, frame.address + 0x818,
        frame.address + 0x18, 2048);
    result = sub_80031134(0x8004F898, archive,
        r_u32(frame.address + 0x818), language + 12, 0x800A6C00, 0);
    gtmenu_local_stack_pop(frame);
    return result;
}

