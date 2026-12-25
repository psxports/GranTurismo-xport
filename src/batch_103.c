#include "batch.h"

sint32 sub_80010B98(uint32 context)
{
    uint32 words[3], group, source, destination, count, index, word, base, lane, shift, bytes;
    sint32 tail = 0, last, next;
    FUNCTION_MARKER(0x80010B98, "SCUS_941.94");
    if (r_u8(context))
        return 1;
    w_u8(context, 1);
    for (group = 0; group < 3; ++group) {
        if (!group) {
            source = 0x80036208;
            destination = context + 1;
            count = 2;
        } else if (group == 1) {
            source = 0x80036214;
            destination = context + 10;
            count = 4;
        } else {
            source = 0x80036224;
            destination = context + 26;
            count = 3;
        }
        words[0] = r_u32(source);
        words[1] = r_u32(source + 4);
        if (!group)
            tail = r_s8(source + 8);
        else
            words[2] = r_u32(source + 8);
        for (index = 0; index < count; ++index) {
            word = index == 3 ? r_u32(source + 12) : words[index];
            base = (destination + 3) & ~3u;
            bytes = ((destination + 3) & 3) + 1;
            shift = (4 - bytes) * 8;
            for (lane = 0; lane < bytes; ++lane)
                w_u8(base + lane, word >> (shift + lane * 8));
            base = destination & ~3u;
            bytes = destination & 3;
            for (lane = bytes; lane < 4; ++lane)
                w_u8(base + lane, word >> ((lane - bytes) * 8));
            destination += 4;
        }
        if (!group)
            w_u8(context + 9, tail);
    }
    tail = r_s8(0x80036230);
    last = r_s8(0x80036231);
    next = r_s8(0x80036232);
    w_u8(context + 38, tail);
    w_u8(context + 39, last);
    w_u8(context + 40, next);
    return tail;
}
