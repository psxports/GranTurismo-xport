#include "batch.h"

uint32 sub_80014798(uint32 ordering, sint32 x, sint32 y, uint32 text)
{
    uint32 character, position = x, vertical = (uint32)y << 16;
    GT_LOCAL_STACK_FRAME frame;
    FUNCTION_MARKER(0x80014798, "GTOS.EXE");
    if (r_s8(0x8004DC71) != 1) return 1;
    frame = gtos_local_stack_push(0x40, 0x80014798);
    w_u8(frame.address + 0x19, 0);
    character = r_u8(text);
    if (!character) {
        gtos_local_stack_pop(frame);
        return 1;
    }
    do {
        if ((((character ^ 0xA0) - 0x20) & 255) < 64) {
            uint32 xy = (position & 0xFFFF) | vertical;
            uint32 low;
            position += 12;
            low = r_u8(text + 1);
            text += 2;
            sub_8002BE24(0x801A9F7C, (character << 8) | low,
                ordering, xy, 0x000C000C);
        } else {
            w_u8(frame.address + 0x18, character);
            sub_8001F16C(ordering, (sint32)position, (sint32)((uint32)y + 2),
                frame.address + 0x18, 0);
            position += 8;
            ++text;
        }
        character = r_u8(text);
    } while (character);
    gtos_local_stack_pop(frame);
    return 0xA0;
}
