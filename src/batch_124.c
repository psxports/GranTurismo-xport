#include "batch.h"

uint32 sub_80023ABC(void)
{
    FUNCTION_MARKER(0x80023ABC, "GTMENU.EXE");
    return 0x80099248;
}

uint32 sub_800308F0(uint32 path, uint32 destination, uint32 requested_bytes)
{
    uint32 resource;
    FUNCTION_MARKER(0x800308F0, "GTMENU.EXE");
    resource = sub_80030AEC(path, destination, requested_bytes, 0);
    return gt_resource_sections_bind(resource);
}
