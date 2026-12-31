#include "game_temp.h"
#include "game_startup.h"
#include "psx.h"
#include "game_spu_access.h"
#include "psx_spu.h"
#include "batch.h"
#include <setjmp.h>

static jmp_buf gt_native_exec_return;
static uint32 gt_native_exec_argc, gt_native_exec_argv;
static uint32 gt_native_exec_header, gt_native_exec_entry, gt_native_exec_stack;

void gt_native_exec_prepare(uint32 header)
{
    gt_native_exec_header = header;
}

static sint32 gt_native_exec(void *context, uint32 entry, uint32 argc, uint32 argv)
{
    if ((entry != 0x80063CE4 && entry != 0x8004CF4C && entry != 0x80045E80) || argc != 1 || argv != 0 || !gt_native_exec_header || r_u32(gt_native_exec_header) != entry)
    {
        gt_draft_failure("native overlay entry", entry);
    }
    gt_temp_require_empty();
    gt_native_exec_argc = argc;
    gt_native_exec_argv = argv;
    gt_native_exec_entry = entry;
    gt_native_exec_stack = r_u32(gt_native_exec_header + 0x20) + r_u32(gt_native_exec_header + 0x24);
    gt_native_exec_header = 0;
    if (gt_native_exec_stack < 0x80010000 || gt_native_exec_stack > 0x80200000 || (gt_native_exec_stack & 7))
    {
        gt_draft_failure("native overlay stack", gt_native_exec_stack);
    }
    /* the outgoing image's guest transfer slots must not survive its replacement */
    if (SpuIsTransferCompleted(1) != 1 || !spu_bind_transfer(NULL))
    {
        gt_draft_failure("native overlay SPU transfer", entry);
    }
    /* the old image's addressable locals end at this handoff */
    gt_local_stack_reset();
    gtos_local_stack_reset();
    gtmenu_local_stack_reset();
    longjmp(gt_native_exec_return, 1);
}

/* Original PsyQ graph type storage */
const uint32 xport_gpu_graph_type_address = 0x800B24B4u;

void gtmain_restore_loader_context(GTMainStartupState *state)
{
    state->return_address = r_u32(0x8008F1DCu);
    state->stack_pointer = r_u32(0x8008F1D8u);
    state->saved0 = r_u32(0x8008F1E0u);
    state->saved1 = r_u32(0x8008F1E4u);
    state->saved2 = r_u32(0x8008F1E8u);
    state->saved3 = r_u32(0x8008F1ECu);
    state->saved4 = r_u32(0x8008F1F0u);
    state->saved5 = r_u32(0x8008F1F4u);
    state->saved6 = r_u32(0x8008F1F8u);
    state->saved7 = r_u32(0x8008F1FCu);
    state->result = state->argument0;
}

void gtmain_startup(GTMainStartupState *state)
{
    FUNCTION_MARKER(0x80010000u, "GTMAIN.EXE");
    w_u32(0x8008F1E0u, state->saved0);
    w_u32(0x8008F1E4u, state->saved1);
    w_u32(0x8008F1E8u, state->saved2);
    w_u32(0x8008F1ECu, state->saved3);
    w_u32(0x8008F1F0u, state->saved4);
    w_u32(0x8008F1F4u, state->saved5);
    w_u32(0x8008F1F8u, state->saved6);
    w_u32(0x8008F1FCu, state->saved7);
    state->result = r_u32(0x800B1AA4u);
    state->assembler_temporary = 0x80090000u;
    w_u32(0x8008F1D8u, state->stack_pointer);
    if (state->result != 0u)
        state->stack_pointer = state->result;
    w_u32(0x8008F1DCu, state->return_address);

    state->stack_pointer -= 0x20u;
    w_u32(state->stack_pointer + 0x10u, state->saved0);
    state->saved0 = state->argument0;
    w_u32(state->stack_pointer + 0x14u, state->saved1);
    state->saved1 = state->argument1;
    state->argument0 = 0x801FB724u;
    w_u32(0x8008F204u, 0x8008B848u - 0x80010000u);
    w_u32(0x8008F20Cu, 0x800B38F4u - 0x8008F1E0u);
    w_u32(0x8008F214u, state->argument0 - 0x800B38F4u);
    state->secondary_result = 0x800B38F4u;
    state->result = state->argument0 < state->secondary_result;
    w_u32(state->stack_pointer + 0x18u, state->return_address);
    w_u32(0x8008F218u, state->saved0);
    w_u32(0x8008F21Cu, state->saved1);
    if (state->result == 0u)
    {
        do
        {
            state->argument0 -= 4u;
            state->result = state->argument0 < state->secondary_result;
            w_u32(state->argument0, 0u);
        } while (state->result == 0u);
    }

    state->return_address = 0x8001012Cu;
    gtmain_8007BC84(state);
    state->argument0 = state->saved0;
    state->return_address = 0x80010138u;
    state->argument1 = state->saved1;
    gtmain_80019EC0(state);
    state->return_address = 0x80010140u;
    state->argument0 = state->result;
    gtmain_80082928(state);
    state->return_address = r_u32(state->stack_pointer + 0x18u);
    state->saved1 = r_u32(state->stack_pointer + 0x14u);
    state->saved0 = r_u32(state->stack_pointer + 0x10u);
    state->stack_pointer += 0x20u;
}

void xport_main(void)
{
    gt_native_spu_bind_mmio();
    psx_bios_bind_native_exec(gt_native_exec, NULL);
    if (setjmp(gt_native_exec_return) == 0)
    {
        gtmain_native_main();
    }
    else if (gt_native_exec_entry == 0x80045E80)
    {
        (void)gtos_native_run(gt_native_exec_argc, gt_native_exec_argv, gt_native_exec_stack);
    }
    else if (gt_native_exec_entry == 0x8004CF4C)
    {
        gtmenu_native_run(gt_native_exec_argc, gt_native_exec_argv, gt_native_exec_stack);
    }
    else
    {
        gtmain_native_run(gt_native_exec_argc, gt_native_exec_argv);
    }
}
