#include "batch.h"
#include "game_spu_access.h"

uint32 sub_80029B98(uint32 path, uint32 destination, uint32 requested_bytes)
{
    uint32 resource;
    FUNCTION_MARKER(0x80029B98, "GTOS.EXE");
    resource = sub_80029DD4(path, destination, requested_bytes, 0);
    return gt_resource_sections_bind(resource);
}

sint32 sub_80029E68(uint32 snapshot)
{
    uint32 clock, prior, high, elapsed, checksum, voice, address;
    sint64 product;
    FUNCTION_MARKER(0x80029E68, "GTOS.EXE");
    clock = r_u32(0x8007AA24);
    product = (sint64)(sint32)clock * (sint32)0x88888889;
    prior = r_u32(snapshot + 64);
    w_u32(snapshot, 0x47546F73);
    high = (uint32)((uint64)product >> 32);
    elapsed = (uint32)((sint32)(high + clock) >> 5) - (uint32)((sint32)clock >> 31);
    w_u32(snapshot + 64, elapsed + prior);
    checksum = gtend_data_checksum(snapshot, 0xB398);
    w_u32(snapshot + 0xB398, checksum);
    for (voice = 0; voice < 24; ++voice) {
        address = 0x1F801C00 + voice * 16;
        w_u16(address + 2, 0);
        w_u16(address, 0);
    }
    sub_8003B9C0(0x2000);
    sub_8003B9D8(0);
    SpuWrite(psx_addr(snapshot, 0xB3C0), 0xB3C0);
    return SpuIsTransferCompleted(1);
}
