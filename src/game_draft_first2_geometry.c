#include "game_first2_registry.h"
#include "psx_gte.h"

/* Original: GTMAIN.EXE:sub_80070C84. */ sint32 gtmain_light_pair_transform(uint32 coefficients, uint32 vector)
{
    uint32 first = r_u32(coefficients);
    uint32 second = r_u32(coefficients + 4u);
    gte_ctc2(first, 16u);
    gte_ctc2(second, 17u);
    gte_lwc2(4u, r_u32(vector));
    gte_lwc2(5u, r_u32(vector + 4u));
    xport_gte_execute(0x4D6012u);
    return (sint32)xport_gte_read_data(9u);
}
