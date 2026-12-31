#include "batch.h"
#include "game_runtime_finalize.h"

static const GT_RUNTIME_DESTRUCTOR_PROFILE gtend_runtime_destructor_profile = {
    0x80059830, gtend_runtime_destructor_invoke
};
static const GT_RUNTIME_DESTRUCTOR_PROFILE gtmenu_runtime_destructor_profile = {
    0x800A8838, gtmenu_runtime_destructor_invoke
};
static const GT_RUNTIME_DESTRUCTOR_PROFILE gtos_runtime_destructor_profile = {
    0x801B16B0, gtos_runtime_destructor_invoke
};
static const GT_RUNTIME_DESTRUCTOR_PROFILE scus_runtime_destructor_profile = {
    0x800A42D8, scus_runtime_destructor_invoke
};

uint32 sub_8001D100(sint32 status)
{
    FUNCTION_MARKER(0x8001D100, "GTEND.EXE");
    return gt_runtime_exit(status, sub_8001D130);
}

uint32 sub_8004499C(sint32 status)
{
    FUNCTION_MARKER(0x8004499C, "GTMENU.EXE");
    return gt_runtime_exit(status, sub_800449CC);
}

uint32 sub_80040B80(sint32 status)
{
    FUNCTION_MARKER(0x80040B80, "GTOS.EXE");
    return gt_runtime_exit(status, sub_80040BB0);
}

uint32 sub_80016020(sint32 status)
{
    FUNCTION_MARKER(0x80016020, "SCUS_941.94");
    return gt_runtime_exit(status, sub_80016050);
}

uint32 sub_8001D130(void)
{
    FUNCTION_MARKER(0x8001D130, "GTEND.EXE");
    return gt_runtime_finalizers(0x8005983C, gtend_runtime_finalizer_invoke);
}

uint32 sub_800449CC(void)
{
    FUNCTION_MARKER(0x800449CC, "GTMENU.EXE");
    return gt_runtime_finalizers(0x800A8844, gtmenu_runtime_finalizer_invoke);
}

uint32 sub_80040BB0(void)
{
    FUNCTION_MARKER(0x80040BB0, "GTOS.EXE");
    return gt_runtime_finalizers(0x801B16BC, gtos_runtime_finalizer_invoke);
}

uint32 sub_80016050(void)
{
    FUNCTION_MARKER(0x80016050, "SCUS_941.94");
    return gt_runtime_finalizers(0x800A42E4, scus_runtime_finalizer_invoke);
}

uint32 sub_8001D188(void)
{
    FUNCTION_MARKER(0x8001D188, "GTEND.EXE");
    return gt_runtime_destructors(&gtend_runtime_destructor_profile);
}

uint32 sub_80044A24(void)
{
    FUNCTION_MARKER(0x80044A24, "GTMENU.EXE");
    return gt_runtime_destructors(&gtmenu_runtime_destructor_profile);
}

uint32 sub_80040C08(void)
{
    FUNCTION_MARKER(0x80040C08, "GTOS.EXE");
    return gt_runtime_destructors(&gtos_runtime_destructor_profile);
}

uint32 sub_800160A8(void)
{
    FUNCTION_MARKER(0x800160A8, "SCUS_941.94");
    return gt_runtime_destructors(&scus_runtime_destructor_profile);
}
