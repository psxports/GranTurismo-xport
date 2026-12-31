#include "batch.h"
#include "game_display_mask.h"

/* original GTEND.EXE:80012C10 */
void gtend_80012c10(uint32 mode)
{
    FUNCTION_MARKER(0x80012C10, "GTEND.EXE");
    gt_display_mask_set(mode, 0x80058C60);
}
