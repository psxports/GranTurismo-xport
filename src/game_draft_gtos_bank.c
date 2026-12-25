#include "batch.h"
#include "game_local_stack.h"

uint32 sub_8002AE80(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 path, directory, buffer, empty_result, result;
    FUNCTION_MARKER(0x8002AE80, "GTOS.EXE");
    /* original fourth argument is unused */
    (void)capacity;
    frame = gtos_local_stack_push(0x820, 0x8002AE80);
    path = sub_8002FCAC();
    directory = sub_8002B720(path, frame.address + 0x818, frame.address + 0x18, 0x800);
    buffer = sub_8002B85C(path, directory, r_u32(frame.address + 0x818), section, workspace, 0);
    gtend_memory_copy(destination, buffer, r_u32(buffer + 20));
    gtend_sound_instrument_relocate(buffer, spu_address);
    empty_result = gtend_sound_instrument_relocate(destination, spu_address);
    result = sub_8003D600(r_u32(destination + 12), r_u32(buffer + 20), r_u32(buffer + 16), empty_result);
    gtos_local_stack_pop(frame);
    return result;
}

void gtos_sound_bank_load(void)
{
    sub_8002AE80(0x800757A8, 0x1010, 0x801716AC, 2048, 0);
}

void gtos_arcade_sound_bank_load(void)
{
    sub_8002AE80(0x8009777C, 0x2C800, 0x8009E77C, 4096, 2);
    w_u32(0x80075FE4, 0x8009777C);
}
