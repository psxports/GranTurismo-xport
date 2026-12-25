#include "batch.h"

uint32 sub_80049234(uint32 ordering, sint32 x, sint32 y, sint32 entry, uint32 mode)
{
    uint32 descriptor, kind, text, width;
    FUNCTION_MARKER(0x80049234, "GTMAIN.EXE");
    if (r_s8(0x800B53B5u) != 0 && mode == 0) {
        mode = 1;
    }
    descriptor = r_u32(0x800B53ACu) + ((uint32)entry << 3);
    kind = r_u8(descriptor + 1);
    text = r_u32(0x80092ECCu + kind * 20u + (mode << 2));
    width = gtmain_menu_caption_width(text);
    return gtmain_menu_caption_plain_draw(ordering,
        (sint32)((uint32)x - (uint32)((sint32)width >> 1)), y, text);
}

uint32 sub_8004965C(uint32 ordering, sint32 x, sint32 y, uint32 display_y,
    sint32 fade, uint32 mode, uint32 footer)
{
    uint8 output[152];
    uint32 input, row = 0, selected, shown = 0, result, text = 0x800BD65Cu;
    sint32 entry, row_x, row_y;
    FUNCTION_MARKER(0x8004965C, "GTMAIN.EXE");
    /* the descriptor callee does not consume the original fifth argument */
    (void)display_y;
    input = r_u32(0x800BDD08u);
    (void)gtmain_menu_descriptor_draw(ordering, 0x80092EBCu,
        (sint32)((uint32)x + 160u), (sint32)((uint32)y + 62u),
        fade, 1, output, sizeof(output));
    gtmain_text_flags(2);
    while ((entry = (sint8)output[2u + row]) >= 0) {
        selected = 0;
        if (entry == r_s8(0x80092EBDu)) {
            selected = 1;
            gtmain_text_flags(2);
            (void)gtmain_text_font(2);
            (void)gtmain_text_color(gtmain_menu_gray((uint8)(fade >> 1)));
            (void)sub_80049234(ordering, (sint32)((uint32)x + 160u),
                (sint32)((uint32)y + 210u), entry, mode);
        }
        row_x = (sint16)(uint16)(output[50u + row * 2u]
            | ((uint32)output[51u + row * 2u] << 8));
        row_y = (sint16)(uint16)(output[98u + row * 2u]
            | ((uint32)output[99u + row * 2u] << 8));
        (void)sub_80048B94(ordering + 4u, row_x, row_y,
            output[26u + row], entry, selected, mode, footer);
        ++row;
    }
    result = r_s8(0x800B53B5u) != 1;
    if (mode == 0 && result != 0) {
        gtmain_text_flags(0);
        (void)gtmain_text_color(gtmain_menu_gray(
            (uint8)gtmain_menu_pulse_component(0, fade >> 1)));
        (void)gtmain_text_font(1);
        if ((r_u8(r_u32(input + 0x98u) + 1u) & 0xF0u) == 0x20u) {
            text = 0x800BD67Bu;
        }
        shown = 1;
        result = gtmain_menu_text_draw(ordering, (sint32)((uint32)x + 24u),
            (sint32)((uint32)y + 44u), text, 0);
    }
    if (footer != 0) {
        return gtmain_menu_progress_draw(ordering, (sint32)((uint32)x + 160u),
            (sint32)((uint32)y + 190u), fade, r_s8(0x80092EBDu), shown);
    }
    return result;
}

uint32 sub_8004E67C(uint32 ordering, sint32 x, sint32 y, uint32 display_y, sint32 fade)
{
    uint8 component;
    FUNCTION_MARKER(0x8004E67C, "GTMAIN.EXE");
    (void)sub_8004965C(ordering, x, y, display_y, fade, 3, 0);
    component = (uint8)(fade >> 1);
    (void)sub_8004E3A0(ordering + 8000u, (uint32)x, (uint32)y,
        component, component, component);
    return 0;
}
