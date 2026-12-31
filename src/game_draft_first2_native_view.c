#include "game_first2_registry.h"

uint8 *gtmain_render_source(uint32 context)
{
    return (uint8 *)psx_addr(r_u32(context), 184u);
}
