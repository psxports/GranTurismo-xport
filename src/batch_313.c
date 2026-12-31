#include "batch.h"

uint32 sub_80010F6C(uint32 destination, uint32 resource)
{
    FUNCTION_MARKER(0x80010F6C, "SCUS_941.94");
    return gt_texture_decode_with(destination, resource, sub_8001631C);
}
