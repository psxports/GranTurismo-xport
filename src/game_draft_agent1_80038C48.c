#include "game_draft_registry.h"
#include "game_first2_registry.h"

static void menu_model_transform_initialize(uint32 transform)
{
    gtmain_menu_pose_initialize(transform);
}

static void menu_assets_release(void)
{
    gtmain_menu_asset_release();
}

/* GTMAIN.EXE 80038C48 */
/* Original: GTMAIN.EXE:sub_80038C48. */ uint32 gt_draft_80038C48(void)
{
    w_u16(0x801F3004u, 0u);
    w_u8(0x801F2FE5u, 1u);
    menu_model_transform_initialize(0x801F3018u);
    w_u16(0x801F3018u, r_u16(0x801F3018u) + 1024u);
    menu_assets_release();
    (void)gtmain_menu_asset_activate(15u);
    return 0u;
}
