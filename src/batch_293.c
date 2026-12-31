#include "batch.h"

sint32 sub_8002272C(uint32 input)
{
    sint32 candidate;
    sint32 choice;
    FUNCTION_MARKER(0x8002272C, "GTOS.EXE");
    w_u8(0x80076325u, 0u);
    w_u8(0x80076326u, 0u);
    w_u8(0x80076328u, 1u);
    w_u8(0x80076327u, 0u);
    candidate = sub_80022AE4(0x8004E860u, input);
    if (candidate == -2) {
        return -2;
    }
    if (candidate == -1) {
        return -1;
    }
    choice = 64;
    if (r_u8(r_u32(0x8007631Cu) + ((uint32)candidate << 3u) + 1u) < 2u) {
        choice = candidate;
    }
    printf((const char *)psx_addr(0x8004C554u, 11u), choice);
    return choice;
}

sint32 sub_80028088(void)
{
    uint32 state;
    sint32 choice;
    uint32 ordinal = 0;
    uint32 destination = 0x80188F7Cu;
    uint32 entry;
    uint32 size;
    uint32 expected;
    FUNCTION_MARKER(0x80028088, "GTOS.EXE");
    state = r_u32(0x80078588u);
    sub_80017C1C();
    if (!r_s8(state)) {
        return 0;
    }
    sub_800148C8();
    choice = sub_8002272C(state + 2u);
    if (choice == -1) {
        return 0;
    }
    if (choice == -2) {
        sub_8001409C(2u);
        return 1;
    }
    if (choice == 64) {
        sub_8001409C(4u);
        return 1;
    }
    sub_8001409C(5u);
    for (;;) {
        sint32 block = sub_80013A40(0x8009E77Cu, (uint32)choice, (sint32)ordinal);
        uint32 source;
        uint32 offset;
        printf((const char *)psx_addr(0x8004C73Cu, 4u), block);
        if (block < 0) {
            break;
        }
        source = 0x8009E97Cu + ((uint32)block << 7u) + 0x1580u;
        for (offset = 0; offset < 128u; offset += 16u) {
            uint32 first = r_u32(source + offset);
            uint32 second = r_u32(source + offset + 4u);
            uint32 third = r_u32(source + offset + 8u);
            uint32 fourth = r_u32(source + offset + 12u);
            w_u32(destination + offset, first);
            w_u32(destination + offset + 4u, second);
            w_u32(destination + offset + 8u, third);
            w_u32(destination + offset + 12u, fourth);
        }
        destination += 128u;
        ++ordinal;
    }
    entry = 0x8009E97Cu + 52u * (uint32)choice;
    size = (uint32)r_u16(entry + 42u) << 7u;
    expected = r_u32(entry + 56u);
    if (gtend_data_checksum(0x80188F7Cu, size) != expected) {
        printf((const char *)psx_addr(0x8004C740u, 16u));
        return 0;
    }
    sub_80010E78(0x80188F7Cu);
    sub_80013C00(0x8004E964u);
    return 3;
}
