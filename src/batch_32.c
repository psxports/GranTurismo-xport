#include "batch.h"

uint32 sub_8002BD5C(uint32 state)
{
    FUNCTION_MARKER(0x8002BD5C, "GTOS.EXE");
    sub_8007BD58(state, 0, 48);
    w_u32(state + 36, 0x00808080);
    w_u32(state + 40, 15);
    return 15;
}

uint32 sub_8001F028(uint32 font, uint32 ordering, sint32 x, sint32 y, uint32 text, uint32 spacing)
{
    uint32 result, link, primitive, metrics, pairs, color, clut, character;
    uint32 x_word = (uint32)x;
    uint32 y_word = (uint32)y - 4;
    FUNCTION_MARKER(0x8001F028, "GTOS.EXE");
    result = sub_8002E778(font, ordering);
    primitive = r_u32(0x8007A024);
    metrics = r_u32(font);
    pairs = r_u32(font + 4);
    color = r_u32(font + 12);
    character = r_s8(text);
    clut = r_u16(font + 24);
    link = result;
    while (character) {
        uint32 code = character & 255;
        uint32 glyph = metrics + code * 8;
        uint32 shape = r_u32(glyph);
        uint32 detail = r_u32(glyph + 4);
        uint32 height = shape >> 24;
        uint32 table, packed;
        if (height) {
            uint32 next;
            w_u32(primitive, 0x04000000);
            w_u16(primitive + 10, y_word + ((detail >> 8) & 255));
            w_u16(primitive + 16, (shape >> 16) & 255);
            w_u32(primitive + 4, color);
            w_u16(primitive + 8, x_word);
            w_u16(primitive + 18, height);
            w_u16(primitive + 12, shape);
            w_u16(primitive + 14, clut);
            next = r_masked_u32(link, 7);
            w_masked_u32(link, primitive, 7);
            w_masked_u32(primitive, next, 7);
            primitive += 20;
        }
        ++text;
        character = r_s8(text);
        table = r_u32(pairs + code * 4);
        packed = r_u32(table + ((character >> 1) & 0x7C));
        result = ((detail >> 16) & 255) - ((packed >> ((character & 7) * 4)) & 15) + spacing;
        x_word += result;
    }
    w_u32(0x8007A024, primitive);
    return result;
}
