#include "batch.h"

uint32 sub_8002B460(sint32 font)
{
    uint32 palette, metrics, pairs, height;
    FUNCTION_MARKER(0x8002B460, "GTOS.EXE");
    palette = r_u16(0x80079FF8);
    switch (font) {
    case 0: metrics = 0x800532CC; pairs = 0x8005534C; height = 6; break;
    case 1: metrics = 0x8005574C; pairs = 0x8005B24C; height = 8; palette += 64; break;
    case 2: metrics = 0x8005B64C; pairs = 0x80060B4C; height = 12; palette += 128; break;
    case 3: metrics = 0x80060F4C; pairs = 0x80066DCC; height = 24; palette += 192; break;
    default: return font < 2 ? 1 : 3;
    }
    w_u16(0x8007A00A, font);
    w_u32(0x80079FF0, metrics);
    w_u32(0x80079FF4, pairs);
    w_u16(0x8007A00E, height);
    w_u16(0x8007A008, palette);
    return height;
}

void sub_8002B530(uint32 flags)
{
    FUNCTION_MARKER(0x8002B530, "GTOS.EXE");
    w_u8(0x80079FFF, flags | 0x64);
}

uint32 sub_8002B544(uint32 color)
{
    FUNCTION_MARKER(0x8002B544, "GTOS.EXE");
    w_u16(0x80079FFC, color);
    w_u8(0x80079FFE, color >> 16);
    return 0x80079FFE;
}

uint32 sub_8002B5D0(sint32 font, uint32 text)
{
    uint32 metrics, pairs, character, width = 0;
    FUNCTION_MARKER(0x8002B5D0, "GTOS.EXE");
    switch (font) {
    case 0: metrics = 0x800532CC; pairs = 0x8005534C; break;
    case 1: metrics = 0x8005574C; pairs = 0x8005B24C; break;
    case 2: metrics = 0x8005B64C; pairs = 0x80060B4C; break;
    case 3: metrics = 0x80060F4C; pairs = 0x80066DCC; break;
    default: return 0;
    }
    character = r_s8(text);
    while (character) {
        uint32 glyph, next, pair_table, packed, advance;
        ++text;
        character &= 255;
        glyph = metrics + character * 8;
        next = r_s8(text);
        pair_table = r_u32(pairs + character * 4);
        packed = r_u32(pair_table + ((next >> 1) & 0x7C));
        advance = r_u8(glyph + 6);
        width += 1 + advance - ((packed >> ((next & 7) * 4)) & 15);
        character = next;
    }
    return width;
}

uint32 sub_8001F1B4(sint32 font, uint32 text, uint32 spacing)
{
    uint32 count = 0, cursor = text, width;
    FUNCTION_MARKER(0x8001F1B4, "GTOS.EXE");
    if (r_s8(cursor)) {
        do {
            ++cursor;
            ++count;
        } while (r_s8(cursor));
    }
    width = sub_8002B5D0(font, text);
    return width + count * (spacing - 1);
}

uint32 sub_800148A0(uint32 text)
{
    FUNCTION_MARKER(0x800148A0, "GTOS.EXE");
    return sub_8001F1B4(2, text, 0);
}

uint32 sub_80014AF4(sint32 intensity)
{
    uint32 color;
    FUNCTION_MARKER(0x80014AF4, "GTOS.EXE");
    sub_8002B460(2);
    sub_8002B530(2);
    color = gtmain_menu_gray(intensity >> 1);
    return sub_8002B544(color);
}
