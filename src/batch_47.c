#include "batch.h"

sint32 sub_800299F0(uint32 shift)
{
    sint32 volume;
    FUNCTION_MARKER(0x800299F0, "GTOS.EXE");
    volume = r_s16(0x8004F6A0u) >> (shift & 31u);
    w_u16(0x1F801DB0u, volume);
    w_u16(0x1F801DB2u, volume);
    return volume;
}

uint32 sub_8002B24C(uint8 character)
{
    uint32 position, table, shape, detail, height;
    sint32 cursor, advance;
    FUNCTION_MARKER(0x8002B24C, "GTOS.EXE");
    position = r_u32(0x8007A000u);
    table = r_u32(0x80079FF0u);
    cursor = r_s16(0x8007A00Cu);
    advance = r_s16(0x8007A00Eu);
    shape = r_u32(table + 8u * character);
    detail = r_u32(table + 8u * character + 4u);
    height = shape >> 24u;
    if (height) {
        sint32 x = (sint16)position + (sint32)(detail & 255u) + cursor;
        sint32 y = (sint32)position >> 16u;
        uint32 primitive, ordering, color, clut, next;
        y += (detail >> 8u) & 255u;
        y -= 4;
        primitive = r_u32(0x8007A024u);
        ordering = r_u32(0x8007A004u);
        color = r_u32(0x80079FFCu);
        clut = r_u16(0x8007A008u);
        w_u16(primitive + 10u, y);
        w_u32(primitive, 0x04000000u);
        w_u32(primitive + 4u, color);
        w_u16(primitive + 8u, x);
        w_u16(primitive + 16u, (shape >> 16u) & 255u);
        w_u16(primitive + 18u, height);
        w_u16(primitive + 12u, shape);
        w_u16(primitive + 14u, clut);
        next = r_masked_u32(ordering, 7u);
        w_masked_u32(ordering, primitive, 7u);
        w_masked_u32(primitive, next, 7u);
        w_u32(0x8007A004u, primitive);
        w_u32(0x8007A024u, primitive + 20u);
    }
    w_u16(0x8007A00Cu, cursor + advance);
    return 0u;
}

void sub_8002B334(sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x8002B334, "GTOS.EXE");
    w_u16(0x8007A000u, x);
    w_u16(0x8007A002u, y);
    w_u16(0x8007A00Cu, 0u);
}

uint32 sub_8002B364(uint32 ordering)
{
    uint32 primitive;
    FUNCTION_MARKER(0x8002B364, "GTOS.EXE");
    primitive = sub_8002E778(0x80079FF0u, ordering);
    w_u32(0x8007A004u, primitive);
    return primitive;
}

uint32 sub_8002B3F0(uint32 ordering, sint16 x, sint16 y, uint32 text)
{
    sint32 character;
    uint32 result;
    FUNCTION_MARKER(0x8002B3F0, "GTOS.EXE");
    result = sub_8002B364(ordering);
    sub_8002B334(x, y);
    character = r_s8(text);
    while (character) {
        ++text;
        result = sub_8002B24C((uint8)character);
        character = r_s8(text);
    }
    return result;
}

uint32 sub_8002BB30(uint32 resource, uint32 index, uint32 destination)
{
    uint32 record, offset, bytes, source;
    FUNCTION_MARKER(0x8002BB30, "GTOS.EXE");
    record = resource + 12u * index;
    offset = r_u32(record + 16u);
    bytes = r_u32(record + 24u);
    source = resource + offset;
    if ((sint32)bytes > 0)
        gtmain_lz_decode((uint8 *)psx_addr(destination, bytes), bytes,
            (const uint8 *)psx_addr(source, 1u), 1u, (sint32)bytes);
    return destination;
}

uint32 sub_8002BB70(uint32 index)
{
    uint32 table, entry;
    FUNCTION_MARKER(0x8002BB70, "GTOS.EXE");
    table = r_u32(0x801B16E8u);
    entry = gtend_packed_pairs_entry(table, index);
    return r_u8(entry);
}

uint32 sub_8002BC10(uint32 index)
{
    uint32 table;
    FUNCTION_MARKER(0x8002BC10, "GTOS.EXE");
    table = r_u32(0x801B16ECu);
    return gtend_packed_bytes_entry(table, index) + 1u;
}

sint32 sub_8002BC3C(uint32 resource, sint32 page)
{
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8002BC3C, "GTOS.EXE");
    rectangle.x = ((uint32)page & 15u) << 6u;
    rectangle.w = 64;
    rectangle.y = (uint32)(page >> 4u) << 8u;
    rectangle.h = 256;
    DrawSync(0);
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(resource + 96u, 32768u));
    return DrawSync(0);
}

sint32 sub_8002BCA0(uint32 resource, sint32 palette, uint32 index)
{
    PSX_RECT rectangle;
    uint32 pixels;
    FUNCTION_MARKER(0x8002BCA0, "GTOS.EXE");
    rectangle.x = ((uint32)palette & 63u) << 4u;
    rectangle.w = 64;
    rectangle.y = palette >> 6u;
    rectangle.h = 4;
    DrawSync(0);
    pixels = resource + (index << 9u) + 32864u;
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(pixels, 512u));
    return DrawSync(0);
}
