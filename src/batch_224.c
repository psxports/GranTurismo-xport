#include "batch.h"
#include "game_sound_bank_load.h"

static const GT_SOUND_BANK_PROFILE gtend_sound_bank_profile = {
    gtend_local_stack_push, gtend_local_stack_pop, gtend_sound_path,
    gtend_archive_table_load_native, gtend_archive_section_load_native,
    gtend_sound_sample_upload, 0x80011F94
};

uint32 sub_80011F94(uint32 destination, uint32 spu_address, uint32 workspace, uint32 capacity, uint32 section)
{
    FUNCTION_MARKER(0x80011F94, "GTEND.EXE");
    return gt_sound_bank_load(destination, spu_address, workspace, capacity, section, &gtend_sound_bank_profile);
}
