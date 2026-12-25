#include "batch.h"

uint32 sub_80017590(uint32 name)
{
    sint32 index;
    uint32 archive, sector;
    FUNCTION_MARKER(0x80017590, "GTMENU.EXE");
    index = gtmenu_resource_names_find(0x80080C08, name);
    archive = r_u32(0x80080C00);
    sector = r_u32(0x80080C04);
    return sub_80031134(0x80053838, archive, sector, index, 0, 0);
}

uint32 sub_80017668(uint32 name)
{
    sint32 index;
    uint32 archive, entry;
    FUNCTION_MARKER(0x80017668, "GTMENU.EXE");
    index = gtmenu_resource_names_find(0x80081EE0, name);
    archive = r_u32(0x80081ED8);
    entry = archive + (uint32)index * 12;
    return archive + r_u32(entry + 16);
}
