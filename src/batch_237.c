#include "batch.h"
#include "game_font_texture.h"

uint32 sub_8001425C(uint32 destination, uint32 page, uint32 resource)
{
    FUNCTION_MARKER(0x8001425C, "GTEND.EXE");
    return gt_font_texture_initialize(destination, page, resource);
}
