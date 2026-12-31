#include "batch.h"
#include "game_loader_exec.h"

sint32 sub_8004A1C0(uint32 ordering, sint32 x, sint32 y, sint32 intensity)
{
    FUNCTION_MARKER(0x8004A1C0, "GTMAIN.EXE");
    return gtmain_menu_name_keyboard_draw(ordering, 0x80092F44u,
        (uint32)x + 32u, (uint32)y + 48u, intensity);
}

uint32 sub_8004E374(void)
{
    FUNCTION_MARKER(0x8004E374, "GTMAIN.EXE");
    gtmain_menu_selector_reset(0x80093650);
    gtmain_menu_asset_activate(6);
    return 0;
}

sint32 sub_8006A2B0(uint32 image, uint32 stack_base)
{
    FUNCTION_MARKER(0x8006A2B0, "GTMAIN.EXE");
    return gt_loader_copy_exec(image, stack_base, gt_local_stack_push,
        gt_local_stack_pop, 0x8006A2B0);
}

sint32 sub_80030C4C(uint32 image, uint32 stack_base)
{
    FUNCTION_MARKER(0x80030C4C, "GTMENU.EXE");
    return gt_loader_copy_exec(image, stack_base, gtmenu_local_stack_push,
        gtmenu_local_stack_pop, 0x80030C4C);
}

sint32 sub_80029F34(uint32 image, uint32 stack_base)
{
    FUNCTION_MARKER(0x80029F34, "GTOS.EXE");
    return gt_loader_copy_exec(image, stack_base, gtos_local_stack_push,
        gtos_local_stack_pop, 0x80029F34);
}

sint32 sub_80010E94(uint32 image, uint32 stack_base)
{
    FUNCTION_MARKER(0x80010E94, "SCUS_941.94");
    return gt_loader_copy_exec(image, stack_base, scus_local_stack_push,
        scus_local_stack_pop, 0x80010E94);
}

