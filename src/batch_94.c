#include "batch.h"
#include <stdio.h>

sint32 sub_80028544(uint32 target, sint32 category, uint32 context)
{
    uint32 offset, item, bits, index, available, current, car;
    FUNCTION_MARKER(0x80028544, "GTOS.EXE");
    if (r_u8(context + 95) && category != 34)
        return 0;
    offset = r_u8(0x80052645 + (uint32)category);
    item = r_u16(target + offset);
    if (!item)
        return 0;
    bits = sub_8002F0E0(r_u32(0x80079EE8), category);
    index = item - 1;
    available = r_u8(bits + (index >> 3)) & (1u << (index & 7));
    printf((const char *)psx_addr(0x8004C750, 40), category, item);
    if (!available) {
        printf((const char *)psx_addr(0x8004C778, 10));
        return -2;
    }
    current = r_u32(0x80079EE4);
    car = r_u16(current) & 0xFFF;
    if (!sub_8002F00C(car, category, item, 0x8008CF7C)) {
        printf((const char *)psx_addr(0x8004C784, 22));
        return -3;
    }
    printf((const char *)psx_addr(0x8004C79C, 2));
    return 0;
}

sint32 sub_8002853C(uint32 target, sint32 category)
{
    FUNCTION_MARKER(0x8002853C, "GTOS.EXE");
    return sub_80028544(target, category, r_u32(0x80079EE4));
}

sint32 sub_8002865C(uint32 target)
{
    uint32 current, target_number, current_number, table;
    sint32 category, result, equal = 1;
    FUNCTION_MARKER(0x8002865C, "GTOS.EXE");
    printf((const char *)psx_addr(0x8004C7A0, 23));
    current = r_u32(0x80079EE4);
    target_number = r_u16(target);
    current_number = r_u16(current);
    printf((const char *)psx_addr(0x8004C7B8, 42),
        current_number & 0xFFF, target_number & 0xFFF);
    current = r_u32(0x80079EE4);
    current_number = r_u16(current);
    target_number = r_u16(target);
    if ((current_number & 0xFFF) != (target_number & 0xFFF))
        return -1;
    table = 0x8004F644;
    for (;;) {
        category = r_s16(table);
        if (category < 0)
            break;
        result = sub_8002853C(target, category);
        table += 2;
        if (result)
            return result;
    }
    current = r_u32(0x80079EE4);
    target_number = r_u16(target + 30);
    current_number = r_u16(current + 30);
    if (target_number != current_number)
        equal = 0;
    current = r_u32(0x80079EE4);
    target_number = r_u16(target + 34);
    current_number = r_u16(current + 34);
    if (target_number != current_number)
        equal = 0;
    current = r_u32(0x80079EE4);
    target_number = r_u16(target + 4);
    current_number = r_u16(current + 4);
    if (target_number != current_number)
        equal = 0;
    current = r_u32(0x80079EE4);
    target_number = r_u16(target + 12);
    current_number = r_u16(current + 12);
    if (target_number != current_number)
        equal = 0;
    current = r_u32(0x80079EE4);
    target_number = r_u16(target + 16);
    current_number = r_u16(current + 16);
    if (target_number != current_number)
        equal = 0;
    current = r_u32(0x80079EE4);
    target_number = r_u16(target + 24);
    current_number = r_u16(current + 24);
    if (target_number != current_number)
        equal = 0;
    return equal ? 0 : -2;
}
