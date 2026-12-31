#include "batch.h"

/* adapt the formatter callback to the original unsigned glyph byte */
static sint32 gtos_formatted_glyph(sint8 character)
{
    return sub_8002B24C((uint8)character);
}

/* argument_address names the original guest word argument block */
sint32 sub_8002B39C(uint32 ordering, sint16 x, sint16 y,
    uint32 format, uint32 argument_address)
{
    FUNCTION_MARKER(0x8002B39C, "GTOS.EXE");
    sub_8002B364(ordering);
    sub_8002B334(x, y);
    return sub_800418A8(gtos_formatted_glyph, format, argument_address);
}
