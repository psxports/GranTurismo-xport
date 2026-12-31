#include "batch.h"
#include "game_format.h"

sint32 sub_8001D5E4(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 source)
{
    FUNCTION_MARKER(0x8001D5E4, "GTEND.EXE");
    return gt_format_string(emit, flags, width, precision, source);
}

sint32 sub_80046024(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 source)
{
    FUNCTION_MARKER(0x80046024, "GTMENU.EXE");
    return gt_format_string(emit, flags, width, precision, source);
}

sint32 sub_800411A4(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 source)
{
    FUNCTION_MARKER(0x800411A4, "GTOS.EXE");
    return gt_format_string(emit, flags, width, precision, source);
}
