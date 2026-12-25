#include "batch.h"
#include "game_local_stack.h"

uint32 gt_packet_partial_ordering_link(uint32 ordering, uint32 packet)
{
    uint32 previous = ordering + 2;
    uint32 lane = previous & 3, address = previous & ~3u, byte;
    for (byte = 0; byte <= lane; ++byte) {
        uint32 shift = (3 - lane + byte) * 8;
        uint32 value = r_u8(address + byte);
        previous = (previous & ~(255u << shift)) | (value << shift);
    }
    for (byte = 0; byte <= lane; ++byte)
        w_u8(address + byte, (packet << 8) >> ((3 - lane + byte) * 8));
    address = packet + 2;
    lane = address & 3;
    address &= ~3u;
    for (byte = 0; byte <= lane; ++byte)
        w_u8(address + byte, previous >> ((3 - lane + byte) * 8));
    return previous;
}

uint32 sub_8001ECF8(uint32 ordering, uint32 coordinates, uint32 color)
{
    uint32 packet, value, result;
    FUNCTION_MARKER(0x8001ECF8, "GTOS.EXE");
    packet = r_u32(0x8007A024);
    w_u32(packet, 0x04000000);
    w_u32(packet + 4, (color & 0xFFFFFF) | 0x20000000);
    value = r_u32(coordinates);
    w_u32(packet + 8, value);
    value = r_u32(coordinates + 4);
    w_u32(packet + 12, value);
    value = r_u32(coordinates + 8);
    w_u32(packet + 16, value);
    result = gt_packet_partial_ordering_link(ordering, packet);
    w_u32(0x8007A024, packet + 20);
    return result;
}

uint32 sub_8001ED64(uint32 ordering, sint32 x, sint32 y, uint32 color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x8001ED64, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x8001ED64);
    w_u16(frame.address + 0x12, y);
    w_u16(frame.address + 0x10, x);
    w_u16(frame.address + 0x18, (uint32)x - 6);
    w_u16(frame.address + 0x16, (uint32)y + 6);
    w_u16(frame.address + 0x1A, (uint32)y + 6);
    w_u16(frame.address + 0x14, (uint32)x + 6);
    result = sub_8001ECF8(ordering, frame.address + 0x10, color);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001EDAC(uint32 ordering, sint32 x, sint32 y, uint32 color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x8001EDAC, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x8001EDAC);
    w_u16(frame.address + 0x10, (uint32)x - 6);
    w_u16(frame.address + 0x18, x);
    w_u16(frame.address + 0x1A, y);
    w_u16(frame.address + 0x12, (uint32)y - 6);
    w_u16(frame.address + 0x14, (uint32)x + 6);
    w_u16(frame.address + 0x16, (uint32)y - 6);
    result = sub_8001ECF8(ordering, frame.address + 0x10, color);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001EDF4(uint32 ordering, sint32 x, sint32 y, uint32 color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x8001EDF4, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x8001EDF4);
    w_u16(frame.address + 0x16, y);
    w_u16(frame.address + 0x14, x);
    w_u16(frame.address + 0x1A, (uint32)y + 6);
    w_u16(frame.address + 0x10, (uint32)x - 6);
    w_u16(frame.address + 0x12, (uint32)y - 6);
    w_u16(frame.address + 0x18, (uint32)x - 6);
    result = sub_8001ECF8(ordering, frame.address + 0x10, color);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001EE3C(uint32 ordering, sint32 x, sint32 y, uint32 color)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 result;
    FUNCTION_MARKER(0x8001EE3C, "GTOS.EXE");
    frame = gtos_local_stack_push(0x20, 0x8001EE3C);
    w_u16(frame.address + 0x10, x);
    w_u16(frame.address + 0x12, y);
    w_u16(frame.address + 0x14, (uint32)x + 6);
    w_u16(frame.address + 0x18, (uint32)x + 6);
    w_u16(frame.address + 0x1A, (uint32)y + 6);
    w_u16(frame.address + 0x16, (uint32)y - 6);
    result = sub_8001ECF8(ordering, frame.address + 0x10, color);
    gtos_local_stack_pop(frame);
    return result;
}

uint32 sub_8001EE84(uint32 ordering, uint32 coordinates, uint32 colors)
{
    uint32 packet, value, vertex, address, lane, byte, shift, first;
    FUNCTION_MARKER(0x8001EE84, "GTOS.EXE");
    packet = r_u32(0x8007A024);
    w_u32(packet, 0x08000000);
    value = r_u32(coordinates);
    w_u32(packet + 8, value);
    value = r_u32(colors);
    w_u32(packet + 4, value);
    for (vertex = 1; vertex < 4; ++vertex) {
        value = r_u32(coordinates + vertex * 4);
        w_u32(packet + 8 + vertex * 8, value);
        first = colors + vertex * 4;
        address = first + 3;
        lane = address & 3;
        address &= ~3u;
        for (byte = 0; byte <= lane; ++byte) {
            shift = (3 - lane + byte) * 8;
            value = (value & ~(255u << shift)) | (r_u8(address + byte) << shift);
        }
        lane = first & 3;
        address = first & ~3u;
        for (byte = lane; byte < 4; ++byte) {
            shift = (byte - lane) * 8;
            value = (value & ~(255u << shift)) | (r_u8(address + byte) << shift);
        }
        first = packet + 4 + vertex * 8;
        address = first + 3;
        lane = address & 3;
        address &= ~3u;
        for (byte = 0; byte <= lane; ++byte)
            w_u8(address + byte, value >> ((3 - lane + byte) * 8));
        lane = first & 3;
        address = first & ~3u;
        for (byte = lane; byte < 4; ++byte)
            w_u8(address + byte, value >> ((byte - lane) * 8));
    }
    gt_packet_partial_ordering_link(ordering, packet);
    packet += 36;
    w_u32(0x8007A024, packet);
    return packet;
}
