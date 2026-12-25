#include "batch.h"

uint32 sub_80029860(uint32 pose, uint32 ordering, sint32 x, sint32 y,
    uint32 offset_y, uint32 mesh, uint32 page_first, uint32 clut_first,
    uint32 page_second, uint32 clut_second, uint32 projection, uint32 width, uint32 height)
{
    sint32 angle_x, angle_y, angle_z;
    uint32 position_x, position_y, position_z;
    FUNCTION_MARKER(0x80029860, "GTOS.EXE");
    angle_y = r_s16(pose);
    angle_x = r_s16(pose + 2);
    angle_z = r_s16(pose + 4);
    position_x = r_u32(pose + 8);
    position_y = r_u32(pose + 12);
    position_z = r_u32(pose + 16);
    return sub_80029500(ordering, x, y, 0, 0, 0,
        angle_y, angle_x, angle_z, position_x, position_y, position_z,
        offset_y, mesh, page_first, clut_first & 0xFFFF,
        page_second, clut_second & 0xFFFF, projection, width, height);
}
