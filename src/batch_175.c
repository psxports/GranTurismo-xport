#include "batch.h"

static SCUS_LOGO_CALLBACK scus_logo_callback_resolve(uint32 token)
{
    switch (token) {
    case 0: return 0;
    case 0x800107D4: return sub_800107D4;
    case 0x80010808: return sub_80010808;
    default:
        gt_draft_failure("SCUS logo callback", token);
        return 0;
    }
}

/* original SCUS_941.94:8001083C, full MIPS and pseudocode */
uint32 sub_8001083C(SCUS_LOGO_CALLBACK first, SCUS_LOGO_CALLBACK second, uint32 intensity)
{
    uint32 result = 128, component, color;
    uint32 complement = 128 - intensity;
    FUNCTION_MARKER(0x8001083C, "SCUS_941.94");
    if (first) {
        component = intensity & 255;
        color = component | component << 8 | component << 16 | 0x03000000;
        result = first(0, color);
    }
    if (second) {
        component = complement & 255;
        color = component | component << 8 | component << 16 | 0x01000000;
        result = second(0, color);
    }
    if (!first)
        return sub_800107AC();
    return result;
}

/* original SCUS_941.94:800108D8, full MIPS and pseudocode */
uint32 sub_800108D8(void)
{
    sint32 elapsed;
    sint64 product;
    uint32 fade = 0, scaled, folded, index, first_token, second_token;
    SCUS_LOGO_CALLBACK first, second;
    FUNCTION_MARKER(0x800108D8, "SCUS_941.94");
    elapsed = r_s32(0x8001EAEC);
    if (elapsed < 30) {
        scaled = (uint32)elapsed << 7;
        product = (sint64)(sint32)scaled * -2004318071;
        folded = (uint32)((uint64)product >> 32) + scaled;
        fade = (uint32)((sint32)folded >> 4) - (uint32)((sint32)scaled >> 31);
    }
    index = r_u32(0x8001EAE8) * 4;
    first_token = r_u32(0x8001EAD8 + index);
    second_token = r_u32(0x8001EADC + index);
    first = scus_logo_callback_resolve(first_token);
    second = scus_logo_callback_resolve(second_token);
    return sub_8001083C(first, second, 128 - fade);
}
