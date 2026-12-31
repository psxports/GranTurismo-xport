#include "batch.h"

uint32 sub_800457CC(uint32 destination, uint32 source)
{
    uint32 length;

    FUNCTION_MARKER(0x800457CC, "GTMENU.EXE");
    length = gtmain_string_length(destination);
    (void)gtmain_string_copy(destination + length, source);
    return destination;
}

uint32 sub_8004588C(uint32 name)
{
    uint32 length;
    uint32 entry;

    FUNCTION_MARKER(0x8004588C, "GTMENU.EXE");
    length = gtmain_string_length(name);
    entry = sub_80045E7C(name, length);
    return entry ? entry + length + 1u : 0u;
}

uint32 sub_800458D4(uint32 destination, uint32 source, uint32 capacity)
{
    uint32 size;

    FUNCTION_MARKER(0x800458D4, "GTMENU.EXE");
    size = gtmain_string_length(source) + 1u;
    if (capacity < size)
    {
        size = capacity;
    }
    return gtend_memory_copy(destination, source, size);
}

uint32 sub_80045BE4(uint32 name, sint32 index, uint32 destination)
{
    uint32 source;
    sint32 field = 0;

    FUNCTION_MARKER(0x80045BE4, "GTMENU.EXE");
    source = sub_8004588C(name);
    while (field < index)
    {
        if (!r_s8(source))
        {
            return 0u;
        }
        source = gtmain_string_skip_field(source, 44);
        ++field;
    }
    if (!r_s8(source))
    {
        return 0u;
    }
    (void)gtmain_string_copy_field(source, destination, 44);
    return destination;
}

uint32 sub_80045E7C(uint32 name, uint32 length)
{
    uint32 entry;

    FUNCTION_MARKER(0x80045E7C, "GTMENU.EXE");
    entry = r_u32(0x800A8894u);
    while (r_s8(entry))
    {
        if (r_s8(entry + length) == 61 && !gtmain_memory_compare(entry, name, length))
        {
            return entry;
        }
        entry += gtmain_string_length(entry) + 1u;
    }
    return 0u;
}
