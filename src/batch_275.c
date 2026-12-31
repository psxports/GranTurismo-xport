#include "batch.h"

static uint32 gtmenu_projection_asr(uint32 value, uint32 shift)
{
    shift &= 31u;
    if (!shift) return value;
    return (value >> shift) | ((value & 0x80000000u) ? (~0u << (32u - shift)) : 0u);
}

uint32 sub_80032EEC(uint32 view)
{
    FUNCTION_MARKER(0x80032EECu, "GTMENU.EXE");
    (void)sub_80036EC8(view);
    return gtmain_view_rectangle_prepare(view);
}

uint32 sub_80036EC8(uint32 context)
{
    FUNCTION_MARKER(0x80036EC8u, "GTMENU.EXE");
    uint32 right = r_u16(context + 4u), left = r_u16(context);
    uint32 bottom = r_u16(context + 6u), top = r_u16(context + 2u);
    sint32 numerator, divisor, quotient;
    uint32 depth, result;
    sint64 product;
    w_u16(context + 18u, right - left);
    w_u16(context + 20u, bottom - top);
    (void)sub_8003EDC0(context);
    (void)sub_8003EE84(context);
    numerator = r_s16(context + 12u) * 8192;
    divisor = r_s16(context + 18u);
    if (!divisor) gt_draft_exception(7u);
    if (divisor == -1 && numerator == (-2147483647 - 1)) gt_draft_exception(6u);
    quotient = numerator / divisor;
    product = (sint64)quotient * quotient;
    depth = r_u16(context + 12u);
    w_u16(context + 118u, 0x7FFFu);
    w_u16(context + 116u, gtmenu_projection_asr((sint16)depth, 1u) + 1u);
    w_u32(context + 24u, quotient);
    w_u32(context + 28u, product >> 12);
    /* preserve LZCS and LZCR through the existing shared runtime */
    gt_draft_gte_write(30u, 0u, quotient);
    result = 31u - gt_draft_gte_read(31u, 0u);
    w_u32(context + 32u, result);
    return result;
}

uint32 sub_80036BE0(sint32 section, uint32 destination, uint32 limit)
{
    uint32 path, table, sector;
    FUNCTION_MARKER(0x80036BE0u, "GTMENU.EXE");
    path = r_u32(0x800A85B0u);
    table = r_u32(0x800A85ACu);
    sector = r_u32(0x800A85B4u);
    return sub_80031134(path, table, sector, section, destination, limit);
}
