#include "batch.h"

uint32 sub_80041888(uint32 state)
{
    uint32 physical, present = 0;
    FUNCTION_MARKER(0x80041888, "GTMENU.EXE");
    for (physical = 0; physical < 2; ++physical) {
        uint32 packet = 0x800A8740 + physical * 64;
        uint32 port = physical * 16, slot = physical * 4;
        w_u8(state + physical * 8 + 16, 0);
        if (r_u8(packet)) continue;
        present |= 1u << (physical + 8);
        if ((r_u8(packet + 1) & 0xF0) == 0x80) {
            uint32 tap;
            present |= 1u << (physical + 10);
            for (tap = 0; tap < 4; ++tap)
                present |= sub_8004172C(state, port + tap, slot + tap);
        } else {
            present |= sub_8004172C(state, port, slot);
        }
    }
    return present;
}

uint32 sub_80041104(void)
{
    uint32 present, previous, changed, slot;
    FUNCTION_MARKER(0x80041104, "GTMENU.EXE");
    gtmenu_memory_copy(0x800A8740, 0x800A86C0, 128);
    gtmenu_memory_fill(0x800A8820, 0, 16);
    present = sub_80041888(0x800A87D0);
    previous = r_u32(0x800A87D0);
    w_u32(0x800A87D0, present);
    changed = previous ^ present;
    w_u32(0x800A87D4, changed);
    for (slot = 0; slot < 8; ++slot) {
        uint32 type = 0;
        if (present & (1u << slot)) {
            uint32 count_address;
            type = r_u8(gtmenu_controller_packet(slot) + 1);
            count_address = 0x800A8820 + (type >> 4);
            w_u8(count_address, r_u8(count_address) + 1);
        }
        w_u8(0x800A87D8 + slot, type);
    }
    return changed;
}
