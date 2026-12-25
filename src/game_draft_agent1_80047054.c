#include "batch.h"

uint32 gtmain_menu_saved_entry_commit(uint32 owner, sint32 index)
{
    uint32 entry, source;
    FUNCTION_MARKER(0x80047054, "GTMAIN.EXE");
    entry = owner + 512 + 116 * (uint32)index;
    source = r_u32(0x800BEA64);
    gt_settings_payload_copy96(entry + 18, source);
    gtmain_string_copy(entry, 0x800B5394);
    w_u16(entry + 114, 1);
    return 1;
}
