#include "batch.h"
#include <stdio.h>

uint32 sub_8003ABDC(uint32 port)
{
    uint32 packet;
    FUNCTION_MARKER(0x8003ABDC, "GTOS.EXE");
    packet = 0x8007AB10 + ((port >> 2) << 6);
    if ((r_u8(packet + 1) & 0xF0) == 0x80)
        packet += (port & 3) * 8 + 2;
    return packet;
}

uint32 sub_800140C4(void)
{
    uint32 state, packet;
    FUNCTION_MARKER(0x800140C4, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_8003AD4C();
    packet = sub_8003ABDC(0);
    sub_8003AC1C(state + 2, packet);
    packet = sub_8003ABDC(0);
    w_u32(state + 152, packet);
    packet = sub_8003ABDC(4);
    sub_8003AC1C(state + 76, packet);
    packet = sub_8003ABDC(4);
    w_u32(state + 156, packet);
    return 1;
}

uint32 sub_800142CC(uint32 mode)
{
    uint32 state, value, result = 4;
    sint32 previous, next;
    FUNCTION_MARKER(0x800142CC, "GTOS.EXE");
    state = r_u32(0x80078588);
    previous = r_s8(state + 259);
    next = (sint8)mode;
    if (previous == 0 || (previous == 1 && next == 1) || (previous == 2 && next == 2)) {
        value = r_u16(state + 266);
        w_u16(state + 262, value);
    } else if ((previous == 1 && next == 2) || (previous == 2 && next == 1)) {
        value = 320u - r_u16(state + 262);
        w_u16(state + 262, value);
    }
    if (next == 3 || next == 4) {
        result = r_u16(state + 268);
        w_u16(state + 264, result);
    }
    w_u8(state + 259, mode);
    return result;
}

uint32 sub_800143A4(void)
{
    uint32 state, difference, result;
    sint32 mode;
    FUNCTION_MARKER(0x800143A4, "GTOS.EXE");
    state = r_u32(0x80078588);
    mode = r_s8(state + 259);
    result = mode < 3;
    if (mode <= 0) return result;
    if (mode < 3) {
        uint32 position = r_u16(state + 262);
        uint32 speed = r_u16(state + 270);
        difference = position - speed;
        w_u16(state + 262, difference);
    } else {
        uint32 position, speed;
        if (mode >= 5) return 0;
        position = r_u16(state + 264);
        speed = r_u16(state + 272);
        difference = position - speed;
        w_u16(state + 264, difference);
    }
    result = difference << 16;
    if ((sint32)result < 0) w_u8(state + 259, 0);
    return result;
}

uint32 sub_80014414(void)
{
    uint32 state, counter, descriptor, action, active;
    FUNCTION_MARKER(0x80014414, "GTOS.EXE");
    state = r_u32(0x80078588);
    sub_800148D8();
    sub_80013CAC(4);
    counter = r_u8(0x8004DC70);
    w_u8(0x8004DC70, counter + 1);
    if ((sint8)counter >= 16) w_u8(0x8004DC70, 0);
    counter = r_u8(0x8004DC78);
    w_u8(0x8004DC78, counter + 1);
    if ((sint8)counter >= 32) w_u8(0x8004DC78, 0);
    counter = (uint32)r_s8(0x8004DC78) & 31;
    w_u8(0x8004DC79, (r_u32(0x8004DC74) >> counter) & 1);
    if (r_s8(state + 259)) sub_800143A4();
    if (!sub_800140C4()) return 0;
    active = (uint32)(r_u8(state + 259) - 3u) >= 2;
    w_u8(state, active);
    w_u8(state + 1, active);
    descriptor = r_u32(state + 192 + (uint32)r_s8(state + 256) * 4);
    action = sub_80013BA0(r_u32(descriptor + 8));
    if (!active) return 1;
    switch (action) {
    case 0: {
        sint32 kind = r_s8(descriptor);
        uint32 buttons = r_u16(state + 6);
        if (kind == 1 && (buttons & 8)) w_u8(state + 257, 1);
        break;
    }
    case 1:
    case 2: {
        uint32 current;
        if (action == 2 && sub_80013C50() < 0) w_u8(state + 257, 1);
        if (sub_80013C50() < 0) {
            w_u8(state + 257, 1);
        } else {
            current = r_u32(state + 192 + (uint32)r_s8(state + 256) * 4);
            sub_80013BA0(r_u32(current + 20));
        }
        w_u32(state + 188, descriptor);
        sub_800142CC(3);
        break;
    }
    case 3: {
        uint32 current;
        counter = (uint32)r_s8(state + 256) * 4;
        w_u32(state + 188, descriptor);
        current = r_u32(state + 192 + counter);
        sub_80013BA0(r_u32(current + 16));
        sub_800142CC(4);
        break;
    }
    case 5:
        w_u32(state + 188, descriptor);
        sub_800142CC(1);
        break;
    case 6:
        w_u32(state + 188, descriptor);
        sub_800142CC(2);
        break;
    case 7:
        w_u8(state + 257, 1);
        printf((const char *)psx_addr(0x8004B970, 18));
        break;
    default:
        break;
    }
    return 1;
}

uint32 sub_80017F54(uint32 state, uint32 descriptor)
{
    FUNCTION_MARKER(0x80017F54, "GTOS.EXE");
    sub_80013BA0(r_u32(descriptor + 16));
    w_u8(state + 274, 1);
    w_u16(state + 266, 320);
    w_u16(state + 268, 240);
    w_u16(state + 270, 27);
    w_u8(state + 256, 0);
    w_u32(state + 192, descriptor);
    w_u16(state + 272, 12);
    return 12;
}

uint32 sub_80017FBC(uint32 state, uint32 descriptor)
{
    FUNCTION_MARKER(0x80017FBC, "GTOS.EXE");
    sub_80013BA0(r_u32(descriptor + 16));
    w_u8(0x80078690, 0);
    w_u32(state + 192, descriptor);
    w_u16(0x8007869A, 320);
    w_u16(0x8007869C, 208);
    w_u16(0x8007869E, 20);
    w_u8(0x800786A2, 0);
    w_u16(0x800786A0, 13);
    return 13;
}
