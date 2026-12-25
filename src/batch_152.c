#include "batch.h"

void sub_80018BC4(uint32 state, uint32 column, uint32 ordering)
{
    sint32 selected, phase;
    FUNCTION_MARKER(0x80018BC4, "GTMENU.EXE");
    if (column) return;
    selected = r_s16(state + 2);
    phase = r_s16(state + 0x56B4);
    gtmenu_two_choices_draw(selected, ordering, 0x800583E4,
        0x800583EC, 0x800A70DE, 0x800A70D6, phase);
}

void sub_80018C18(uint32 state, uint32 column, uint32 ordering, uint32 steady)
{
    sint32 selected;
    uint32 phase = 0;
    FUNCTION_MARKER(0x80018C18, "GTMENU.EXE");
    selected = r_s16(state + column * 2 + 12);
    if (!steady) phase = r_s16(state + 0x56B4);
    gtmenu_two_choices_draw(selected, ordering, 0x800583F4 + column * 8,
        0x80058404 + column * 8, 0x800A70E7, 0x800A70F4, phase);
}
