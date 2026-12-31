#include "batch.h"
#include "game_format.h"

sint32 sub_8001D9A8(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point)
{
    FUNCTION_MARKER(0x8001D9A8, "GTEND.EXE");
    return gt_format_decimal(emit, flags, width, precision, low, high, sign, decimal_point, 0x80040A4C);
}

sint32 sub_800463E8(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point)
{
    FUNCTION_MARKER(0x800463E8, "GTMENU.EXE");
    return gt_format_decimal(emit, flags, width, precision, low, high, sign, decimal_point, 0x8007B63C);
}

sint32 sub_80041568(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point)
{
    FUNCTION_MARKER(0x80041568, "GTOS.EXE");
    return gt_format_decimal(emit, flags, width, precision, low, high, sign, decimal_point, 0x80073AC4);
}
