#include "batch.h"
#include <ctype.h>
#include <string.h>

sint32 gtmenu_ascii_lower(sint32 character)
{
    return tolower((uint8)character);
}

uint32 gtmenu_string_find(uint32 text, uint32 needle)
{
    const char *source;
    const char *pattern;
    const char *match;

    source = psx_addr(text, gtmain_string_length(text) + 1);
    pattern = psx_addr(needle, gtmain_string_length(needle) + 1);
    match = strstr(source, pattern);
    return match ? text + (uint32)(match - source) : 0;
}
