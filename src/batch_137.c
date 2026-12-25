#include "batch.h"

static uint32 gtos_record_icon_decode(uint32 icon)
{
    uint32 capacity = 0x80200000u - icon;
    uint8 *destination = psx_addr(0x80188FDC, 416);
    uint8 *result = gtmain_lz_decode(destination, 416, psx_addr(icon, capacity), capacity, 416);
    return 0x80188FDC + (uint32)(result - destination);
}

uint32 sub_80014C44(void)
{
    FUNCTION_MARKER(0x80014C44, "GTOS.EXE");
    return sub_8007BD58(0x80188F7C, 0, 0x1F000);
}

uint32 sub_80014C74(void)
{
    uint32 source = 0x801A7F8C, destination = 0x80188F7C;
    uint32 character, value, icon;
    sint32 loading, kind;
    FUNCTION_MARKER(0x80014C74, "GTOS.EXE");
    sub_8007BD58(0x80188F7C, 0, 0x1F000);
    loading = r_s8(0x801A7F85);
    if (loading) return loading;
    character = r_u8(source);
    w_u16(destination, 0x4353);
    value = r_u32(0x801A7F80);
    w_u8(destination + 2, 17);
    w_u8(destination + 3, value);
    while (character) {
        value = r_u8(source + 1);
        source += 2;
        value = gtmain_text_character_encode(((character << 8) | value) & 0x7F7F) & 65535;
        w_u8(destination + 4, value >> 8);
        w_u8(destination + 5, value);
        character = r_u8(source);
        destination += 2;
    }
    kind = r_s8(0x801A7F84);
    icon = kind == 1 ? 0x8004F81C : kind == 2 ? 0x8004F954 : 0x8004F6CC;
    value = gtos_record_icon_decode(icon);
    if (kind == 1 || kind == 2) return value;
    return sub_80010D1C(r_u32(0x801A7F7C) + 512);
}
