#include "batch.h"

uint32 sub_80010590(uint32 first_position, uint32 second_position, uint32 resource)
{
    uint32 image;
    FUNCTION_MARKER(0x80010590, "SCUS_941.94");
    image = sub_80010F6C(0x80053570, resource);
    return sub_80010FC8(image, first_position, 0xFFFFFFFF, second_position, 0xFFFFFFFF, 1);
}

uint32 sub_800105F0(uint32 ordering, uint32 color)
{
    FUNCTION_MARKER(0x800105F0, "SCUS_941.94");
    return sub_80011090(ordering, 0x8001EAD0, color);
}

uint32 sub_800107AC(void)
{
    uint32 ordering;
    FUNCTION_MARKER(0x800107AC, "SCUS_941.94");
    ordering = r_u32(0x80037D48);
    return sub_800105F0(ordering, 0);
}

uint32 sub_800107D4(uint32 position, uint32 color)
{
    uint32 ordering;
    FUNCTION_MARKER(0x800107D4, "SCUS_941.94");
    ordering = r_u32(0x80037D48);
    return sub_80010618(ordering, position, 0x7FE80000, 10, color);
}

uint32 sub_80010808(uint32 position, uint32 color)
{
    uint32 ordering;
    FUNCTION_MARKER(0x80010808, "SCUS_941.94");
    ordering = r_u32(0x80037D48);
    return sub_80010618(ordering, position, 0x7FF40000, 13, color);
}

uint32 sub_8001095C(void)
{
    uint32 ticks, index;
    FUNCTION_MARKER(0x8001095C, "SCUS_941.94");
    sub_80010CB4();
    ticks = r_u32(0x8001EAEC) + 1;
    w_u32(0x8001EAEC, ticks);
    if (ticks == 30) {
        index = r_u32(0x8001EAE8) + 1;
        w_u32(0x8001EAE8, index);
        return index;
    }
    if (ticks == 150) w_u32(0x8001EAEC, 0);
    return 150;
}

uint32 sub_800109D4(void)
{
    uint32 index, callback;
    FUNCTION_MARKER(0x800109D4, "SCUS_941.94");
    index = r_u32(0x8001EAE8);
    callback = r_u32(0x8001EADC + 4 * index);
    if (callback) return 0;
    return r_s32(0x8001EAEC) >= 34;
}
