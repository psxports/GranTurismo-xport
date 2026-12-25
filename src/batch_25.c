#include "batch.h"

uint32 sub_8002F394(void)
{
    uint32 first, node, second, result = 0x8007A154;
    FUNCTION_MARKER(0x8002F394, "GTOS.EXE");
    first = r_u32(0x8007A154);
    node = r_u32(0x8007A150);
    second = r_u32(0x8007A158);
    while (node) {
        uint32 first_count = r_u32(node + 12);
        uint32 second_count = r_u32(node + 12);
        w_u32(node + 24, first);
        w_u32(node + 16, first);
        w_u32(node + 20, second);
        node = r_u32(node + 4);
        result = first_count * 4;
        first += result;
        second += second_count * 4;
    }
    return result;
}

uint32 sub_8002A3AC(uint32 node)
{
    uint32 used, count, capacity, previous, next;
    FUNCTION_MARKER(0x8002A3AC, "GTOS.EXE");
    used = r_u32(0x8007A15C);
    count = r_u32(node + 12);
    capacity = r_u32(0x8007A160);
    if (capacity < used + count) return 0;
    previous = 0;
    used = r_u32(0x8007A15C);
    count = r_u32(node + 12);
    next = r_u32(0x8007A150);
    w_u32(0x8007A15C, used + count);
    if (next) {
        sint32 priority = r_s32(node + 8);
        do {
            if (priority < r_s32(next + 8)) break;
            previous = next;
            next = r_u32(next + 4);
        } while (next);
    }
    if (previous) w_u32(previous + 4, node);
    else w_u32(0x8007A150, node);
    if (next) w_u32(next, node);
    w_u32(node, previous);
    w_u32(node + 4, next);
    sub_8002F394();
    return 1;
}

uint32 sub_8003AB7C(uint32 state)
{
    uint32 index;
    FUNCTION_MARKER(0x8003AB7C, "GTOS.EXE");
    gtend_controller_buttons_clear(state);
    w_u16(state + 8, 0);
    for (index = 0; index < 16; ++index) {
        uint32 defaults = r_u32(0x8007370C);
        w_u32(state + 10 + index * 4, defaults);
    }
    return 64;
}

uint32 sub_80017F00(uint32 state)
{
    uint32 result;
    FUNCTION_MARKER(0x80017F00, "GTOS.EXE");
    w_u32(state + 168, 0);
    w_u32(state + 172, 0x1001);
    sub_8002A3AC(state + 160);
    sub_8003AB7C(state + 2);
    result = sub_8003AB7C(state + 76);
    w_u8(state + 257, 0);
    w_u8(state + 259, 0);
    w_u32(0x80078588, state);
    return result;
}
