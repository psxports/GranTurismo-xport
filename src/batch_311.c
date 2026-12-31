#include "batch.h"

uint32 sub_80010FC8(uint32 image, sint32 first_xy, sint32 first_wh,
    sint32 second_xy, sint32 second_wh, uint32 reverse_order)
{
    FUNCTION_MARKER(0x80010FC8, "SCUS_941.94");
    return gt_tim_upload(image, first_xy, first_wh, second_xy, second_wh,
        reverse_order, sub_80011B50);
}
