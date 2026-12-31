#include "batch.h"

uint32 sub_8002B558(sint32 font, uint32 text)
{
    uint32 height;
    FUNCTION_MARKER(0x8002B558, "GTOS.EXE");
    switch (font)
    {
        case 0:
            height = 6;
            break;
        case 1:
            height = 8;
            break;
        case 2:
            height = 12;
            break;
        case 3:
            height = 24;
            break;
        default:
            return 0;
    }
    return gtmain_string_length(text) * height;
}

uint32 sub_8002E778(uint32 font, uint32 ordering)
{
    uint32 status, command, primitive, next;
    FUNCTION_MARKER(0x8002E778, "GTOS.EXE");
    status = gtend_gpu_queue_read_word(0x1F801814);
    command = r_u16(font + 10) | (status & 0x600) | 0xE1000000;
    primitive = r_u32(0x8007A024);
    w_u32(primitive, 0x01000000);
    w_u32(primitive + 4, command);
    next = r_masked_u32(ordering, 7);
    w_masked_u32(ordering, primitive, 7);
    w_masked_u32(primitive, next, 7);
    w_u32(0x8007A024, primitive + 8);
    return primitive;
}

uint32 sub_8002FD80(uint32 font, uint32 ordering, uint32 x, uint32 y, uint32 text)
{
    uint32 result, link, primitive, metrics, pairs, color, clut, character;
    FUNCTION_MARKER(0x8002FD80, "GTOS.EXE");
    result = sub_8002E778(font, ordering);
    primitive = r_u32(0x8007A024);
    metrics = r_u32(font);
    pairs = r_u32(font + 4);
    color = r_u32(font + 12);
    character = r_s8(text);
    clut = r_u16(font + 24);
    link = result;
    while (character)
    {
        uint32 code = character & 255;
        uint32 glyph = metrics + code * 8;
        uint32 shape = r_u32(glyph);
        uint32 detail = r_u32(glyph + 4);
        uint32 height = shape >> 24;
        uint32 table, packed;
        if (height)
        {
            uint32 next;
            w_u16(primitive + 10, y + ((detail >> 8) & 255) - 4);
            w_u16(primitive + 16, (shape >> 16) & 255);
            w_u32(primitive, 0x04000000);
            w_u32(primitive + 4, color);
            w_u16(primitive + 8, x);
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
        result = ((detail >> 16) & 255) - ((packed >> ((character & 7) * 4)) & 15);
        x += 1 + result;
    }
    w_u32(0x8007A024, primitive);
    return result;
}

uint32 sub_8002B6E0(uint32 ordering, uint32 x, uint32 y, uint32 text)
{
    FUNCTION_MARKER(0x8002B6E0, "GTOS.EXE");
    return sub_8002FD80(0x80079FF0, ordering, x, y, text);
}
