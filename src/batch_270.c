#include "batch.h"

void gtmenu_restore_loader_context(GTMainStartupState *state)
{
    gt_loader_restore(state, 0x800566B4u);
}

void scus_restore_loader_context(GTMainStartupState *state)
{
    gt_loader_restore(state, 0x8001E9C4u);
}

void sub_80010000_gtmenu(GTMainStartupState *state)
{
    uint32 result;
    FUNCTION_MARKER(0x80010000u, "GTMENU.EXE");
    gt_loader_prepare(state, 0x800566B4u, 0x8004F850u, 0x800566B0u,
        0x8007D234u, 0x800ACA00u);
    (void)sub_8004515C();
    result = sub_800103AC();
    state->result = sub_8004499C((sint32)result);
}

void sub_80010000_scus(GTMainStartupState *state)
{
    uint32 result;
    FUNCTION_MARKER(0x80010000u, "SCUS_941.94");
    gt_loader_prepare(state, 0x8001E9C4u, 0x8001E2F0u, 0x8001E9C0u,
        0x80037CD4u, 0x800A84A0u);
    (void)sub_80016180();
    result = sub_800102DC();
    state->result = sub_80016020((sint32)result);
}
