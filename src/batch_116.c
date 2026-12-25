#include "batch.h"

uint32 sub_80016144(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80016144, "SCUS_941.94");
    result = r_u32(0x80037FF0);
    if (!result) {
        w_u32(0x80037FF0, 1);
        return sub_800160A8();
    }
    return result;
}

uint32 sub_80016180(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80016180, "SCUS_941.94");
    sub_8001687C();
    result = sub_800168DC();
    gtend_runtime_noop();
    return result;
}

uint32 sub_800163F4_scus(uint32 destination, uint32 source)
{
    uint32 length, seen = 0;
    sint32 character;
    FUNCTION_MARKER(0x800163F4, "SCUS_941.94");
    if (!sub_80016984(destination)) {
        w_u32(0x80036430, 5);
        return 0;
    }
    length = gtmain_string_length(destination);
    if (length != 1) w_u8(destination + length++, 47);
    character = r_s8(source);
    while (character) {
        if (gtend_path_separator(character)) {
            if (!seen) {
                w_u8(destination, 47);
                length = 1;
            }
            ++source;
        } else if (character == 46) {
            sint32 next = r_s8(source + 1);
            if (!next) ++source;
            else if (gtend_path_separator(next)) source += 2;
            else if (next == 46) {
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
                    w_u32(0x80036430, 78);
                    return 0;
                }
                ++source;
                if (character == 92) character = 47;
                w_u8(destination + length++, character);
                if (character == 47) break;
            }
        }
        character = r_s8(source);
        seen = 1;
    }
    w_u8(destination + length, 0);
    w_u32(0x80036430, 0);
    return destination;
}
