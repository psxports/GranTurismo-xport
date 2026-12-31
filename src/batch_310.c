#include "batch.h"

uint32 sub_80011B50(uint32 block, sint32 xy, sint32 wh)
{
    FUNCTION_MARKER(0x80011B50, "SCUS_941.94");
    return gt_tim_block_upload(block, xy, wh);
}
