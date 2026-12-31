#include "batch.h"

static uint32 gtos_page_root(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_80019D74(ordering, x, y, framebuffer, intensity);
}

static uint32 gtos_page_race(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_80019F7C(ordering, x, y, framebuffer, intensity);
}

static uint32 gtos_page_category(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_8001A130(ordering, x, y, framebuffer, intensity);
}

static uint32 gtos_page_car(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_8001A694(ordering, x, y, intensity);
}

static uint32 gtos_page_track(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_8001B14C(ordering, x, y, intensity);
}

static uint32 gtos_page_two_players(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_8001BD20(ordering, x, y, framebuffer, intensity);
}

static uint32 gtos_page_replay(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_8001DFC4(ordering, x, y, framebuffer, intensity);
}

static uint32 gtos_page_bonus(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_80023784(ordering, x, y, framebuffer, intensity);
}

static uint32 gtos_page_demonstration(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    return sub_800282A8(ordering, x, y, framebuffer, intensity);
}

GTOS_PAGE_CALLBACK gtos_page_callback_resolve(uint32 callback)
{
    switch (callback)
    {
        case 0x80019D74:
            return gtos_page_root;
        case 0x80019F7C:
            return gtos_page_race;
        case 0x8001A130:
            return gtos_page_category;
        case 0x8001A694:
            return gtos_page_car;
        case 0x8001B14C:
            return gtos_page_track;
        case 0x8001BD20:
            return gtos_page_two_players;
        case 0x8001DCA8:
            return sub_8001DCA8;
        case 0x8001DFC4:
            return gtos_page_replay;
        case 0x80023784:
            return gtos_page_bonus;
        case 0x800282A8:
            return gtos_page_demonstration;
        default:
            gt_draft_failure("GTOS page callback native binding", callback);
    }
}

uint32 sub_8001E694(GTOS_PAGE_CALLBACK callback, uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity, uint32 background_color)
{
    FUNCTION_MARKER(0x8001E694, "GTOS.EXE");
    return callback(ordering, x, y, framebuffer, intensity, background_color);
}
