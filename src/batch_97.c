#include "batch.h"

sint32 sub_80028C8C(uint32 request, uint32 controls)
{
    sint32 result = -1, columns = 16, row, cursor, length, glyph, count;
    uint32 buttons, repeat, text, value, limit, width, glyph_width, total, address;
    FUNCTION_MARKER(0x80028C8C, "GTOS.EXE");
    buttons = r_u16(controls + 4);
    repeat = r_u16(controls + 8);
    buttons |= repeat;
    if (r_u16(request + 8)) {
        cursor = r_s8(request);
        length = r_s8(request + 1);
        value = sub_80013FCC(buttons, cursor, length + 1, 0x400, 0x800, 0, 0);
        w_u8(request, value);
    }
    row = r_s8(request + 13);
    if (row == 5)
        columns = 15;
    if (row != 6) {
        cursor = r_s8(request + 12);
        value = sub_80013FCC(buttons, cursor, columns, 0x80, 0x20, 0, 1);
        w_u8(request + 12, value);
    }
    row = r_s8(request + 13);
    value = sub_80013FCC(buttons, row, 7, 0x10, 0x40, 0, 1);
    w_u8(request + 13, value);
    if (r_u16(request + 12) == 0x050F)
        w_u8(request + 12, 14);
    buttons = r_u16(controls + 4);
    length = r_s8(request + 1);
    cursor = r_s8(request);
    text = r_u32(request + 4);
    if (buttons & 8)
        return 0;
    if (buttons & 0x6000) {
        count = r_s8(request + 12);
        row = r_s8(request + 13);
        glyph = gtmain_menu_glyph_index(count, row);
        if (glyph < 0) {
            result = 0;
        } else {
            if (length >= (sint32)r_u16(request + 10))
                goto reject;
            w_u8(0x8004F698, glyph);
            width = sub_8002B5D0(2, text);
            glyph_width = sub_8002B5D0(2, 0x8004F698);
            total = width + glyph_width;
            limit = r_u16(request + 8);
            if (limit && (sint32)total >= (sint32)limit)
                goto reject;
            count = length + 1;
            address = text + (uint32)count;
            while (cursor < count) {
                value = r_u8(address - 1);
                --count;
                w_u8(address, value);
                --address;
            }
            w_u8(text + (uint32)cursor, glyph);
            value = r_u8(request);
            limit = r_u8(request + 1);
            w_u8(request, value + 1);
            w_u8(request + 1, limit + 1);
            sub_8001409C(5);
            if (!r_u16(request + 8)) {
                count = r_s8(request + 1);
                limit = r_u16(request + 10);
                if (count >= (sint32)limit) {
                    w_u8(request + 12, 7);
                    w_u8(request + 13, 6);
                }
            }
        }
    }
    if ((buttons & 0x1000) && r_u16(request + 8))
        result = -2;
    value = r_u16(controls + 4);
    repeat = r_u16(controls + 8);
    if ((value | repeat) & 0x8000) {
        if (!cursor)
            goto reject;
        count = cursor;
        address = text + (uint32)cursor;
        if (length >= cursor) {
            do {
                value = r_u8(address);
                ++count;
                w_u8(address - 1, value);
                ++address;
            } while (length >= count);
        }
        value = r_u8(request);
        limit = r_u8(request + 1);
        w_u8(request, value - 1);
        w_u8(request + 1, limit - 1);
        sub_8001409C(3);
    }
    return result;
reject:
    sub_8001409C(6);
    return result;
}
