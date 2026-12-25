#include "batch.h"

uint32 sub_80028364(uint32 table, sint32 count, uint32 context)
{
    uint32 car, mask = 0, bit, category, variant;
    sint32 index, limit;
    FUNCTION_MARKER(0x80028364, "GTOS.EXE");
    car = r_u16(context) & 0xFFF;
    if (count <= 0)
        return mask;
    bit = 1u << ((uint32)count & 31);
    for (index = 0; index < count; ++index, ++table) {
        category = r_u8(table);
        sub_8002F0E0(r_u32(0x80079EE8), category);
        limit = gtmain_menu_default_callback();
        variant = 1;
        if (limit > 0) {
            for (;;) {
                if (sub_8002F00C(car, category, variant, 0x8008CF7C)) {
                    mask |= bit;
                    break;
                }
                ++variant;
                if (limit < (sint32)variant)
                    break;
            }
        }
        mask = (sint32)mask >> 1;
    }
    return mask;
}

uint32 sub_8002835C(uint32 table, sint32 count)
{
    FUNCTION_MARKER(0x8002835C, "GTOS.EXE");
    return sub_80028364(table, count, r_u32(0x80079EE4));
}

uint32 sub_8002845C(void)
{
    uint32 result;
    FUNCTION_MARKER(0x8002845C, "GTOS.EXE");
    result = sub_8002835C(0x8004F630, 6);
    w_u8(0x80079EEC, result);
    result = sub_8002835C(0x8004F638, 3);
    w_u8(0x80079EED, result);
    result = sub_8002835C(0x8004F63C, 4);
    w_u8(0x80079EEE, result);
    result = sub_8002835C(0x8004F640, 2);
    w_u8(0x80079EEF, result);
    return result;
}
