#include "batch.h"

uint32 sub_80016EC8(uint32 enabled, uint32 unchanged_result)
{
    FUNCTION_MARKER(0x80016EC8, "GTEND.EXE");
    if (enabled != 0) {
        return gtend_sound_silence();
    }
    return unchanged_result;
}
