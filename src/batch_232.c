#include "batch.h"
#include "game_render_list.h"

static void gtend_ordering_partition_apply(void)
{
    (void)gtend_ordering_partition();
}

/* original GTEND.EXE:80012B38 */
void sub_80012B38_gtend(uint32 frames)
{
    FUNCTION_MARKER(0x80012B38, "GTEND.EXE");
    w_u32(0x80058C64, frames);
}

/* original GTMENU.EXE:80035F5C */
void sub_80035F5C(uint32 frames)
{
    FUNCTION_MARKER(0x80035F5C, "GTMENU.EXE");
    w_u32(0x800A8554, frames);
}

/* original GTEND.EXE:80012B48 */
uint32 sub_80012B48(uint32 node)
{
    FUNCTION_MARKER(0x80012B48, "GTEND.EXE");
    return gt_ordering_node_insert(node, 0x80058C70, gtend_ordering_partition_apply);
}

/* original GTEND.EXE:80012C38 */
uint32 sub_80012C38(uint8 clear, uint8 red, uint8 green, uint8 blue)
{
    FUNCTION_MARKER(0x80012C38, "GTEND.EXE");
    return gt_draw_background(0x80058B60, clear, red, green, blue);
}

/* original GTMENU.EXE:80035F6C */
uint32 sub_80035F6C(uint8 clear, uint8 red, uint8 green, uint8 blue)
{
    FUNCTION_MARKER(0x80035F6C, "GTMENU.EXE");
    return gt_draw_background(0x800A8450, clear, red, green, blue);
}
