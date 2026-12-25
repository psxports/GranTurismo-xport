#include "batch.h"

uint32 sub_8001A888(uint32 node)
{
    FUNCTION_MARKER(0x8001A888, "GTMENU.EXE");
    return gtmenu_heap_free(node);
}

void sub_8001B424(uint32 ordering, sint16 x, sint16 y, uint32 text)
{
    sint32 character;
    FUNCTION_MARKER(0x8001B424, "GTMENU.EXE");
    w_u16(0x800A7AF0, x);
    w_u16(0x800A7AF2, y);
    w_u16(0x800A7AFC, 0);
    w_u32(0x800A7AF4, ordering);
    character = r_s8(text);
    while (character) {
        ++text;
        gtmenu_glyph_draw_fixed(character);
        character = r_s8(text);
    }
}
