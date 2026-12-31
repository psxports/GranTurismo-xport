#include "batch.h"

uint64 sub_80044B1C(uint64 numerator, uint64 denominator, uint32 remainder_address)
{
    uint64 remainder;
    uint64 quotient;

    FUNCTION_MARKER(0x80044B1C, "GTMENU.EXE");
    quotient = gtmain_unsigned_divide64(numerator, denominator, remainder_address ? &remainder : NULL);
    if (remainder_address)
    {
        w_u32(remainder_address, (uint32)remainder);
        w_u32(remainder_address + 4u, (uint32)(remainder >> 32u));
    }
    return quotient;
}
