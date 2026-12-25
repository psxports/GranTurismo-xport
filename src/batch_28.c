#include "batch.h"
#include <stdio.h>

uint32 sub_80017D50(void)
{
    FUNCTION_MARKER(0x80017D50, "GTOS.EXE");
    sub_8002A0F0(0x8015EF7C, 0x80163F7C, 0x1400);
    sub_8002A118(0x80168F7C, 0x80178F7C, 0x10000);
    printf((const char *)psx_addr(0x8004BFF4, 13), 0x8015EF7Cu);
    printf((const char *)psx_addr(0x8004C004, 13), 0x80163F7Cu);
    printf((const char *)psx_addr(0x8004C014, 16), 0x1400u);
    printf((const char *)psx_addr(0x8004C024, 15), 0x80168F7Cu);
    printf((const char *)psx_addr(0x8004C034, 15), 0x80178F7Cu);
    printf((const char *)psx_addr(0x8004C044, 18), 0x10000u);
    printf((const char *)psx_addr(0x8004C058, 31), 0x80188F7Cu, 0x1F000u);
    return printf((const char *)psx_addr(0x8004C078, 33), 0x801A9F7Cu, 0x801AA7ACu);
}

uint32 sub_80013AD0(uint32 archive)
{
    uint32 checksum;
    FUNCTION_MARKER(0x80013AD0, "GTOS.EXE");
    printf((const char *)psx_addr(0x8004B868, 31));
    w_u32(archive + 0x1708, 0);
    checksum = gtend_data_checksum(archive, 0x1780);
    w_u32(archive + 0x1708, checksum);
    return printf((const char *)psx_addr(0x8004B888, 20), checksum);
}

sint32 sub_80013B24(uint32 archive)
{
    uint32 checksum;
    FUNCTION_MARKER(0x80013B24, "GTOS.EXE");
    printf((const char *)psx_addr(0x8004B89C, 32));
    checksum = r_u32(archive + 0x1708);
    w_u32(archive + 0x1708, 0);
    if (checksum == gtend_data_checksum(archive, 0x1780)) {
        w_u32(archive + 0x1708, checksum);
        printf((const char *)psx_addr(0x8004B888, 20), checksum);
        return 0;
    }
    printf((const char *)psx_addr(0x8004B8BC, 23));
    return -1;
}
