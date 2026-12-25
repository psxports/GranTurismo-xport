#include "batch.h"

static void bs_image_consume_bits(uint32 *word, uint32 *cursor,
    sint32 *remaining, uint32 count)
{
    uint32 part;
    *remaining = (sint32)((uint32)*remaining - count);
    *word <<= count & 31;
    if (*remaining <= 0) {
        *remaining = (sint32)((uint32)*remaining + 16);
        part = r_u16(*cursor);
        *cursor += 2;
        *word |= part << ((16 - (uint32)*remaining) & 31);
    }
}

uint32 sub_80035158(uint32 input, uint32 output)
{
    uint32 cursor = input + 12, out = output + 4;
    uint32 high, quantizer, end, word;
    sint32 remaining = 16;
    FUNCTION_MARKER(0x80035158, "GTMENU.EXE");
    w_u16(output, r_u16(input));
    w_u16(output + 2, r_u16(input + 2));
    high = r_u16(input + 8);
    quantizer = (uint32)r_u16(input + 4) << 10;
    end = out + 4 * r_u16(input);
    word = (high << 16) | r_u16(input + 10);
    while ((word >> 22) != 511) {
        w_u16(out, quantizer | (word >> 22));
        out += 2;
        bs_image_consume_bits(&word, &cursor, &remaining, 10);
        for (;;) {
            uint32 value, count;
            xport_gte_write_data(30, word);
            if (word & 0x80000000) {
                if ((word >> 29) < 6) {
                    w_u16(out, 0xFE00);
                    out += 2;
                    bs_image_consume_bits(&word, &cursor, &remaining, 2);
                    break;
                }
                value = (word >> 29) == 6 ? 1 : 1023;
                count = 3;
            } else {
                uint32 zeros = xport_gte_read_data(31);
                uint32 table_group = zeros << 8;
                if (!(word >> 23)) {
                    bs_image_consume_bits(&word, &cursor, &remaining, 9);
                    zeros -= 9;
                } else if (zeros == 5) {
                    bs_image_consume_bits(&word, &cursor, &remaining, 6);
                    value = word >> 16;
                    count = 16;
                    goto emit;
                }
                value = r_u32(0x80074840 + table_group +
                    ((word >> ((23 - zeros) & 31)) & 252));
                count = value >> 26;
            }
        emit:
            w_u16(out, value);
            out += 2;
            bs_image_consume_bits(&word, &cursor, &remaining, count);
        }
    }
    while (out < end) {
        w_u16(out, 0xFE00);
        out += 2;
    }
    return 0;
}
