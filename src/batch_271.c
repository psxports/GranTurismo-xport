#include "batch.h"
#include <stdio.h>

sint64 sub_800104A4(sint64 numerator, sint64 denominator, uint32 caller_link)
{
    FUNCTION_MARKER(0x800104A4u, "GTMENU.EXE");
    uint64 first = (uint64)numerator, second = (uint64)denominator, quotient;
    uint32 negative = 0u;
    if (!second) {
        printf("Division by Zero, called by %08X\n", caller_link);
        return 0;
    }
    if (numerator < 0) { first = gtmain_negate64(first); negative ^= 1u; }
    if (denominator < 0) { second = gtmain_negate64(second); negative ^= 1u; }
    quotient = gtmain_unsigned_divide64(first, second, NULL);
    if (negative) quotient = gtmain_negate64(quotient);
    /* preserve the original wrapping result for INT64_MIN divided by minus one */
    return (sint64)quotient;
}
