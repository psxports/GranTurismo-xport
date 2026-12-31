#include "batch.h"

/* image-local CD stream parameters */
void sub_8002FA28(uint8 mode)
{
    FUNCTION_MARKER(0x8002FA28, "GTOS.EXE");
    w_u8(0x8007A174, mode ^ 0x68);
}

void sub_8002FA3C(uint8 file, uint8 channel)
{
    FUNCTION_MARKER(0x8002FA3C, "GTOS.EXE");
    w_u8(0x800671F4, file);
    w_u8(0x800671F5, channel);
}

void sub_8002FA54(uint16 repeat)
{
    FUNCTION_MARKER(0x8002FA54, "GTOS.EXE");
    w_u16(0x800671F0, repeat);
}

/* prepare the selected track using the original sector metadata */
uint32 sub_8002C10C(uint32 resource, uint32 mode)
{
    uint32 record, first, base, bytes, end;
    FUNCTION_MARKER(0x8002C10C, "GTOS.EXE");
    sub_8002AE2C(0);
    record = r_u32(0x801B16F8) + (resource << 3);
    first = r_u32(record);
    base = r_u32(0x8004F6B4);
    bytes = r_u32(record + 4) << 11;
    first += base;
    w_u32(0x8004F6B8, first);
    w_u32(0x8004F6BC, bytes);
    end = gtmain_cd_sector_end(first, bytes);
    sub_8002FA28(0);
    sub_8002FA3C(1, resource & 3);
    sub_8002FA54(mode);
    sub_8002FA64(first, end, 3);
    w_u32(0x8007A164, first);
    return 1;
}
