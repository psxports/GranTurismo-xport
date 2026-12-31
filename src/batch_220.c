#include "batch.h"

void gt_loader_restore(GTMainStartupState *state, uint32 saved)
{
    state->return_address = r_u32((saved - 4));
    state->stack_pointer = r_u32((saved - 8));
    state->saved0 = r_u32(saved);
    state->saved1 = r_u32((saved + 4));
    state->saved2 = r_u32((saved + 8));
    state->saved3 = r_u32((saved + 12));
    state->saved4 = r_u32((saved + 16));
    state->saved5 = r_u32((saved + 20));
    state->saved6 = r_u32((saved + 24));
    state->saved7 = r_u32((saved + 28));
    state->result = state->argument0;
}

void sub_80010000(GTMainStartupState *state)
{
    FUNCTION_MARKER(0x80010000, "GTOS.EXE");
    gt_loader_prepare(state, 0x8004D92C, 0x8004B2E0, 0x8004D930, 0x800756C4, 0x801B56C4);
    sub_80040CE0();
    /* main ignores argc and argv and enters the original nonreturning menu loop */
    sub_8001022C();
}

void gt_loader_prepare(GTMainStartupState *state, uint32 saved, uint32 text_end, uint32 data_reference, uint32 bss_start, uint32 bss_end)
{
    uint32 clear_address;

    /* retain the persistent loader return context, not native stack spills */
    w_u32(saved, state->saved0);
    w_u32((saved + 4), state->saved1);
    w_u32((saved + 8), state->saved2);
    w_u32((saved + 12), state->saved3);
    w_u32((saved + 16), state->saved4);
    w_u32((saved + 20), state->saved5);
    w_u32((saved + 24), state->saved6);
    w_u32((saved + 28), state->saved7);
    w_u32((saved - 8), state->stack_pointer);
    w_u32((saved - 4), state->return_address);
    w_u32((saved + 36), text_end - 0x80010000u);
    w_u32((saved + 44), bss_start - data_reference);
    w_u32((saved + 52), bss_end - bss_start);
    w_u32((saved + 56), state->argument0);
    w_u32((saved + 60), state->argument1);
    clear_address = bss_end;
    do {
        clear_address -= 4;
        w_u32(clear_address, 0);
    } while (clear_address >= bss_start);
}
