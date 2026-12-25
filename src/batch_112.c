#include "batch.h"

void sub_80011424(uint32 frames)
{
    FUNCTION_MARKER(0x80011424, "SCUS_941.94");
    w_u32(0x800A37D4, frames);
}

uint32 sub_80011434(uint32 clear, uint32 red, uint32 green, uint32 blue)
{
    uint32 index, flags;
    FUNCTION_MARKER(0x80011434, "SCUS_941.94");
    for (index = 0; index < 2; ++index) {
        flags = 0x800A3728 + index * 92;
        w_u8(flags, clear);
        w_u8(flags + 1, red);
        w_u8(flags + 2, green);
        w_u8(flags + 3, blue);
    }
    return 0;
}

uint32 sub_80011480(uint32 node)
{
    uint32 used, count, capacity, previous, next;
    FUNCTION_MARKER(0x80011480, "SCUS_941.94");
    used = r_u32(0x800A37EC);
    count = r_u32(node + 12);
    capacity = r_u32(0x800A37F0);
    if (capacity < used + count) return 0;
    previous = 0;
    used = r_u32(0x800A37EC);
    count = r_u32(node + 12);
    next = r_u32(0x800A37E0);
    w_u32(0x800A37EC, used + count);
    if (next) {
        sint32 priority = r_s32(node + 8);
        do {
            if (priority < r_s32(next + 8)) break;
            previous = next;
            next = r_u32(next + 4);
        } while (next);
    }
    if (previous) w_u32(previous + 4, node);
    else w_u32(0x800A37E0, node);
    if (next) w_u32(next, node);
    w_u32(node, previous);
    w_u32(node + 4, next);
    sub_80011CA4();
    return 1;
}

uint32 sub_80013034(uint32 state)
{
    uint32 index, defaults, destination, lane, mask;
    FUNCTION_MARKER(0x80013034, "SCUS_941.94");
    gtend_controller_buttons_clear(state);
    w_u16(state + 8, 0);
    for (index = 0; index < 16; ++index) {
        defaults = r_u32(0x80036378);
        destination = state + 10 + index * 4;
        lane = (destination + 3) & 3;
        mask = (1u << (lane + 1)) - 1;
        w_masked_u32((destination + 3) & ~3u, defaults >> ((3 - lane) * 8), mask);
        lane = destination & 3;
        mask = (15u << lane) & 15;
        w_masked_u32(destination & ~3u, defaults << (lane * 8), mask);
    }
    return 64;
}

uint32 sub_80013094(uint32 port)
{
    uint32 packet;
    FUNCTION_MARKER(0x80013094, "SCUS_941.94");
    packet = 0x800A4250 + ((port >> 2) << 6);
    if ((r_u8(packet + 1) & 0xF0) == 0x80)
        packet += (port & 3) * 8 + 2;
    return packet;
}
