#include "batch.h"
#include "game_sound_bank_load.h"

uint32 gt_sound_bank_load(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section, const GT_SOUND_BANK_PROFILE *profile)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 path, directory, buffer, empty_result, result;
    uint32 sample_address, sample_source, sample_bytes;
    /* original fourth argument is unused */
    frame = profile->push(0x820, profile->owner);
    path = profile->path();
    directory = profile->table(path, frame.address + 0x818, frame.address + 0x18, 0x800);
    buffer = profile->section(path, directory, r_u32(frame.address + 0x818), section, workspace, 0);
    gtend_memory_copy(destination, buffer, r_u32(buffer + 20));
    gtend_sound_instrument_relocate(buffer, spu_address);
    empty_result = gtend_sound_instrument_relocate(destination, spu_address);
    sample_address = r_u32(destination + 12);
    sample_source = r_u32(buffer + 20);
    sample_bytes = r_u32(buffer + 16);
    result = profile->upload(sample_address, sample_source, sample_bytes, empty_result);
    profile->pop(frame);
    return result;
}

static const GT_SOUND_BANK_PROFILE gtos_sound_bank_profile = {gtos_local_stack_push, gtos_local_stack_pop, sub_8002FCAC, sub_8002B720, sub_8002B85C, sub_8003D600, 0x8002AE80};

uint32 sub_8002AE80(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section)
{
    FUNCTION_MARKER(0x8002AE80, "GTOS.EXE");
    return gt_sound_bank_load(destination, spu_address, workspace, capacity, section, &gtos_sound_bank_profile);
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
