#include "batch.h"

sint32 sub_80045698(uint32 destination, uint32 format, const uint32 *arguments, uint32 argument_count)
{
    GTMainFormatArguments input = { arguments, 0u, argument_count, 0u };

    FUNCTION_MARKER(0x80045698, "GTMENU.EXE");
    if (!arguments && argument_count)
    {
        gt_draft_failure("Native formatter argument array", 0x80045698u);
    }
    return sub_80045E38(destination, format, &input);
}

sint32 sub_80045E14(sint8 character)
{
    uint32 cursor;

    FUNCTION_MARKER(0x80045E14, "GTMENU.EXE");
    cursor = r_u32(0x8009B650u);
    w_u32(0x8009B650u, cursor + 1u);
    w_u8(cursor, (uint8)character);
    return 0;
}

sint32 sub_80045E38(uint32 destination, uint32 format, GTMainFormatArguments *arguments)
{
    sint32 result;

    FUNCTION_MARKER(0x80045E38, "GTMENU.EXE");
    w_u32(0x8009B650u, destination);
    result = gt_format_engine(sub_80045E14, format, arguments,
        0x8007B63Cu, 0x80055E64u, 0x80055E78u, 0u);
    w_u8(destination + (uint32)result, 0u);
    return result;
}
