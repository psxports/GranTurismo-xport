#include "game_temp.h"
#include "game_font_texture.h"
#include "batch.h"

uint32 sub_8002F2D8(uint32 first, uint32 second, uint32 count)
{
    FUNCTION_MARKER(0x8002F2D8, "GTOS.EXE");
    w_u32(0x8007A150, 0);
    w_u32(0x8007A154, first);
    w_u32(0x8007A158, second);
    w_u32(0x8007A15C, 0);
    w_u32(0x8007A160, count);
    return 0x8007A150;
}

uint32 sub_80038C24(uint32 index)
{
    uint32 table, count, node, offset, result;
    FUNCTION_MARKER(0x80038C24, "GTOS.EXE");
    offset = index * 4;
    table = r_u32(0x8007A154 + offset);
    count = r_u32(0x8007A160);
    if (count > 0x80000) gt_draft_failure("Native GTOS ordering table extent", 0x80038C24);
    ClearOTagRNativePSX((uint32 *)psx_addr(table, count ? count * 4 : 4),
        (sint32)count, 0x80074344, 0x80074330);
    result = table;
    node = r_u32(0x8007A150);
    while (node) {
        uint32 current = r_u32(node + offset + 16);
        w_u32(node + 24, current);
        node = r_u32(node + 4);
        result = offset + node;
    }
    return result;
}

uint32 sub_8002F2F8(sint32 mode)
{
    FUNCTION_MARKER(0x8002F2F8, "GTOS.EXE");
    if (mode == 0) return sub_80038C24(r_u32(0x8007A138));
    if (mode == 1) return sub_80038C24(r_u32(0x8007A13C));
    if (mode == 2) {
        sub_80038C24(0);
        sub_80038C24(1);
        return 0;
    }
    return mode < 2 ? 1 : 2;
}

uint32 sub_8002A0F0(uint32 first, uint32 second, uint32 count)
{
    FUNCTION_MARKER(0x8002A0F0, "GTOS.EXE");
    sub_8002F2D8(first, second, count);
    return sub_8002F2F8(2);
}

uint32 sub_80030F48(uint32 font, uint32 page, uint32 resource)
{
    FUNCTION_MARKER(0x80030F48, "GTOS.EXE");
    return gt_font_texture_initialize(font, page, resource);
}

uint32 gt_font_texture_initialize(uint32 font, uint32 page, uint32 resource)
{
    uint32 *pixels = gt_temp_acquire(32768), result;
    PSX_RECT rectangle;
    uint32 x, y, flags;
    size_t available;
    const uint8 *source;
    uint8 *decoded;
    x = (page & 15) << 6;
    y = (page >> 4) << 8;
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = 64;
    rectangle.h = 256;
    DrawSync(0);
    source = (const uint8 *)psx_addr_available(resource, &available);
    decoded = gtmain_lz_decode((uint8 *)pixels, 32768u, source, (uint32)available, 32768);
    LoadImagePSX(&rectangle, (uint32 *)decoded);
    sub_8007BD58(font, 0, 32);
    w_u16(font + 8, (x >> 4) | (y << 6));
    flags = r_u32(font + 8);
    w_u8(font + 15, 100);
    flags = (flags & 0xFFE0FFFF) | ((page & 31) << 16);
    flags = ((flags & 0xFF9FFFFF) | 0x00200000) & 0xFE7FFFFF;
    w_u32(font + 8, flags);
    w_u16(font + 12, 0x8080);
    w_u8(font + 14, 0x80);
    result = DrawSync(0);
    gt_temp_release(pixels);
    return result;
}
