#include "batch.h"

uint32 sub_8001E5A4(uint32 destination, uint32 source, uint32 capacity)
{
    uint32 size;
    FUNCTION_MARKER(0x8001E5A4, "GTEND.EXE");
    size = gtmain_string_length(source) + 1;
    if (capacity < size) size = capacity;
    return gtend_memory_copy(destination, source, size);
}

uint32 sub_8001E768(void)
{
    FUNCTION_MARKER(0x8001E768, "GTEND.EXE");
    w_u8(0x80059840, 0);
    w_u32(0x80040AE4, 1);
    return 1;
}

uint32 sub_8001E28C(uint32 destination, uint32 source)
{
    uint32 length, seen = 0;
    sint32 character;
    FUNCTION_MARKER(0x8001E28C, "GTEND.EXE");
    if (!sub_8001E854(destination)) {
        w_u32(0x80040A48, 5);
        return 0;
    }
    length = gtmain_string_length(destination);
    if (length != 1) w_u8(destination + length++, '/');
    character = r_s8(source);
    while (character) {
        if (gtend_path_separator(character)) {
            if (!seen) {
                w_u8(destination, '/');
                length = 1;
            }
            ++source;
        } else if (character == '.') {
            sint32 next = r_s8(source + 1);
            if (!next) ++source;
            else if (gtend_path_separator(next)) source += 2;
            else if (next == '.') {
                if (!gtend_path_separator(r_s8(source + 2))) break;
                while ((sint32)length >= 2) {
                    --length;
                    if (gtend_path_separator(r_s8(destination + length - 1))) break;
                }
                source += 3;
            } else goto copy_component;
        } else {
copy_component:
            for (;;) {
                character = r_s8(source);
                if (!character) break;
                if ((sint32)length >= 124) {
                    w_u32(0x80040A48, 78);
                    return 0;
                }
                ++source;
                if (character == '\\') character = '/';
                w_u8(destination + length++, character);
                if (character == '/') break;
            }
        }
        character = r_s8(source);
        seen = 1;
    }
    w_u8(destination + length, 0);
    w_u32(0x80040A48, 0);
    return destination;
}
