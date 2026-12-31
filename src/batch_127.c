#include "game_frame_wait.h"
#include "batch.h"

void sub_8003697C(void)
{
    FUNCTION_MARKER(0x8003697C, "GTMENU.EXE");
    gt_frame_wait(0x800A8554);
}

void sub_80032390(uint32 mode)
{
    uint32 drawing, display;
    FUNCTION_MARKER(0x80032390, "GTMENU.EXE");
    drawing = r_u32(0x800A854C);
    display = r_u32(0x800A8548);
    w_u32(0x800A8548, drawing);
    w_u32(0x800A854C, display);
    if (mode == 2) DrawSync(0);
    if (mode == 1 || mode == 2) sub_8003697C();
    gtmenu_render_environments_bind();
    if (!r_u32(0x800A8550)) sub_80032418(1);
}

void gt_frame_wait(uint32 mode_address)
{
    uint32 fields;
    fields = r_u32(mode_address);
    if (fields == 1) VSync(0);
    else if (fields) VSync(r_s32(mode_address));
}
