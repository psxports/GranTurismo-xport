#include "batch.h"

uint32 sub_80018A30(void)
{
    FUNCTION_MARKER(0x80018A30, "GTEND.EXE");
    w_u32(0x8004084Cu, 0x80018A64u);
    w_u32(0x80040850u, 0x80018E78u);
    w_u32(0x80040854u, 0x80018B38u);
    return 0x80018B38u;
}
