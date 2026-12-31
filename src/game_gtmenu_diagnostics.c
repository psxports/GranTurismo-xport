#include "batch.h"
#include <stdio.h>

uint32 gtmenu_debug_message(uint32 text)
{
    return printf("%s", (const char *)psx_addr(text,
        gtmain_string_length(text) + 1));
}

uint32 gtmenu_debug_integer(uint32 format, sint32 value)
{
    return printf(psx_addr(format, gtmain_string_length(format) + 1), value);
}

uint32 gtmenu_debug_string(uint32 format, uint32 text)
{
    return printf(psx_addr(format, gtmain_string_length(format) + 1),
        (const char *)psx_addr(text, gtmain_string_length(text) + 1));
}
