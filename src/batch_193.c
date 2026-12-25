#include "batch.h"
#include <stdio.h>

uint32 sub_800492EC(uint32 workspace, uint32 bytes, sint32 mode, sint32 exec_mode, uint32 course, uint32 run_mode)
{
    uint32 aligned = (bytes + 127) & 0xFFFFFF80;
    sint32 first_end;
    sint32 first_start;
    sint32 end_delta;
    sint32 record_count;
    sint32 index;
    sint32 entries = 0;
    sint32 selected;
    uint32 record_offset = 0;
    uint32 list_offset = 0;
    uint32 disabled = 1;
    uint32 record;
    sint32 limit;

    FUNCTION_MARKER(0x800492EC, "GTMAIN.EXE");
    w_u8(0x800B53B5, 0);
    w_u8(0x800B53B6, 0);
    w_u8(0x800B53B8, 0);
    w_u8(0x800B53B7, 0);
    w_u8(0x800B53B9, 0);
    w_u32(0x800BEA30, workspace);
    w_u32(0x800BEA34, workspace + 512);
    w_u32(0x800B53AC, workspace + 122880);
    w_u16(0x800B53B0, (sint32)aligned / 128);
    first_end = r_u16(workspace + 516);
    first_start = r_u16(workspace + 514);
    record_count = r_u8(workspace + 512);
    end_delta = first_end - first_start;
    for (index = 0; index < record_count; ++index) {
        w_u8(r_u32(0x800B53AC) + list_offset, 8);
        record = r_u32(0x800BEA34) + record_offset;
        limit = r_u16(record + 42);
        if (mode == 4) {
            sint32 packet_exec = r_u8(record + 46);
            sint32 packet_course = r_u8(record + 49);
            sint32 packet_run = r_u8(record + 48);
            disabled = packet_exec != exec_mode || packet_course != course || packet_run != run_mode;
            printf(" %d : exec mode %d\n", index, packet_exec);
            record = r_u32(0x800BEA34) + record_offset;
            packet_run = r_u8(record + 48);
            ++entries;
            printf("      run mode %d\n", packet_run);
            record = r_u32(0x800BEA34) + record_offset;
            packet_course = r_u8(record + 49);
            record_offset += 52;
            printf("      course %d\n", packet_course);
        } else {
            if (mode > 0 && mode < 4) {
                disabled = 0;
            } else if (!mode) {
                disabled = end_delta + limit < r_s16(0x800B53B0);
            }
            ++entries;
            record_offset += 52;
        }
        w_u8(r_u32(0x800B53AC) + list_offset + 1, disabled);
        list_offset += 8;
    }
    selected = entries - 1;
    if (!mode) {
        if (entries < 64) {
            list_offset = 8 * entries;
            w_u8(r_u32(0x800B53AC) + list_offset, 8);
            disabled = end_delta < r_s16(0x800B53B0) ? 3 : 2;
            ++entries;
            ++selected;
            w_u8(r_u32(0x800B53AC) + list_offset + 1, disabled);
        }
    } else if (mode == 1 || mode == 2) {
        if (r_s8(0x800B53B4)) {
            list_offset = 8 * entries;
            w_u8(r_u32(0x800B53AC) + list_offset, 8);
            record = r_u32(0x800B53AC) + list_offset;
            ++entries;
            w_u8(record + 1, 5);
        }
        selected = entries;
    } else {
        selected = 0;
    }
    list_offset = 8 * entries;
    ++entries;
    w_u8(r_u32(0x800B53AC) + list_offset, 8);
    w_u8(r_u32(0x800B53AC) + list_offset + 1, 4);
    w_u8(0x80092EBC, entries);
    record = r_u32(0x800B53AC);
    w_u8(0x80092EBE, entries < 4 ? entries : 3);
    w_u32(0x80092EC0, record);
    gtmain_menu_selector_reset(0x80092EBC);
    w_u8(0x80092EBD, selected);
    return gtmain_menu_state_capture(0x80092EBC);
}
