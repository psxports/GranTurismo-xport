#include "batch.h"
#include "psx.h"

uint32 sub_80030A50(uint32 buffer)
{
    FUNCTION_MARKER(0x80030A50u, "GTMENU.EXE");
    uint32 checksum, header, stored;
    (void)sub_800414CC(0x2000u);
    (void)sub_800414A4(0u);
    (void)gtmenu_spu_read(buffer, 0xB3C0u);
    (void)SpuIsTransferCompleted(1);
    checksum = gtend_data_checksum(buffer, 0xB398u);
    header = r_u32(buffer);
    if (header == 0x47546F73u) {
        stored = r_u32(buffer + 0xB398u);
        if (stored == checksum) return stored;
    }
    sub_8007BD58(buffer, 0u, 0xB3C0u);
    w_u32(buffer, 0x47546F73u);
    return 0x47546F73u;
}

uint32 sub_80029A10(uint32 buffer)
{
    FUNCTION_MARKER(0x80029A10u, "GTOS.EXE");
    uint32 checksum, header, stored;
    (void)sub_8003B9C0(0x2000u);
    (void)sub_8003B9D8(0u);
    (void)gtos_spu_read(buffer, 0xB3C0u);
    (void)SpuIsTransferCompleted(1);
    checksum = gtend_data_checksum(buffer, 0xB398u);
    header = r_u32(buffer);
    if (header == 0x47546F73u) {
        stored = r_u32(buffer + 0xB398u);
        if (stored == checksum) return stored;
    }
    sub_8007BD58(buffer, 0u, 0xB3C0u);
    w_u32(buffer, 0x47546F73u);
    return 0x47546F73u;
}
