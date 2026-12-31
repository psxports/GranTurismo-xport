#include "batch.h"

/* replay menu layout and caption from complete original MIPS */
uint32 sub_8001DFC4(uint32 ordering, sint32 x, sint32 y,
    uint32 framebuffer, sint32 intensity)
{
    sint32 height, selected, width, half;
    uint32 caption;
    FUNCTION_MARKER(0x8001DFC4, "GTOS.EXE");

    height = gtmain_menu_list_extent(0x8004E7CC);
    sub_80022BC0(ordering, 0x8004E7CC, (uint32)x + 76,
        (uint32)y - ((uint32)(height >> 1) - 120),
        framebuffer, intensity, 0, 0);
    selected = r_s8(0x8004E7CD);
    caption = r_u32(0x8004E790 + ((uint32)selected << 2));
    sub_8002B530(0);
    sub_8002B460(2);
    half = intensity >> 1;
    sub_8002B544(gtmain_menu_gray(half));
    width = sub_800148A0(caption);
    sub_80014764(ordering, (uint32)x - ((uint32)(width >> 1) - 160),
        (uint32)y + 208, caption);
    sub_80018080(ordering + 8000, x, y, half, half, half);
    return 0;
}
