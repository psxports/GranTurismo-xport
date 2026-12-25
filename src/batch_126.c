#include "batch.h"

static void gtmenu_glyph_row_expand(uint32 pixels, uint16 bits, uint32 foreground, uint32 background)
{
    uint32 first, second, mask;
    first = r_u16(0x80073E00 + (bits & 15) * 2);
    second = r_u16(0x80073E00 + ((bits >> 4) & 15) * 2);
    mask = (first << 16) | second;
    w_u32(pixels, (mask & foreground) | (~mask & background));
    first = r_u16(0x80073E00 + ((bits >> 8) & 15) * 2);
    second = r_u16(0x80073E00 + (bits >> 12) * 2);
    mask = (first << 16) | second;
    w_u32(pixels + 4, (mask & foreground) | (~mask & background));
}

void sub_80035594(uint32 pixels, const uint8 *bitmap, uint32 colors, sint32 pitch)
{
    uint32 foreground, background, stride, half, negative, bits, pair;
    FUNCTION_MARKER(0x80035594, "GTMENU.EXE");
    foreground = colors & 15;
    foreground |= foreground << 4;
    foreground |= foreground << 8;
    foreground |= foreground << 16;
    background = colors & 0xF0000;
    background |= background << 4;
    background |= background << 8;
    background |= background >> 16;
    half = ((uintptr)bitmap & 2) != 0;
    negative = pitch < 0;
    stride = negative ? 0 - (uint32)pitch : (uint32)pitch;
    stride <<= 2;
    if (negative) {
        w_u32(pixels, background);
        w_u32(pixels + 4, background);
        pixels += stride;
    }
    if (half) {
        bits = bitmap[0] | ((uint32)bitmap[1] << 8);
        bitmap += 2;
        gtmenu_glyph_row_expand(pixels, bits, foreground, background);
        pixels += stride;
    }
    for (pair = 0; pair < 7; ++pair) {
        bits = bitmap[0] | ((uint32)bitmap[1] << 8) |
               ((uint32)bitmap[2] << 16) | ((uint32)bitmap[3] << 24);
        bitmap += 4;
        gtmenu_glyph_row_expand(pixels, bits, foreground, background);
        pixels += stride;
        gtmenu_glyph_row_expand(pixels, bits >> 16, foreground, background);
        pixels += stride;
    }
    if (!half) {
        bits = bitmap[0] | ((uint32)bitmap[1] << 8);
        gtmenu_glyph_row_expand(pixels, bits, foreground, background);
        pixels += stride;
    }
    if (!negative) {
        w_u32(pixels, background);
        w_u32(pixels + 4, background);
    }
}
