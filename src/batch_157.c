#include "batch.h"

sint32 sub_80031380(uint32 name)
{
    sint32 count, index;
    uint32 candidate;
    FUNCTION_MARKER(0x80031380, "GTMENU.EXE");
    count = gtmenu_car_count();
    for (index = 0; index < count; ++index) {
        candidate = gtmenu_car_name(index);
        if (!gtmain_string_compare(name, candidate)) return index;
    }
    return -1;
}

uint32 sub_80031590(uint32 destination)
{
    uint32 name, archive, index, offset;
    sint32 decoded_bytes;
    FUNCTION_MARKER(0x80031590, "GTMENU.EXE");
    name = sub_800368B0();
    decoded_bytes = sub_800368E0();
    archive = sub_80030AEC(name, destination, 0, decoded_bytes);
    if (!archive) return 0;
    for (index = 0; index < 39; ++index) {
        offset = r_u32(archive + index * 12 + 16);
        sub_80036914(archive + offset);
    }
    return archive;
}

uint32 sub_800368B0(void)
{
    FUNCTION_MARKER(0x800368B0, "GTMENU.EXE");
    return sub_80045BE4(0x8007544C, 0, 0x8009B36C);
}

sint32 sub_800368E0(void)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 value;
    sint32 result;
    FUNCTION_MARKER(0x800368E0, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(16, 0x800368E0);
    value = sub_80045BE4(0x8007544C, 1, frame.address);
    result = gtmain_string_decimal(value);
    gtmenu_local_stack_pop(frame);
    return result;
}

uint32 sub_80036914(uint32 section)
{
    uint32 count, stride, table;
    FUNCTION_MARKER(0x80036914, "GTMENU.EXE");
    count = r_u16(section + 14);
    stride = r_u32(section + 20);
    table = section + 24 + count * stride;
    w_u32(section + 16, table);
    return gtmenu_packed_text_index_initialize(table);
}
