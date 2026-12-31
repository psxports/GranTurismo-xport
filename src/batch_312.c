#include "batch.h"

uint32 sub_800117D8(uint32 destination, sint32 count)
{
    FUNCTION_MARKER(0x800117D8, "SCUS_941.94");
    return gt_playlist_shuffle(destination, count, scus_local_stack_push,
        scus_local_stack_pop, 0x800117D8);
}
