#include "batch.h"

uint32 sub_800163F4(uint32 address)
{
    FUNCTION_MARKER(0x800163F4, "GTEND.EXE");
    w_u32(0x800410B0, address >> 3);
    return address;
}

uint32 sub_8001640C(uint32 mode)
{
    uint32 selected = mode < 2 ? mode : 0;
    FUNCTION_MARKER(0x8001640C, "GTEND.EXE");
    w_u32(0x80041108, mode);
    w_u32(0x800410B4, selected);
    return selected;
}

uint32 sub_8001E874(uint32 name, uint32 length)
{
    uint32 entry;
    FUNCTION_MARKER(0x8001E874, "GTEND.EXE");
    entry = r_u32(0x80059884);
    if (!r_s8(entry)) return 0;
    for (;;) {
        if (r_s8(entry + length) == '=') {
            if (!gtmain_memory_compare(entry, name, length)) return entry;
        }
        entry += gtmain_string_length(entry) + 1;
        if (!r_s8(entry)) return 0;
    }
}

/* suffix distinguishes the existing GTMAIN address symbol */
uint32 sub_8001E600_gtend(uint32 name)
{
    uint32 length, entry;
    FUNCTION_MARKER(0x8001E600, "GTEND.EXE");
    length = gtmain_string_length(name);
    entry = sub_8001E874(name, length);
    return entry ? entry + length + 1 : 0;
}

uint32 sub_8001E914(uint32 destination, sint32 capacity)
{
    FUNCTION_MARKER(0x8001E914, "GTEND.EXE");
    if (!capacity) {
        w_u32(0x80040A48, 22);
        return 0;
    }
    if ((sint32)gtmain_string_length(0x80040AE8) >= capacity) {
        w_u32(0x80040A48, 34);
        return 0;
    }
    w_u32(0x80040A48, 0);
    if (!destination) {
        destination = gtend_8001d3c8(capacity);
        if (!destination) {
            w_u32(0x80040A48, 12);
            return 0;
        }
    }
    return gtmain_string_copy(destination, 0x80040AE8);
}

uint32 sub_8001E854(uint32 destination)
{
    FUNCTION_MARKER(0x8001E854, "GTEND.EXE");
    return sub_8001E914(destination, 124);
}
