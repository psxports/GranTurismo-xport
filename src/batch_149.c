#include "batch.h"

uint32 sub_80010314(void)
{
    uint32 path = 0x8004F85C;
    uint32 executable;
    FUNCTION_MARKER(0x80010314, "GTMENU.EXE");
    if (!(r_u32(0x80056C58) & 1)) {
        if (r_u32(0x80056C58) & 2) path = 0x8004F868;
    }
    sub_8004520C();
    executable = sub_80030AEC(path, 0, 0, 0);
    sub_80030B80(0x8009B820);
    sub_800102CC();
    return sub_80030CD0(executable);
}
