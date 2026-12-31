#include "batch.h"

sint32 sub_80017C5C(void)
{
    uint8 remaining;
    FUNCTION_MARKER(0x80017C5C, "GTOS.EXE");
    if (r_s8(0x800762A5u) == 0) {
        sub_80013C00(r_u32(0x800762A0u));
        return 3;
    }
    remaining = (uint8)(r_u8(0x800762A4u) - 1u);
    w_u8(0x800762A4u, remaining);
    return (sint8)remaining <= 0 ? 7 : 0;
}

sint32 sub_800229B8(void)
{
    uint16 remaining;
    FUNCTION_MARKER(0x800229B8, "GTOS.EXE");
    remaining = (uint16)(r_u16(0x8007632Cu) - 1u);
    w_u16(0x8007632Cu, remaining);
    return (sint16)remaining <= 0 ? 7 : 0;
}

sint32 sub_800229EC(void)
{
    FUNCTION_MARKER(0x800229EC, "GTOS.EXE");
    w_u8(0x800792B8u, 1u);
    w_u16(0x8007632Cu, 24u);
    return 0;
}
