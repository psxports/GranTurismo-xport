#include "batch.h"

uint32 sub_80014B34(uint32 ordering, sint32 x, sint32 y, uint32 text, sint32 intensity)
{
    sint32 width;
    sint32 draw_x;
    sint32 draw_y;

    FUNCTION_MARKER(0x80014B34, "GTOS.EXE");
    (void)sub_80014AF4(intensity);
    width = sub_800148A0(text);
    draw_x = (uint32)x - ((uint32)(width >> 1) - 160u);
    draw_y = (uint32)y + 114u;
    return sub_80014764(ordering, draw_x, draw_y, text);
}

uint32 sub_80014BA4(uint32 ordering, sint32 x, sint32 y, uint32 first_text, uint32 second_text, sint32 intensity)
{
    sint32 width;
    sint32 draw_x;
    sint32 draw_y;

    FUNCTION_MARKER(0x80014BA4, "GTOS.EXE");
    (void)sub_80014AF4(intensity);
    width = sub_800148A0(first_text);
    draw_x = (uint32)x - ((uint32)(width >> 1) - 160u);
    draw_y = (uint32)y + 114u;
    (void)sub_80014764(ordering, draw_x, draw_y, first_text);
    width = sub_800148A0(second_text);
    draw_x = (uint32)x - ((uint32)(width >> 1) - 160u);
    draw_y = (uint32)y + 130u;
    return sub_80014764(ordering, draw_x, draw_y, second_text);
}
