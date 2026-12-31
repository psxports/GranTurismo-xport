#include "batch.h"

uint32 sub_8002BD18(uint32 state)
{
    uint32 pixels, bytes, result;
    sint32 width, height;
    FUNCTION_MARKER(0x8002BD18, "GTOS.EXE");
    DrawSync(0);
    pixels = r_u32(state);
    width = r_s16(state + 20);
    height = r_s16(state + 22);
    bytes = width > 0 && height > 0 ? (uint32)width * (uint32)height * 2 : 0;
    LoadImagePSX((PSX_RECT *)psx_addr(state + 16, sizeof(PSX_RECT)),
        (uint32 *)psx_addr(pixels, bytes));
    result = r_u32(state + 4);
    w_u32(state + 8, 0);
    w_u32(state + 28, 0);
    w_u32(state + 12, result);
    return result;
}

uint32 sub_800146B4(void)
{
    uint32 enabled;
    FUNCTION_MARKER(0x800146B4, "GTOS.EXE");
    enabled = r_s8(0x8004DC71);
    if (enabled) return sub_8002BD18(0x801A9F7C);
    return enabled;
}

uint32 sub_800146E4(void)
{
    FUNCTION_MARKER(0x800146E4, "GTOS.EXE");
    sub_8002BD5C(0x801A9F7C);
    w_u32(0x801A9F88, 0x801A9FAC);
    w_u32(0x801A9F80, 0x801A9FAC);
    w_u32(0x801A9F7C, 0x801AA7AC);
    w_u16(0x801A9F94, 276);
    w_u16(0x801A9F96, 544);
    gtmain_menu_font_context_bind(0x801A9F7C, 0x8004DC7C);
    w_u32(0x801A9FA0, 0x02C0C0C0);
    return 0x02C0C0C0;
}

uint32 sub_8001429C(void)
{
    uint32 state;
    FUNCTION_MARKER(0x8001429C, "GTOS.EXE");
    state = r_u32(0x80078588);
    if (state + 2 == 0) return 0;
    return r_s8(state + 257) != 0 ? 2 : 0;
}

uint32 sub_80014134(void)
{
    uint32 state, current;
    sint32 first, second;
    FUNCTION_MARKER(0x80014134, "GTOS.EXE");
    {
        sint32 enabled = r_s8(0x8004DC71);
        state = r_u32(0x80078588);
        if (enabled) sub_800146E4();
    }
    switch (r_s8(state + 259)) {
    case 0:
        return gtos_menu_page_draw(r_u32(0x80078588), 0, 0, 0);
    case 1:
        first = r_s16(state + 262);
        current = r_u32(0x80078588);
        gtos_menu_page_draw(current, -first, 0, 0);
        first = r_s16(state + 266);
        second = r_s16(state + 262);
        current = r_u32(0x80078588);
        return gtos_menu_page_draw(current, first - second, 0, 1);
    case 2:
        first = r_s16(state + 262);
        second = r_s16(state + 266);
        current = r_u32(0x80078588);
        gtos_menu_page_draw(current, first - second, 0, 1);
        current = r_u32(0x80078588);
        first = r_s16(state + 262);
        return gtos_menu_page_draw(current, first, 0, 0);
    case 3:
        first = r_s16(state + 264);
        current = r_u32(0x80078588);
        gtos_menu_page_draw(current, 0, -first, 0);
        first = r_s16(state + 268);
        second = r_s16(state + 264);
        current = r_u32(0x80078588);
        return gtos_menu_page_draw(current, 0, first - second, 1);
    case 4:
        first = r_s16(state + 264);
        second = r_s16(state + 268);
        current = r_u32(0x80078588);
        gtos_menu_page_draw(current, 0, first - second, 1);
        current = r_u32(0x80078588);
        first = r_s16(state + 264);
        return gtos_menu_page_draw(current, 0, first, 0);
    default:
        return 0;
    }
}

uint32 sub_8001F16C(uint32 ordering, sint32 x, sint32 y, uint32 text, uint32 spacing)
{
    FUNCTION_MARKER(0x8001F16C, "GTOS.EXE");
    return sub_8001F028(0x80079FF0, ordering, x, y, text, spacing);
}

uint32 sub_80014764(uint32 ordering, sint32 x, sint32 y, uint32 text)
{
    FUNCTION_MARKER(0x80014764, "GTOS.EXE");
    if (r_s8(0x8004DC71) == 1)
        return sub_8001F16C(ordering, x, (sint32)((uint32)y + 2), text, 0);
    return 1;
}
