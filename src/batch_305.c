#include "batch.h"

/* reuse path processing with the actual GTOS seed and error slot */
uint32 sub_80041E7C(uint32 destination, uint32 source)
{
    FUNCTION_MARKER(0x80041E7C, "GTOS.EXE");
    return gt_path_resolve_with(destination, source, 0x80073AC0,
        sub_800423B0);
}
