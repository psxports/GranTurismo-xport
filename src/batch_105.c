#include "batch.h"

uint32 sub_8002C9B4(uint32 destination, uint32 milliseconds)
{
    uint32 seconds, minutes, hours, fraction, arguments[4];
    FUNCTION_MARKER(0x8002C9B4, "GTOS.EXE");
    if (!milliseconds || milliseconds == 0xFFFFFFFF)
        return gtmain_string_copy(destination, 0x8004C98C);
    if (milliseconds > 35999999) milliseconds = 35999999;
    seconds = milliseconds / 1000;
    fraction = milliseconds % 1000;
    minutes = seconds / 60;
    seconds %= 60;
    hours = minutes / 60;
    minutes %= 60;
    if (hours) {
        arguments[0] = hours;
        arguments[1] = minutes;
        arguments[2] = seconds;
        arguments[3] = fraction / 100;
        sub_80040DF0(destination, 0x8004C9A8, arguments, 4);
    } else {
        arguments[0] = minutes;
        arguments[1] = seconds;
        arguments[2] = fraction;
        sub_80040DF0(destination, 0x8004C998, arguments, 3);
    }
    return destination;
}

void sub_8002EDB4(uint32 settings, uint32 category, uint32 source)
{
    sint32 minimum, maximum, value, count, index;
    uint32 byte, offset;
    FUNCTION_MARKER(0x8002EDB4, "GTOS.EXE");
    switch (category) {
    case 17:
        byte = r_u8(source);
        w_u8(settings + 64, byte);
        minimum = r_u8(source + 2);
        maximum = r_u8(source + 3);
        value = r_u8(source);
        count = r_u8(source + 4);
        index = gtmain_settings_range_index(minimum, maximum, value, count);
        w_u8(settings + 74, index);
        byte = r_u8(source + 1);
        w_u8(settings + 77, byte);
        minimum = r_u8(source + 5);
        maximum = r_u8(source + 6);
        value = r_u8(source + 1);
        count = r_u8(source + 7);
        index = gtmain_settings_range_index(minimum, maximum, value, count);
        w_u8(settings + 87, index);
        break;
    case 23:
        gtend_memory_copy(settings + 46, source + 2, 16);
        break;
    case 30:
        byte = r_u8(source + 8);
        w_u8(settings + 65, byte);
        byte = r_u8(source + 9);
        w_u8(settings + 78, byte);
        break;
    case 31:
    case 32:
        byte = r_u8(source);
        w_u8(settings + (category == 31 ? 66 : 79), byte);
        minimum = r_u8(source + 2);
        maximum = r_u8(source + 3);
        value = r_u8(source);
        count = r_u8(source + 1);
        index = gtmain_settings_range_index(minimum, maximum, value, count);
        w_u8(settings + (category == 31 ? 75 : 88), index);
        break;
    case 33:
        byte = r_u8(source + 11);
        w_u8(settings + 68, byte);
        byte = r_u8(source + 12);
        w_u8(settings + 69, byte);
        byte = r_u8(source + 10);
        w_u8(settings + 67, byte);
        for (offset = 0; offset < 4; ++offset) {
            byte = r_u8(source + 13 + offset);
            w_u8(settings + 70 + offset, byte);
        }
        minimum = r_u8(source + 30);
        maximum = r_u8(source + 31);
        value = r_u8(source + 13);
        count = r_u8(source + 38);
        index = gtmain_settings_range_index(minimum, maximum, value, count);
        w_u8(settings + 76, index);
        byte = r_u8(source + 18);
        w_u8(settings + 81, byte);
        byte = r_u8(source + 19);
        w_u8(settings + 82, byte);
        byte = r_u8(source + 17);
        w_u8(settings + 80, byte);
        for (offset = 0; offset < 4; ++offset) {
            byte = r_u8(source + 20 + offset);
            w_u8(settings + 83 + offset, byte);
        }
        minimum = r_u8(source + 45);
        maximum = r_u8(source + 46);
        value = r_u8(source + 20);
        count = r_u8(source + 53);
        index = gtmain_settings_range_index(minimum, maximum, value, count);
        w_u8(settings + 89, index);
        break;
    case 35:
        byte = r_u8(source + 16);
        w_u8(settings + 63, byte);
        break;
    default:
        break;
    }
}
