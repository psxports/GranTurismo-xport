#include "batch.h"
#include "game_native_assets.h"
#include <string.h>
#include <stdlib.h>

uint32 sub_80019AB4(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80019AB4, "GTOS.EXE");
    if (r_s8(0x800762E1) != 1) return 1;
    result = sub_8002C1D0();
    if (result) return result;
    sub_8002C1F0();
    return (uint32)printf((const char *)psx_addr(0x8004C108, 12));
}

void gtos_music_prepare(uint32 name_index, uint32 repeat)
{
    uint32 wanted = r_u32(0x8004FAD8u + 4u * name_index);
    uint32 name = r_u32(0x801B16F4u), index, entry, start, bytes;
    sint32 count = (sint16)r_u16(0x801B16D2u), found = -1;
    for (index = 0u; (sint32)index < count; ++index) {
        uint32 text = name + 1u, offset = 0u;
        while (r_u8(wanted + offset) == r_u8(text + offset)) {
            if (!r_u8(wanted + offset)) { found = (sint32)index; break; }
            ++offset;
        }
        if (found >= 0) break;
        name += r_u8(name) + 1u;
    }
    if (found < 0) {
        /* TODO Preserve the original failure path for missing music names */
        gt_draft_unresolved_call(0x800307FCu, wanted, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
        return;
    }
    sub_8002AE2C(0);
    entry = r_u32(0x801B16F8u) + 8u * (uint32)found;
    start = r_u32(entry) + r_u32(0x8004F6B4u);
    bytes = r_u32(entry + 4u) << 11u;
    w_u32(0x8004F6B8u, start);
    w_u32(0x8004F6BCu, bytes);
    w_u8(0x8007A174u, 0x68u);
    w_u8(0x800671F4u, 1u);
    w_u8(0x800671F5u, (uint32)found & 3u);
    w_u16(0x800671F0u, repeat);
    w_u32(0x8007A16Cu, start);
    w_u32(0x8007A170u, start + ((bytes + 2047u) >> 11u));
    w_u32(0x8007A168u, 3u);
    w_u32(0x8007A164u, start);
}

/* native DATA lookup retains the original stream sector publication */
sint32 sub_80029CF8(void)
{
    uint32 sector;
    if (gtos_native_file_location(0x8004C880, &sector)) {
        gt_draft_unresolved_call(0x80029CF8, 0x8004C880, 0, 0, 0, 0, 0, 0, 0);
        abort();
    }
    w_u32(0x8004F6B0, sector);
    return (sint32)sector;
}

/* native music metadata uses the existing configuration resolver */
uint32 sub_80029D78(void)
{
    uint32 path, sector;
    w_u16(0x1F801DAA, r_u16(0x1F801DAA) | 1);
    if (!r_s16(0x801B16D2)) {
        return 0;
    }
    path = sub_80041010(0x8004CB10);
    if (!path) {
        w_u32(0x80073AC0, 2);
    }
    if (!path || gtos_native_file_location(path, &sector)) {
        gt_draft_unresolved_call(0x80029D78, path, 0, 0, 0, 0, 0, 0, 0);
        abort();
    }
    w_u32(0x8004F6B4, sector);
    return sector;
}

/* keep the existing native bootstrap interface */
void gtos_music_location_init(void)
{
    (void)sub_80029D78();
}

static void gtos_saved_defaults(uint32 destination)
{
    if (r_u8(destination)) return;
    w_u8(destination, 1u);
    memcpy(psx_addr(destination + 1u, 9u), psx_addr(0x8005237Cu, 9u), 9u);
    memcpy(psx_addr(destination + 10u, 16u), psx_addr(0x80052388u, 16u), 16u);
    memcpy(psx_addr(destination + 26u, 15u), psx_addr(0x80052398u, 15u), 15u);
}

void gtos_resources_init(void)
{
    size_t size = 0u;
    w_u8(0x80081795u, 0u);
    gtos_saved_defaults(0x80081722u);
    gtos_saved_defaults(0x8008174Bu);
    if (!gt_native_disc_read_guest(0x8004B2E0u, 0x801B16C0u, 0x4000u, &size)) {
        w_u32(0x80073AC0u, 5u);
        gt_draft_unresolved_call(0x80029DD4u, 0x8004B2E0u, 0x801B16C0u, 0x4000u, 0u, 0u, 0u, 0u, 0u);
        return;
    }
    w_u32(0x80073AC0u, 0u);
    gt_resource_relocate(0x801B16C0u);
    (void)sub_80029CF8();
}
