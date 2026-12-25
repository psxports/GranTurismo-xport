#include "batch.h"

uint32 sub_800287E8(uint32 group)
{
    uint32 index = group << 2, count, nodes, choices, categories, mask_address;
    uint32 row, category, offset, context, destination, table, item, text, flags;
    sint32 variant;
    FUNCTION_MARKER(0x800287E8, "GTOS.EXE");
    count = r_u8(0x8004F694 + group);
    nodes = r_u32(0x8004F664 + index);
    choices = r_u32(0x8004F674 + index);
    categories = r_u32(0x8004F684 + index);
    if (!count)
        return index;
    mask_address = 0x80079EEC + group;
    for (row = 0; row < count; ++row) {
        category = r_u8(categories);
        offset = r_u8(0x80052645 + category);
        context = r_u32(0x80079EE4);
        destination = r_u32(nodes + 4);
        item = r_u16(context + offset);
        table = r_u32(choices);
        if (!item) {
            w_u32(destination + 4, 0x8004C7E4);
            flags = r_u8(mask_address);
            if ((flags >> (row & 31)) & 1) {
                text = r_u32(table + 4);
                w_u32(destination + 4, text);
            }
        } else {
            variant = sub_8002F06C(category, item, 0x8008CF7C);
            text = r_u32(table + (((uint32)variant + 1) << 3) + 4);
            w_u32(destination + 4, text);
        }
        ++categories;
        choices += 4;
        nodes += 8;
    }
    return 0;
}

uint32 sub_80028938(void)
{
    uint32 group;
    FUNCTION_MARKER(0x80028938, "GTOS.EXE");
    for (group = 0; group < 4; ++group)
        sub_800287E8(group);
    return 0;
}
