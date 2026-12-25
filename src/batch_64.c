#include "batch.h"

uint32 sub_8004228C(uint32 name, uint32 length)
{
    uint32 entry;
    FUNCTION_MARKER(0x8004228C, "GTOS.EXE");
    entry = r_u32(0x801B1704);
    if (!r_s8(entry)) return 0;
    for (;;) {
        if (r_s8(entry + length) == '=') {
            if (!gtmain_memory_compare(entry, name, length)) return entry;
        }
        entry += gtmain_string_length(entry) + 1;
        if (!r_s8(entry)) return 0;
    }
}

uint32 sub_80041010(uint32 name)
{
    uint32 length, entry;
    FUNCTION_MARKER(0x80041010, "GTOS.EXE");
    length = gtmain_string_length(name);
    entry = sub_8004228C(name, length);
    return entry ? entry + length + 1 : 0;
}
