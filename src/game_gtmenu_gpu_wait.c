#include "batch.h"

uint32 gtmenu_gpu_wait(sint32 mode)
{
    uint32 table;
    if (r_u8(0x8007BDF6u) >= 2u) {
        if (r_u32(0x8007BDF0u) != 0x8004F7C0u) {
            gt_draft_failure("GTMENU GPU wait diagnostic callback", 0x8004AD9Cu);
        }
        (void)gtmenu_debug_integer(0x80056474u, mode);
    }
    table = r_u32(0x8007BDECu);
    if (r_u32(table + 60u) != 0x8004D1ACu) {
        gt_draft_failure("GTMENU GPU wait driver callback", 0x8004AD9Cu);
    }
    return sub_8004D1AC(mode);
}
