#include "batch.h"

static void gtos_frame_dispatch(uint32 callback)
{
    switch (callback) {
    case 0x8001060C: (void)sub_8001060C(); break;
    case 0x8001064C: (void)sub_8001064C(); break;
    case 0x80010668: (void)sub_80010668(); break;
    case 0x80010680: (void)sub_80010680(); break;
    case 0x80011494: (void)sub_80011494(); break;
    case 0x800114DC: (void)sub_800114DC(); break;
    case 0x80011634: (void)sub_80011634(); break;
    case 0x80014134: (void)sub_80014134(); break;
    case 0x80014414: (void)sub_80014414(); break;
    case 0x8001429C: (void)sub_8001429C(); break;
    case 0x800146B4: (void)sub_800146B4(); break;
    default: gt_draft_failure("GTOS frame callback identity", callback);
    }
}

static sint32 gtos_frame_status(uint32 callback)
{
    switch (callback) {
    case 0x80010668: return (sint32)sub_80010668();
    case 0x80011634: return (sint32)sub_80011634();
    case 0x8001429C: return (sint32)sub_8001429C();
    default: gt_draft_failure("GTOS frame status identity", callback);
    }
}

static void scus_frame_dispatch(uint32 callback)
{
    switch (callback) {
    case 0x800108D8: (void)sub_800108D8(); break;
    case 0x8001095C: (void)sub_8001095C(); break;
    case 0x800109D4: (void)sub_800109D4(); break;
    case 0x80010A18: (void)sub_80010A18_scus(); break;
    default: gt_draft_failure("SCUS frame callback identity", callback);
    }
}

static sint32 scus_frame_status(uint32 callback)
{
    if (callback != 0x800109D4) {
        gt_draft_failure("SCUS frame status identity", callback);
    }
    return (sint32)sub_800109D4();
}

static void gtos_frame_remove(uint32 node)
{
    (void)sub_8003AE34(node);
}

static void gtos_frame_prepare(void)
{
    (void)sub_8002F40C(0);
}

static void scus_frame_prepare(void)
{
    (void)sub_80011D1C(0);
}

static void gtos_frame_swap(void)
{
    sub_8002F438(0);
}

static void scus_frame_swap(void)
{
    sub_80011D48(0);
}

static void gtos_frame_submit(void)
{
    sub_8002F4C0(1);
}

static void scus_frame_submit(void)
{
    sub_80011DD0(1);
}

static const GT_FRAME_RUN_PROFILE gtos_frame_profile = {
    0x80079F08, 0x80079F04, 0x80079F00, 0x80079F0C, 0x8007A144,
    0x8002A474, 0x8002A47C, 0x8002A4CC,
    gtos_local_stack_push, gtos_local_stack_pop,
    sub_8003A8F8, gtos_frame_remove,
    sub_8002F3E4, gtos_frame_prepare, gtos_frame_swap, gtos_frame_submit,
    gtos_frame_dispatch, gtos_frame_status
};

static const GT_FRAME_RUN_PROFILE scus_frame_profile = {
    0x800A368C, 0x800A3688, 0x800A3684, 0x800A3690, 0x800A37D4,
    0x80011548, 0x80011550, 0x800115A0,
    scus_local_stack_push, scus_local_stack_pop,
    sub_80013340, sub_800133CC,
    sub_80011CF4, scus_frame_prepare, scus_frame_swap, scus_frame_submit,
    scus_frame_dispatch, scus_frame_status
};

sint32 sub_8002A4CC(uint32 descriptor)
{
    FUNCTION_MARKER(0x8002A4CC, "GTOS.EXE");
    return gt_frame_run_with(descriptor, &gtos_frame_profile);
}

sint32 sub_800115A0(uint32 descriptor)
{
    FUNCTION_MARKER(0x800115A0, "SCUS_941.94");
    return gt_frame_run_with(descriptor, &scus_frame_profile);
}
