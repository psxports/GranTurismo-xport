#include "batch.h"

uint32 sub_800282A8(uint32 ordering, sint32 x, sint32 y, uint32 framebuffer, sint32 intensity)
{
    sint32 half;
    FUNCTION_MARKER(0x800282A8, "GTOS.EXE");
    sub_80021DB4(ordering, x, y, framebuffer, intensity, 3, 0u);
    half = intensity >> 1;
    sub_80018080(ordering + 8000u, (uint32)x, (uint32)y,
        (uint32)half, (uint32)half, (uint32)half);
    return 0;
}
