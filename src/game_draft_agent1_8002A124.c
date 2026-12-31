#include "game_draft_registry.h"
#include "game_first2_registry.h"

static uint32 race_caption_submit(uint32 ordering)
{
    return gtmain_menu_image_upload(ordering);
}

/* GTMAIN.EXE 8002A124 */
/* Original: GTMAIN.EXE:sub_8002A124. */ uint32 gt_draft_8002A124(void)
{
    uint32 mode = r_u16(0x800B63D6u);
    if (mode - 1u < 2u) return race_caption_submit(0x801A2FDCu);
    return 0u;
}
