#include "batch.h"
#include "xport_trace.h"
#include <stdio.h>

sint32 sub_8004E45C(void)
{
    uint32 input, ordinal, destination, source, offset, entry, bytes, expected;
    uint32 first, second, third, fourth;
    sint32 selected, index;
    FUNCTION_MARKER(0x8004E45C, "GTMAIN.EXE");
    input = r_u32(0x800BDD08);
    gtmain_menu_stream_check();
    if (!r_s8(input)) return 0;
    gtmain_menu_caption_enable();
    selected = gtmain_menu_entry_type_input(input + 2);
    if (selected == -1) return 0;
    if (selected == -2 || selected == 64) {
        gtmain_menu_sound(selected == -2 ? 2 : 4);
        return 1;
    }
    gtmain_menu_sound(5);
    ordinal = 0;
    destination = 0x801D2FDC;
    for (;;) {
        index = (sint32)gt_draft_8004A804(0x800E87DC, selected, ordinal, 0, 0, 0, 0, 0);
        printf("%d ", index);
        if (index < 0) break;
        source = 0x800E89DC + ((uint32)index << 7) + 0x1580;
        for (offset = 0; offset < 128; offset += 16) {
            first = r_u32(source + offset);
            second = r_u32(source + offset + 4);
            third = r_u32(source + offset + 8);
            fourth = r_u32(source + offset + 12);
            w_u32(destination + offset, first);
            w_u32(destination + offset + 4, second);
            w_u32(destination + offset + 8, third);
            w_u32(destination + offset + 12, fourth);
        }
        destination += 128;
        ++ordinal;
    }
    entry = 0x800E89DC + 52u * selected;
    bytes = r_u16(entry + 0x2A) << 7;
    expected = r_u32(entry + 0x38);
    if (gtmain_data_checksum(0x801D2FDC, bytes) != expected) {
        printf("    edc error.\n");
        return 0;
    }
    gtmain_race_records_import(0x801D2FDC);
    gtmain_menu_push(0x80092F54);
    return 3;
}
