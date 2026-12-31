#include "game_font_defaults.h"
#include "batch.h"

uint32 sub_8002A118(uint32 first, uint32 second, uint32 capacity)
{
    FUNCTION_MARKER(0x8002A118, "GTOS.EXE");
    w_u32(0x8007A030, first);
    w_u32(0x8007A034, second);
    w_u32(0x8007A020, capacity);
    return 0x8007A030;
}

uint32 sub_8002A138(uint32 mode)
{
    uint32 base, description, width, index;
    sint32 x, y, w, h;
    FUNCTION_MARKER(0x8002A138, "GTOS.EXE");
    base = mode & 7;
    description = 0x800526C8 + base * 20;
    w_u32(0x8007A040, base);
    width = r_u16(description);
    w_u16(0x8007A048, 0);
    w_u16(0x8007A04A, 0);
    w_u32(0x8007A044, width);
    w_u16(0x8007A04C, r_u16(description + 2));
    w_u16(0x8007A04E, r_u16(description + 4));
    w_u16(0x8007A050, r_u16(description + 6));
    w_u16(0x8007A052, r_u16(description + 8));
    w_u16(0x8007A054, r_u16(description + 2));
    w_u16(0x8007A056, r_u16(description + 4));
    if (mode & 0x20) SetVideoMode(1);
    for (index = 0; index < 2; ++index) {
        uint32 dimensions = 0x8007A048 + index * 8;
        uint32 display = 0x8007A058 + index * 20;
        uint32 drawing = 0x8007A080 + index * 92;
        x = r_s16(dimensions);
        y = r_s16(dimensions + 2);
        w = r_s16(dimensions + 4);
        h = r_s16(dimensions + 6);
        SetDefDispEnv((DISPENV *)psx_addr(display, sizeof(DISPENV)), x, y, w, h);
        x = r_s16(dimensions);
        y = r_s16(dimensions + 2);
        w = r_s16(dimensions + 4);
        h = r_s16(dimensions + 6);
        SetDefDrawEnv((DRAWENV *)psx_addr(drawing, sizeof(DRAWENV)), x, y, w, h);
        if (mode & 0x10) w_u8(display + 17, 1);
        if (mode & 8) w_u8(display + 16, 1);
        if (mode & 0x20) w_u16(display + 10, base == 7 ? 16 : 24);
    }
    if (!(mode & 0x40)) {
        w_u32(0x8007A138, 0);
        w_u32(0x8007A13C, 1);
    }
    w_u32(0x8007A144, 1);
    return 1;
}

void sub_8002A350(uint32 frames)
{
    FUNCTION_MARKER(0x8002A350, "GTOS.EXE");
    w_u32(0x8007A144, frames);
}

uint32 sub_8002A360(uint32 clear, uint32 red, uint32 green, uint32 blue)
{
    uint32 index;
    FUNCTION_MARKER(0x8002A360, "GTOS.EXE");
    for (index = 0; index < 2; ++index) {
        uint32 flags = 0x8007A098 + index * 92;
        w_u8(flags, clear);
        w_u8(flags + 1, red);
        w_u8(flags + 2, green);
        w_u8(flags + 3, blue);
    }
    return 0;
}


static const GT_FONT_DEFAULT_PROFILE gtos_font_default_profile = {
    0x80079FF0, 0x800671F8,
    sub_80030F48, sub_8002B460, sub_8002B530, sub_8002B544
};

uint32 sub_8002C21C(uint32 page)
{
    FUNCTION_MARKER(0x8002C21C, "GTOS.EXE");
    return gt_font_defaults(page, &gtos_font_default_profile);
}

uint32 sub_80017E58(uint32 context)
{
    FUNCTION_MARKER(0x80017E58, "GTOS.EXE");
    sub_80017D50();
    sub_8002A138(1);
    w_u8(0x8007370C, 30);
    w_u8(0x8007370D, 10);
    sub_8002A350(1);
    sub_8002A360(1, 0, 0, 0);
    sub_8002C21C(5);
    sub_8007BD58(context, 0, 40);
    w_u32(context + 16, 0x80014134);
    w_u32(context + 8, 0x80014414);
    w_u32(context + 12, 0x8001429C);
    w_u32(context + 32, 0x800146B4);
    return 0x800146B4;
}

uint32 gt_font_defaults(uint32 page, const GT_FONT_DEFAULT_PROFILE *profile)
{
    profile->initialize(profile->context, page, profile->resource);
    profile->select(1);
    profile->command(0);
    return profile->color(0x00808080);
}
