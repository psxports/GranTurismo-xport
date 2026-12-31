#include <string.h>
#include "batch.h"

uint32 sub_800305DC(uint32 destination, const uint8 *rom_glyph, sint32 pitch)
{
    uint32 previous_left = 0, previous_right = 0, weight = 2, stride, row, result = 0;
    FUNCTION_MARKER(0x800305DC, "GTOS.EXE");
    if (!rom_glyph)
        gt_draft_failure("GTOS font ROM binding", 0x800305DC);
    stride = pitch < 0 ? 0 - (uint32)pitch : (uint32)pitch;
    stride <<= 2;
    for (row = 0; row < 16; ++row)
    {
        uint32 bits, first, second, third, fourth, left, right;
        /* the native SDK supplies fifteen rows; the final row is zero */
        uint16 glyph_bits = 0;
        if (row != 15)
        {
            memcpy(&glyph_bits, rom_glyph + row * 2, sizeof(glyph_bits));
        }
        bits = glyph_bits;
        first = r_u16(0x800671CC + ((bits & 15) << 1));
        second = r_u16(0x800671CC + ((bits >> 3) & 30));
        third = r_u16(0x800671CC + ((bits >> 7) & 30));
        fourth = r_u16(0x800671CC + ((bits >> 12) << 1));
        left = (first << 15) | second;
        result = third << 15;
        right = result | fourth;
        if (weight)
        {
            uint32 mixed[2], index;
            mixed[0] = previous_left * weight + left * (4 - weight);
            mixed[1] = previous_right * weight + right * (4 - weight);
            for (index = 0; index < 6; ++index)
            {
                uint32 shift = (index % 3) * 10;
                uint32 value = mixed[index / 3];
                uint32 low = (value >> shift) & 31;
                uint32 high = (value >> (shift + 1)) & 0x1F0;
                if (low == 16)
                    low = 15;
                if (high == 256)
                    high = 240;
                result = low | high;
                w_u8(destination + index, result);
            }
            destination += stride;
        }
        weight = (weight - 1) & 3;
        previous_left = left;
        previous_right = right;
    }
    return result;
}
