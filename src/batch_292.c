#include "batch.h"

uint32 sub_80021A44(uint32 workspace, uint32 required_bytes, sint32 mode,
    uint32 exec_mode, uint32 course, uint32 run_mode)
{
    sint32 count = 0;
    sint32 index;
    sint32 selection;
    sint32 free_blocks;
    sint32 aligned_bytes;
    uint16 capacity;
    uint16 used;
    uint8 records;
    uint32 record_offset = 0;
    uint32 list_offset = 0;
    uint32 invalid = 1;
    FUNCTION_MARKER(0x80021A44, "GTOS.EXE");
    aligned_bytes = (sint32)((required_bytes + 127u) & 0xFFFFFF80u);
    w_u8(0x80076325u, 0u);
    w_u8(0x80076326u, 0u);
    w_u8(0x80076328u, 0u);
    w_u8(0x80076327u, 0u);
    w_u8(0x80076329u, 0u);
    w_u32(0x800792C0u, workspace);
    w_u32(0x800792C4u, workspace + 512u);
    w_u32(0x8007631Cu, workspace + 0x1E000u);
    w_u16(0x80076320u, aligned_bytes / 128);
    capacity = r_u16(workspace + 516u);
    used = r_u16(workspace + 514u);
    records = r_u8(workspace + 512u);
    free_blocks = (sint32)capacity - used;
    for (index = 0; index < records; ++index) {
        uint32 record;
        sint32 length;
        w_u8(r_u32(0x8007631Cu) + list_offset, 8u);
        record = r_u32(0x800792C4u) + record_offset;
        length = r_u16(record + 42u);
        if (mode < 4) {
            if (mode > 0) {
                invalid = 0u;
            } else if (mode == 0) {
                invalid = free_blocks + length < r_s16(0x80076320u);
            }
        } else if (mode == 4) {
            uint8 record_exec = r_u8(record + 46u);
            uint8 record_course = r_u8(record + 49u);
            uint8 record_run = r_u8(record + 48u);
            invalid = record_exec != exec_mode || record_course != course || record_run != run_mode;
            printf((const char *)psx_addr(0x8004C4F0u, 20u), index, record_exec);
            printf((const char *)psx_addr(0x8004C504u, 19u),
                r_u8(r_u32(0x800792C4u) + record_offset + 48u));
            printf((const char *)psx_addr(0x8004C518u, 17u),
                r_u8(r_u32(0x800792C4u) + record_offset + 49u));
        }
        ++count;
        record_offset += 52u;
        w_u8(r_u32(0x8007631Cu) + list_offset + 1u, invalid);
        list_offset += 8u;
    }
    selection = count - 1;
    switch (mode) {
    case 0:
        if (count < 64) {
            uint32 offset = (uint32)count << 3u;
            uint32 kind;
            w_u8(r_u32(0x8007631Cu) + offset, 8u);
            kind = free_blocks < r_s16(0x80076320u) ? 3u : 2u;
            ++count;
            ++selection;
            w_u8(r_u32(0x8007631Cu) + offset + 1u, kind);
        }
        break;
    case 1:
    case 2:
        if (r_s8(0x80076324u)) {
            uint32 offset = (uint32)count << 3u;
            w_u8(r_u32(0x8007631Cu) + offset, 8u);
            ++count;
            w_u8(r_u32(0x8007631Cu) + offset + 1u, 5u);
        }
        selection = count;
        break;
    default:
        selection = 0;
        break;
    }
    list_offset = (uint32)count << 3u;
    ++count;
    w_u8(r_u32(0x8007631Cu) + list_offset, 8u);
    w_u8(r_u32(0x8007631Cu) + list_offset + 1u, 4u);
    w_u8(0x8004E860u, count);
    w_u8(0x8004E862u, count < 4 ? count : 3);
    w_u32(0x8004E864u, r_u32(0x8007631Cu));
    gtmain_menu_selector_reset(0x8004E860u);
    w_u8(0x8004E861u, selection);
    return gtmain_menu_state_capture(0x8004E860u);
}

sint32 sub_80028324(void)
{
    FUNCTION_MARKER(0x80028324, "GTOS.EXE");
    sub_80021A44(0x8009E77Cu, 0u, 3, 0u, 0u, 0u);
    return 0;
}
