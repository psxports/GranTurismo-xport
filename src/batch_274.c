#include "batch.h"
#include "psx.h"
#include "game_native_policy.h"

uint32 sub_80030B80(uint32 guest_snapshot)
{
    FUNCTION_MARKER(0x80030B80u, "GTMENU.EXE");
    uint32 clock = r_u32(0x800A87C4u), prior, high, elapsed, checksum, voice;
    sint64 product = (sint64)(sint32)clock * (sint64)(sint32)0x88888889u;
    prior = r_u32(guest_snapshot + 64u);
    w_u32(guest_snapshot, 0x47546F73u);
    high = (uint32)((uint64)product >> 32);
    elapsed = (uint32)((sint32)(high + clock) >> 5) - (uint32)((sint32)clock >> 31);
    w_u32(guest_snapshot + 64u, elapsed + prior);
    checksum = gtend_data_checksum(guest_snapshot, 45976u);
    w_u32(guest_snapshot + 45976u, checksum);
    for (voice = 0; voice < 24; ++voice) {
        uint32 address = 0x1F801C00u + voice * 16u;
        w_u16(address + 2u, 0u);
        w_u16(address, 0u);
    }
    (void)sub_800414CC(0x2000u);
    (void)sub_800414A4(0);
    (void)gtmenu_spu_write(guest_snapshot, 46016u);
    return SpuIsTransferCompleted(1);
}

uint32 sub_80010DC8(uint32 guest_snapshot)
{
    FUNCTION_MARKER(0x80010DC8u, "SCUS_941.94");
    uint32 clock = r_u32(0x800A41C4u), prior, high, elapsed, checksum, voice;
    sint64 product = (sint64)(sint32)clock * (sint64)(sint32)0x88888889u;
    prior = r_u32(guest_snapshot + 64u);
    w_u32(guest_snapshot, 0x47546F73u);
    high = (uint32)((uint64)product >> 32);
    elapsed = (uint32)((sint32)(high + clock) >> 5) - (uint32)((sint32)clock >> 31);
    w_u32(guest_snapshot + 64u, elapsed + prior);
    checksum = gtend_data_checksum(guest_snapshot, 45976u);
    w_u32(guest_snapshot + 45976u, checksum);
    for (voice = 0; voice < 24; ++voice) {
        uint32 address = 0x1F801C00u + voice * 16u;
        w_u16(address + 2u, 0u);
        w_u16(address, 0u);
    }
    (void)sub_80013300(0x2000u);
    (void)sub_80013318(0);
    (void)SpuWrite(psx_addr(guest_snapshot, 46016u), 46016u);
    return SpuIsTransferCompleted(1);
}

uint32 sub_80030E58(void)
{
    uint32 count;
    FUNCTION_MARKER(0x80030E58, "GTMENU.EXE");
    count = r_u32(0x80070E9C) + 1;
    w_u32(0x80070E9C, count);
    return count;
}

uint32 sub_80030E74(void)
{
    FUNCTION_MARKER(0x80030E74, "GTMENU.EXE");
    return r_s32(0x80070E9C) >= 500;
}

uint32 sub_80013300(uint32 address)
{
    FUNCTION_MARKER(0x80013300, "SCUS_941.94");
    w_u32(0x800368BC, address >> 3);
    return address;
}

uint32 sub_80013318(uint32 mode)
{
    uint32 result = mode < 2 ? mode : 0;
    FUNCTION_MARKER(0x80013318, "SCUS_941.94");
    w_u32(0x80036914, mode);
    w_u32(0x800368C0, result);
    return result;
}

uint32 sub_80030CD0(uint32 executable)
{
    uint32 argument;
    FUNCTION_MARKER(0x80030CD0u, "GTMENU.EXE");
    (void)EnterCriticalSectionPSX();
    FlushCache();
    argument = r_u32(0x80073E34u);
    return sub_80030C4C(executable, argument);
}

uint32 sub_80029FB8(uint32 executable)
{
    uint32 argument;
    FUNCTION_MARKER(0x80029FB8u, "GTOS.EXE");
    (void)EnterCriticalSectionPSX();
    FlushCache();
    argument = r_u32(0x800526C4u);
    return sub_80029F34(executable, argument);
}

uint32 sub_80010F18(uint32 executable)
{
    uint32 argument;
    FUNCTION_MARKER(0x80010F18u, "SCUS_941.94");
    (void)EnterCriticalSectionPSX();
    FlushCache();
    argument = r_u32(0x80036244u);
    return sub_80010E94(executable, argument);
}
