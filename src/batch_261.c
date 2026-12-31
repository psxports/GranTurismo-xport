#include "batch.h"
#include "game_format.h"

sint32 sub_8001DAF8(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign)
{
    FUNCTION_MARKER(0x8001DAF8, "GTEND.EXE");
    return gt_format_octal(emit, flags, width, precision, low, high, sign);
}

sint32 sub_8001DBB8(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, uint32 letter)
{
    FUNCTION_MARKER(0x8001DBB8, "GTEND.EXE");
    return gt_format_hex(emit, flags, width, precision, low, high, letter, 0x80025020, 0x80025034);
}

sint32 sub_80046538(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign)
{
    FUNCTION_MARKER(0x80046538, "GTMENU.EXE");
    return gt_format_octal(emit, flags, width, precision, low, high, sign);
}

sint32 sub_800465F8(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, uint32 letter)
{
    FUNCTION_MARKER(0x800465F8, "GTMENU.EXE");
    return gt_format_hex(emit, flags, width, precision, low, high, letter, 0x80055E64, 0x80055E78);
}

sint32 sub_800416B8(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign)
{
    FUNCTION_MARKER(0x800416B8, "GTOS.EXE");
    return gt_format_octal(emit, flags, width, precision, low, high, sign);
}

sint32 sub_80041778(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, uint32 letter)
{
    FUNCTION_MARKER(0x80041778, "GTOS.EXE");
    return gt_format_hex(emit, flags, width, precision, low, high, letter, 0x8004D0DC, 0x8004D0F0);
}

