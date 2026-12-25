#include "batch.h"
#include "psx_gte.h"

uint32 sub_8002CE3C(uint32 context)
{
    FUNCTION_MARKER(0x8002CE3C, "GTOS.EXE");
    sub_80031524(context);
    return gtmain_view_rectangle_prepare(context);
}

uint32 sub_80031D14(uint32 context, uint32 matrix)
{
    uint32 first, second;
    FUNCTION_MARKER(0x80031D14, "GTOS.EXE");
    gtmain_matrix_bind_packed_negation(psx_addr(matrix, 20));
    first = xport_gte_read_control(0);
    second = xport_gte_read_control(1);
    w_u32(context + 96, first);
    first = xport_gte_read_control(2);
    w_u32(context + 100, second);
    second = xport_gte_read_control(3);
    w_u32(context + 104, first);
    first = xport_gte_read_control(4);
    w_u32(context + 108, second);
    w_u32(context + 112, first);
    return first;
}

sint32 sub_800381D8(uint32 context, sint32 scale)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x800381D8, "GTOS.EXE");
    x = r_s16(context + 964);
    y = r_s16(context + 970);
    z = r_s16(context + 976);
    xport_gte_write_data(8, scale);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0x198003D);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    w_u16(context + 970, y);
    w_u16(context + 964, x);
    w_u16(context + 976, z);
    return gtmain_matrix_multiply(psx_addr(context + 960, 18),
        psx_addr(context + 884, 20), psx_addr(context + 960, 20));
}

uint32 sub_80038244(uint32 context, sint32 x, sint32 y, sint32 z)
{
    uint32 px, py, pz, base_x, base_y, base_z, result;
    FUNCTION_MARKER(0x80038244, "GTOS.EXE");
    w_u32(context + 944, (uint32)y << 4);
    w_u32(context + 940, (uint32)x << 4);
    w_u32(context + 948, (uint32)z << 4);
    gtmain_model_rotate_vector(psx_addr(context + 940, 12),
        psx_addr(context + 884, 20), psx_addr(context + 940, 12));
    px = r_u32(context + 940);
    py = r_u32(context + 944);
    base_x = r_u32(context + 864);
    pz = r_u32(context + 948);
    base_z = r_u32(context + 872);
    w_u32(context + 940, base_x + px);
    base_y = r_u32(context + 868);
    w_u32(context + 948, base_z + pz);
    result = base_y + py;
    w_u32(context + 944, result);
    return result;
}
