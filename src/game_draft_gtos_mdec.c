#include "game_temp.h"
#include "game_draft_registry.h"
#include "batch.h"
#include "psx_press.h"

void gtos_mdec_reset(uint32 mode)
{
    if (mode > 1u) {
        gt_draft_unresolved_call(0x80042500u, mode, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        return;
    }
    if (!mode) ResetCallback();
    DecDCTReset(mode);
}

void gtos_mdec_image(uint32 input, uint32 width, uint32 height, sint32 x, sint32 y)
{
    uint32 column, columns = (width + 15u) >> 4u;
    uint32 rows = (height + 15u) & ~15u;
    uint32 words, required = 12 * rows;
    uint32 *strip = gt_temp_acquire(12288);
    PSX_RECT rect;
    DecDCTCallback input_callback, output_callback;
    if (rows > 256u || !rows || !columns)
        gt_draft_unresolved_call(0x8002F7FCu, width, height, 0u, 0u, 0u, 0u, 0u, 0u);
    if (DecDCTinSync(0) < 0 || DecDCToutSync(0) < 0)
        gt_draft_failure("GTOS native MDEC synchronization", 0x80042500);
    input_callback = DecDCTinCallback(0);
    output_callback = DecDCToutCallback(0);
    gtos_mdec_reset(1u);
    words = r_u16(input);
    DecDCTin((uint32 *)psx_addr(input, 4 + words * 4), 1);
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = 24;
    rect.h = (sint16)rows;
    /* drain each vertical macroblock column through the shared SDK owner */
    for (column = 0u; column < columns; ++column) {
        DecDCTout(strip, required);
        if (DecDCToutSync(0) < 0)
            gt_draft_failure("GTOS native MDEC output", 0x800426E0);
        if (LoadImagePSX(&rect, strip) < 0)
            gt_draft_unresolved_call(0x80046838u, column, rows, 0u, 0u, 0u, 0u, 0u, 0u);
        DrawSync(0);
        rect.x += 24;
    }
    gt_temp_release(strip);
    DecDCTinCallback(input_callback);
    DecDCToutCallback(output_callback);
}

void gtos_mdec_frame(uint32 input, uint32 width, uint32 height, sint32 x, sint32 y)
{
    gtos_mdec_image(input, width, height, (3 * x) >> 1, y);
    w_u16(0x8004D9BCu, r_u16(0x8004D9BCu) + 1u);
}
