#include "batch.h"
#include <stdio.h>

sint32 sub_8001F8B8(sint32 index)
{
    FUNCTION_MARKER(0x8001F8B8u, "GTOS.EXE");
    return index < 120;
}

uint32 sub_80020CB0(void)
{
    FUNCTION_MARKER(0x80020CB0u, "GTOS.EXE");
    return 0x800792D0u;
}

sint32 sub_80020CC0(uint32 index, uint32 ghost)
{
    uint32 entry, payload, expected, bytes;
    FUNCTION_MARKER(0x80020CC0u, "GTOS.EXE");
    entry = r_u32(0x800792C4u) + index * 52u;
    payload = r_u32(0x800792C0u) + 0x1780u;
    bytes = (uint32)r_u16(entry + 42u) << 7;
    expected = r_u32(entry + 56u);
    if (expected != gtend_data_checksum(payload, bytes)) {
        printf("    edc error.\n");
        return -1;
    }
    printf("    edc <%d>\n", (sint32)expected);
    if (ghost) {
        printf("load replay as ------------- Ghost\n");
        sub_80010E38(payload);
    } else {
        printf("load replay as ------------- Replay\n");
        sub_80010E78(payload);
    }
    return 0;
}

uint32 sub_80021250(uint32 text, sint32 width)
{
    uint32 length, cursor;
    sint32 shortened = 0;
    uint32 fits;
    FUNCTION_MARKER(0x80021250u, "GTOS.EXE");
    length = gtmain_string_length(text);
    cursor = text + length;
    for (;;) {
        fits = (sint32)sub_8001F1B4(1u, text, 0u) < width;
        --length;
        if (fits) break;
        --cursor;
        if ((sint32)length < 0) break;
        w_u8(cursor, 0u);
        shortened = 1;
    }
    if (shortened) return sub_80041164(text, 0x8004C4CCu);
    return fits;
}
