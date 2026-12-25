#include "batch.h"

uint32 sub_8004E25C(uint32 ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade)
{
    sint32 extent;
    uint32 text, width;
    uint8 component;
    FUNCTION_MARKER(0x8004E25C, "GTMAIN.EXE");
    (void)display_y;
    extent = gtmain_menu_list_extent(0x80093650u);
    (void)gtmain_menu_descriptor_draw(ordering, 0x80093650u,
        (sint32)((uint32)x + 76u),
        (sint32)((uint32)y - ((uint32)(extent >> 1) - 120u)),
        fade, 0, 0, 0);
    text = r_u32(0x80093614u + ((uint32)r_s8(0x80093651u) << 2));
    gtmain_text_flags(0);
    (void)gtmain_text_font(2);
    component = (uint8)(fade >> 1);
    (void)gtmain_text_color(gtmain_menu_gray(component));
    width = gtmain_menu_caption_width(text);
    (void)gtmain_menu_caption_plain_draw(ordering,
        (sint32)((uint32)x - ((uint32)((sint32)width >> 1) - 160u)),
        (sint32)((uint32)y + 208u), text);
    (void)sub_8004E3A0(ordering + 8000u, (uint32)x, (uint32)y,
        component, component, component);
    return 0;
}
