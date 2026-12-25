#include "batch.h"

uint32 sub_80030374(uint32 block, uint32 position, uint32 size)
{
    PSX_RECT rectangle;
    uint32 bytes;
    FUNCTION_MARKER(0x80030374, "GTOS.EXE");
    if (position == 0xFFFFFFFF) {
        uint32 high = r_u16(block + 6);
        uint32 low = r_u16(block + 4);
        position = low | (high << 16);
    }
    if (size == 0xFFFFFFFF) {
        uint32 high = r_u16(block + 10);
        uint32 low = r_u16(block + 8);
        size = low | (high << 16);
    }
    rectangle.x = (sint16)position;
    rectangle.y = (sint16)(position >> 16);
    rectangle.w = (sint16)size;
    rectangle.h = (sint16)(size >> 16);
    DrawSync(0);
    bytes = rectangle.w > 0 && rectangle.h > 0
        ? (uint32)rectangle.w * (uint32)rectangle.h * 2 : 0;
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(block + 12, bytes));
    DrawSync(0);
    return position;
}

uint32 sub_8002B9BC(uint32 image, uint32 clut_position, uint32 clut_size,
    uint32 pixel_position, uint32 pixel_size, uint32 pixels_first)
{
    uint32 clut, pixels;
    FUNCTION_MARKER(0x8002B9BC, "GTOS.EXE");
    if (!(r_u32(image + 4) & 8))
        return sub_80030374(image + 8, pixel_position, 0xFFFFFFFF);
    clut = image + 8;
    pixels = clut + r_u32(image + 8);
    if (pixels_first) {
        sub_80030374(pixels, pixel_position, pixel_size);
        return sub_80030374(clut, clut_position, clut_size);
    }
    sub_80030374(clut, clut_position, clut_size);
    return sub_80030374(pixels, pixel_position, pixel_size);
}
