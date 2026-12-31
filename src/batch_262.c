#include "batch.h"
#include "game_format.h"

sint32 sub_8001DCE8(sint32 (*emit)(sint8), uint32 format, uint32 argument_address)
{
    GTMainFormatArguments arguments = {NULL, argument_address, 0, 0};
    FUNCTION_MARKER(0x8001DCE8, "GTEND.EXE");
    return gt_format_engine(emit, format, &arguments, 0x80040A4C,
        0x80025020, 0x80025034, 1);
}

sint32 sub_80046728(sint32 (*emit)(sint8), uint32 format, uint32 argument_address)
{
    GTMainFormatArguments arguments = {NULL, argument_address, 0, 0};
    FUNCTION_MARKER(0x80046728, "GTMENU.EXE");
    return gt_format_engine(emit, format, &arguments, 0x8007B63C,
        0x80055E64, 0x80055E78, 1);
}

sint32 sub_800418A8(sint32 (*emit)(sint8), uint32 format, uint32 argument_address)
{
    GTMainFormatArguments arguments = {NULL, argument_address, 0, 0};
    FUNCTION_MARKER(0x800418A8, "GTOS.EXE");
    return gt_format_engine(emit, format, &arguments, 0x80073AC4,
        0x8004D0DC, 0x8004D0F0, 1);
}

