#include "batch.h"
#include <string.h>

uint32 sub_80013BC0(uint32 name)
{
    FUNCTION_MARKER(0x80013BC0, "GTOS.EXE");
    if (!strncmp((const char *)psx_addr(name, 7), (const char *)psx_addr(0x8004B954, 7), 7))
        return name + 7;
    return name;
}

sint32 sub_80013F2C(sint32 channel, sint32 intensity)
{
    uint32 phase, offset, product;
    FUNCTION_MARKER(0x80013F2C, "GTOS.EXE");
    phase = (uint32)r_s8(0x8004DC70);
    offset = channel == 0 ? 0 : channel == 1 ? 1 : 2;
    product = (uint32)intensity * r_u8(0x8004DC30 + phase * 3 + offset);
    return (sint32)product / 255;
}

sint32 sub_80013FCC(uint16 buttons, sint32 selection, sint32 count, uint32 decrement_mask, uint32 increment_mask, sint32 sound, uint32 wrap)
{
    FUNCTION_MARKER(0x80013FCC, "GTOS.EXE");
    if (buttons & decrement_mask) {
        if (sound >= 0) sub_8001409C(sound);
        selection = (sint32)((uint32)selection - 1);
        if (selection < 0) {
            selection = 0;
            if (wrap) selection = (sint32)((uint32)count - 1);
        }
    }
    if (buttons & increment_mask) {
        if (sound >= 0) sub_8001409C(sound);
        selection = (sint32)((uint32)selection + 1);
        if (selection >= count) {
            selection = 0;
            if (!wrap) selection = (sint32)((uint32)count - 1);
        }
    }
    return selection;
}
