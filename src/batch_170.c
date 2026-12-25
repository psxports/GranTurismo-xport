#include "batch.h"

void sub_80019330(uint32 state)
{
    sint32 first, second;
    uint32 exit_requested = 0;
    FUNCTION_MARKER(0x80019330, "GTMENU.EXE");
    /* the native load finishes synchronously without BIOS card event polling */
    sub_800190C8(state);
    first = r_s16(state + 28);
    if (first == 4) exit_requested = 1;
    else if (first < 0 || first > 5) return;
    second = r_s16(state + 30);
    if (second == 4) exit_requested = 1;
    else if (second < 0 || second > 5) return;
    if (exit_requested) sub_80019C18();
    if (r_u32(state + 28) == 0x00030003) {
        w_u16(state + 28, 5);
        w_u16(state + 30, 5);
        w_u16(state + 2, 0);
    }
}
