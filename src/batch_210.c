#include "batch.h"

sint32 sub_80011EBC(uint32 image, uint32 stack_base)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 offset, source, destination;
    sint32 remaining, result;

    FUNCTION_MARKER(0x80011EBC, "GTEND.EXE");
    frame = gtend_local_stack_push(0x88, 0x80011EBC);
    for (offset = 0; offset < 0x88; offset += 4) {
        uint32 word = r_u32(image + offset);
        w_u32(frame.address + offset, word);
    }
    remaining = r_s32(frame.address + 0x1C);
    destination = r_u32(frame.address + 0x18);
    source = image + 0x800;
    while (remaining > 0) {
        uint32 word = r_u32(source);
        source += 4;
        remaining -= 4;
        w_u32(destination, word);
        destination += 4;
    }
    w_u32(frame.address + 0x30, stack_base);
    w_u32(frame.address + 0x34, 0);
    result = Exec(frame.address + 0x10, 1, 0);
    gtend_local_stack_pop(frame);
    return result;
}
