#include "game_runtime_finalize.h"
#include "game_first2_registry.h"

static uint32 runtime_destructor(uint32 token)
{
    /* TODO Dispatch the real native destructor and preserve its result */
    gt_draft_failure("Native runtime destructor token adapter", token);
}
static const GT_RUNTIME_DESTRUCTOR_PROFILE gtmain_runtime_destructor_profile = {
    0x801FB710, runtime_destructor
};

/* Original: GTMAIN.EXE:sub_800829B0. */
uint32 gtmain_runtime_destructors(void)
{
    FUNCTION_MARKER(0x800829B0, "GTMAIN.EXE");
    return gt_runtime_destructors(&gtmain_runtime_destructor_profile);
}

uint32 gt_runtime_destructors(const GT_RUNTIME_DESTRUCTOR_PROFILE *profile)
{
    uint32 count = r_u32(profile->table), result, cursor;
    if (count == 0xFFFFFFFFu) {
        count = 0;
        if (r_u32(profile->table + 4)) {
            cursor = profile->table + 4;
            do { cursor += 4u; ++count; } while (r_u32(cursor));
        }
    }
    result = count * 4u;
    if (count) {
        cursor = profile->table + result;
        do {
            uint32 token = r_u32(cursor); cursor -= 4u; --count;
            result = profile->invoke(token);
        } while (count);
    }
    return result;
}
/* Original: GTMAIN.EXE:sub_80082A4C. */
uint32 gtmain_runtime_finalize(void)
{
    FUNCTION_MARKER(0x80082A4C, "GTMAIN.EXE");
    return gt_runtime_finalize(0x800B5F3C, gtmain_runtime_destructors);
}

uint32 gt_runtime_finalize(uint32 guard, uint32 (*destroy)(void))
{
    uint32 result = r_u32(guard);
    if (!result) { w_u32(guard, 1); return destroy(); }
    return result;
}
