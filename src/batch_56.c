#include "batch.h"
#include "game_local_stack.h"
#include "psx_press.h"

static uint32 *gtos_title_strip_span(uint32 address, uint32 words)
{
    if (!words || words > 0x1680)
        gt_draft_failure("GTOS title MDEC strip extent", 0x800110D4);
    return (uint32 *)psx_addr(address, words * 4);
}

void sub_80011044(void)
{
    uint32 buffer, column, remaining, words;
    FUNCTION_MARKER(0x80011044, "GTOS.EXE");
    buffer = r_u32(0x80075FA8);
    LoadImagePSX((PSX_RECT *)psx_addr(0x80075FB8, 8),
        (uint32 *)psx_addr(buffer, 0x5A00));
    column = r_u16(0x80075FB8);
    w_u16(0x80075FB8, column + 24);
    DrawSync(0);
    remaining = r_u32(0x80075FB0);
    w_u32(0x80075FB0, remaining - 1);
    remaining = r_u32(0x80075FB0);
    if (remaining) {
        buffer = r_u32(0x80075FA8);
        words = r_u32(0x80075FAC);
        DecDCTout(gtos_title_strip_span(buffer, words), words);
    }
}

void sub_800110D4(uint32 image, const PSX_RECT *rectangle)
{
    GT_LOCAL_STACK_FRAME frame;
    uint32 aligned_height, words, buffer, input_words;
    sint32 height, columns, y, last_height;
    FUNCTION_MARKER(0x800110D4, "GTOS.EXE");
    frame = gtos_local_stack_push(0x5A18, 0x800110D4);
    height = rectangle->h;
    w_u32(0x80075FA8, frame.address + 0x10);
    aligned_height = (uint32)(height + 15) & ~15;
    columns = (rectangle->w + 15) >> 4;
    w_u32(0x80075FB0, columns);
    w_u16(0x80075FB8, rectangle->x);
    y = rectangle->y;
    w_u16(0x80075FBC, 24);
    w_u16(0x80075FBA, y);
    last_height = rectangle->h;
    w_u32(0x80075FAC, aligned_height * 12);
    w_u16(0x80075FBE, last_height);
    sub_8002AF9C(image, 0x801716AC);
    DecDCTReset(1);
    DecDCToutCallback(sub_80011044);
    input_words = r_u16(0x801716AC);
    DecDCTin((uint32 *)psx_addr(0x801716AC, 4 + input_words * 4), 1);
    buffer = r_u32(0x80075FA8);
    words = r_u32(0x80075FAC);
    DecDCTout(gtos_title_strip_span(buffer, words), words);
    while (r_u32(0x80075FB0)) {
    }
    DecDCToutCallback(0);
    gtos_local_stack_pop(frame);
}
