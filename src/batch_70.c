#include "batch.h"

uint32 sub_8001E1FC(uint32 destination, sint32 value, uint32 suffix, sint32 thousands)
{
    uint32 cursor, leading;
    sint32 digit;
    FUNCTION_MARKER(0x8001E1FC, "GTOS.EXE");
    cursor = destination;
    leading = 0;
    if (thousands > 0) {
        w_u8(cursor++, (uint32)thousands + 48);
        value = (sint32)((uint32)value - (uint32)thousands * 1000);
        leading = 1;
    }
    digit = value / 100;
    if (digit >= 1 || leading) {
        w_u8(cursor++, (uint32)digit + 48);
        value = (sint32)((uint32)value - (uint32)digit * 100);
        leading = 1;
    }
    digit = value / 10;
    if (digit >= 1 || leading) {
        w_u8(cursor++, (uint32)digit + 48);
        value = (sint32)((uint32)value - (uint32)digit * 10);
    }
    w_u8(cursor, (uint32)value + 48);
    return gtmain_string_copy(cursor + 1, suffix);
}

uint32 sub_8001E32C(uint32 ordering, sint32 x, sint32 y, uint32 text)
{
    uint32 offsets, end, result;
    sint32 character, draw_x, advance;
    FUNCTION_MARKER(0x8001E32C, "GTOS.EXE");
    offsets = 0x8004E7F8;
    if (gtmain_menu_wave_select(text)) offsets = 0x8004E804;
    end = offsets + 9;
    do {
        character = r_u8(text);
        w_u8(0x8004C210, character);
        character = (sint8)character;
        ++text;
        result = (uint32)character;
        if (!character) break;
        draw_x = character == '1' ? (sint32)((uint32)x + 2) : x;
        sub_8002B6E0(ordering, draw_x, y, 0x8004C210);
        advance = r_s8(offsets++);
        x = (sint32)((uint32)x + (uint32)advance);
        result = (sint32)offsets < (sint32)end;
    } while (result);
    return result;
}

uint32 sub_8001E410(uint32 ordering, sint32 x, sint32 y, uint32 text)
{
    uint32 horizontal, vertical, end, result;
    sint32 offset;
    FUNCTION_MARKER(0x8001E410, "GTOS.EXE");
    horizontal = 0x8004E810;
    vertical = 0x8004E81C;
    end = horizontal + 9;
    if (gtmain_menu_wave_select(text)) {
        horizontal = 0x8004E828;
        vertical = 0x8004E834;
        end = horizontal + 9;
    }
    do {
        result = r_u8(text++);
        w_u8(0x8004C210, result);
        if (!result) break;
        offset = r_s8(vertical++);
        sub_8002B6E0(ordering, x, (uint32)y + (uint32)offset, 0x8004C210);
        offset = r_s8(horizontal++);
        x = (sint32)((uint32)x + (uint32)offset);
        result = (sint32)horizontal < (sint32)end;
    } while (result);
    return result;
}
