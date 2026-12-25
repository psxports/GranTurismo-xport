#include "batch.h"
#include "game_local_stack.h"

uint32 sub_80029500(uint32 ordering, sint32 x, sint32 y, uint32 camera_yaw,
    uint32 camera_pitch, uint32 camera_roll, uint32 object_yaw, uint32 object_pitch,
    uint32 object_roll, uint32 translation_x, uint32 translation_y, uint32 translation_z,
    uint32 offset_y, uint32 mesh, uint32 page_first, uint32 clut_first,
    uint32 page_second, uint32 clut_second, uint32 projection, uint32 width, uint32 height)
{
    uint32 view, vector, matrix, temporary, first, second, third, result;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80029500, "GTOS.EXE");
    frame = gtos_local_stack_push(0xE8, 0x80029500);
    view = frame.address + 0x10;
    vector = frame.address + 0x88;
    matrix = frame.address + 0x9C;
    temporary = frame.address + 0xC8;
    w_u32(frame.address + 0xD8, ordering);
    w_u16(view + 4, 320);
    w_u16(view + 6, 240);
    w_u32(frame.address + 0xE0, 0x1F800360);
    w_u16(view, 0);
    w_u16(view + 2, 0);
    w_u16(view + 8, x);
    w_u16(view + 10, y);
    w_u16(view + 14, 64);
    w_u16(view + 16, 64);
    w_u16(view + 12, projection);
    sub_8002CE3C(view);
    sub_8002CE3C(view);
    sub_8002CE68(vector);
    sub_8002CEA4(matrix, camera_pitch, camera_yaw, camera_roll);
    w_u32(vector + 4, 0xCCCC);
    w_u32(vector, 0);
    w_u32(vector + 8, 0xFFF40000);
    gtmain_model_rotate_vector((uint8 *)psx_addr(vector, 12),
        (const uint8 *)psx_addr(matrix, 20), (const uint8 *)psx_addr(vector, 12));
    sub_8002D0C8(view, 0x8004FB44);
    sub_8002D130(0x1F800000, view);
    gtmain_render_fog_set(0x1F800000, 0, 256, 0);
    first = r_u16(0x1F800020);
    second = r_u32(0x1F800018);
    xport_gte_write_control(26, first);
    third = r_u32(0x1F80001C);
    xport_gte_write_control(24, second);
    xport_gte_write_control(25, third);
    w_u32(0x1F800390, 0x10000000);
    w_u16(0x1F80038E, 6);
    w_u32(0x1F800388, clut_first << 16);
    w_u32(0x1F800394, (clut_second & 0xFFFF) | ((page_second | 0x20) << 16));
    w_u16(0x1F80039C, 0);
    w_u16(0x1F800398, width);
    w_u16(0x1F80039A, height);
    sub_8002CE68(0x1F800360);
    sub_8002CEA4(0x1F800374, object_pitch, object_yaw, object_roll);
    first = r_u32(frame.address + 0xE0);
    w_u32(first, translation_x);
    w_u32(0x1F800364, translation_y);
    w_u32(temporary, 0);
    w_u32(temporary + 8, 0);
    w_u32(0x1F800368, translation_z);
    w_u32(temporary + 4, offset_y);
    gtmain_model_rotate_vector((uint8 *)psx_addr(temporary, 12),
        (const uint8 *)psx_addr(0x1F800374, 20), (const uint8 *)psx_addr(temporary, 12));
    gtmain_vector_subtract((uint8 *)psx_addr(0x1F800360, 12),
        (const uint8 *)psx_addr(0x1F800360, 12), (const uint8 *)psx_addr(temporary, 12));
    ordering = r_u32(frame.address + 0xD8);
    w_u16(0x1F80038C, 0);
    w_u32(0x1F8003A0, ordering);
    result = sub_8002D1E8(0x1F800000, mesh + 60, 1);
    gt_local_stack_pop(frame);
    return result;
}
