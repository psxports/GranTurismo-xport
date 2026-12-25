#include "batch.h"

uint32 sub_80030D24(uint32 clut_position, uint32 pixel_position, uint32 image)
{
    FUNCTION_MARKER(0x80030D24, "GTMENU.EXE");
    return gtmenu_tim_upload(image, clut_position, 0xFFFFFFFF,
        pixel_position, 0xFFFFFFFF, 1);
}

uint32 sub_80030D64(uint32 ordering, uint32 position, uint32 uv_clut, uint16 page)
{
    uint32 second_position;
    FUNCTION_MARKER(0x80030D64, "GTMENU.EXE");
    gtmenu_textured_rectangle_packet(ordering, position, uv_clut, 0x00F00100, 0x00808080);
    gtmenu_texture_page_draw(ordering, page | 0x02C0);
    second_position = (position & 0xFFFF0000) | ((position + 256) & 0xFFFF);
    gtmenu_textured_rectangle_packet(ordering, second_position, uv_clut, 0x00F00040, 0x00808080);
    return gtmenu_texture_page_draw(ordering, ((page + 2) | 0x02C0) & 0xFFFF);
}

uint32 sub_80030E28(void)
{
    FUNCTION_MARKER(0x80030E28, "GTMENU.EXE");
    return sub_80030D64(r_u32(0x8009B350), 0, 0x3FE80000, 10);
}

uint32 sub_80030E8C(uint32 workspace)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 image = workspace + 0x810;
    uint32 callbacks, result;
    FUNCTION_MARKER(0x80030E8C, "GTMENU.EXE");
    frame = gtmenu_local_stack_push(0x48, 0x80030E8C);
    callbacks = frame.address + 0x10;
    w_u32(0x80070E9C, 0);
    sub_8003089C(0x80);
    sub_80030AEC(0x80055B2C, image, 0, 0);
    sub_80030D24(0x00FF0280, 0x280, image);
    gtmenu_render_mode_set(1);
    gtmenu_renderer_reset();
    gtmenu_ordering_arrays_bind(workspace, workspace + 8, 2);
    gtmenu_primitive_arrays_bind(workspace + 0x10, workspace + 0x410, 0x400);
    sub_80034C24(0);
    sub_8007BD58(callbacks, 0, 0x28);
    w_u32(callbacks + 0x10, 0x80030E28);
    w_u32(callbacks + 8, 0x80030E58);
    w_u32(callbacks + 12, 0x80030E74);
    sub_80035F5C(1);
    sub_80035F6C(1, 0, 0, 0);
    w_u32(0x8009B340, 0);
    w_u32(0x8009B344, 2);
    gtmenu_render_list_insert(0x8009B338);
    sub_80032418(0);
    result = sub_80036010(callbacks);
    gtmenu_local_stack_pop(frame);
    return result;
}
