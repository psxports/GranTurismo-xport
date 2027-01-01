#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "game_format.h"
#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"

static sint32 format_sub(sint32 a, sint32 b)
{
    return a - (uint32)b;
}

sint32 format_string(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, const char *source)
{
    sint32 length = (sint32)strlen(source), padding, left = 0, right = 0, i;
    uint32 count = 0;
    if (precision >= 0 && precision < length)
        length = precision;
    padding = format_sub(width, length);
    if (padding < 0)
        padding = 0;
    if (flags & 1)
        right = padding;
    else
        left = padding;
    for (i = 0; i < left; ++i)
    {
        if (emit(flags & 4u ? 48 : 32) < 0)
            return -1;
        ++count;
    }
    for (i = 0; i < length; ++i)
    {
        if (emit((sint8)source[i]) < 0)
            return -1;
        ++count;
    }
    for (i = 0; i < right; ++i)
    {
        if (emit(32) < 0)
            return -1;
        ++count;
    }
    return count;
}

sint32 format_number(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint8 sign, const uint8 *number_digits, sint32 length, sint32 radix)
{
    uint8 prefix[3];
    sint32 prefix_length = 0, left = 0, right = 0, zeros, space, i;
    uint32 count = 0;
    if (width < 0)
        width = 0;
    if (precision < 0)
        precision = 1;
    if (radix < 11)
    {
        if ((sint8)sign != 45 && flags & 2)
            sign = 43;
        if (sign)
            prefix[prefix_length++] = sign;
    }
    if (flags & 16)
    {
        if (radix >= 8)
            prefix[prefix_length++] = 48;
        if (radix >= 16)
            prefix[prefix_length++] = radix & 1 ? 88 : 120;
    }
    zeros = format_sub(precision, length);
    if (zeros < 0)
        zeros = 0;
    if (!(length | (uint32)zeros))
    {
        left = width;
        prefix_length = 0;
    }
    else
    {
        space = format_sub(format_sub(width, prefix_length + (uint32)length), zeros);
        if (space < 0)
        {
            zeros += (uint32)space;
            if (zeros <= 0)
                zeros = length == 0;
        }
        else if (flags & 1)
            right = space;
        else if (flags & 4)
            zeros += (uint32)space;
        else
            left = space;
    }
    for (i = 0; i < left; ++i)
    {
        if (emit(32) < 0)
            return -1;
        ++count;
    }
    for (i = 0; i < prefix_length; ++i)
    {
        if (emit((sint8)prefix[i]) < 0)
            return -1;
        ++count;
    }
    for (i = 0; i < zeros; ++i)
    {
        if (emit(48) < 0)
            return -1;
        ++count;
    }
    for (i = 0; i < length; ++i)
    {
        if (emit((sint8)number_digits[i]) < 0)
            return -1;
        ++count;
    }
    for (i = 0; i < right; ++i)
    {
        if (emit(32) < 0)
            return -1;
        ++count;
    }
    return count;
}

sint32 format_decimal(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point)
{
    uint8 digits[20];
    uint64 divisor = 1000000000000000000ULL;
    uint32 index, point = 19, started = 0;
    sint32 length = 0;
    uint64 value = (uint64)high << 32 | low;
    if (decimal_point && precision >= 0 && precision <= 18)
        point = 18u - precision;
    for (index = 0; index < 19; ++index, divisor /= 10)
    {
        uint32 digit = 0;
        while (value >= divisor)
        {
            value -= divisor;
            ++digit;
        }
        if (started || digit || index == point)
        {
            if (index == point)
            {
                digits[length++] = (uint8)(digit + 48);
                digits[length++] = 46;
            }
            else
                digits[length++] = (uint8)(digit + 48);
            started = 1;
        }
    }
    return format_number(emit, flags, width, precision, (uint8)sign, digits, length, 10);
}

static uint32 format_argument_peek(FORMAT_ARGUMENTS *arguments, uint32 width)
{
    uint32 index = arguments->index;
    uint32 value;
    if (index >= arguments->count)
        game_failure("Native formatter argument bound", 0x8007CAE4);
    value = arguments->words[index];
    return width == 1 ? value & 255 : width == 2 ? value & 65535 : value;
}

static uint32 format_argument(FORMAT_ARGUMENTS *arguments)
{
    uint32 value = format_argument_peek(arguments, 4);
    ++arguments->index;
    return value;
}

static sint32 format_cursor_decimal(const char **cursor)
{
    const char *position = *cursor;
    uint32 value = (uint8)*position;
    sint32 result = 0;
    while (value - 48 < 10)
    {
        uint32 digit = value;
        value = (uint8) * ++position;
        result = 10u * result - 48 + digit;
    }
    *cursor = position;
    return result;
}

sint32 format_engine(sint32 (*emit)(sint8), const char *format, FORMAT_ARGUMENTS *arguments)
{
    uint32 count = 0;
    const char *cursor = format;
    for (;;)
    {
        uint8 character = (uint8)*cursor++;
        sint8 lookahead;
        const char *spec_start;
        uint32 modifier = 0;
        uint8 flags = 0;
        sint32 width = -1, precision = -1, added = 0;
        if (!character)
            return count;
        lookahead = (sint8)*cursor;
        if (character != 37 || lookahead == 37)
        {
            if (character == 37)
                ++cursor;
            if (emit((sint8)character))
                return -1;
            ++count;
            continue;
        }
        spec_start = cursor;
        for (;;)
        {
            character = (uint8)*cursor;
            if (character == 32)
                flags |= 8;
            else if (character == 35)
                flags |= 16;
            else if (character == 43)
                flags |= 2;
            else if (character == 45)
                flags |= 1;
            else if (character == 48)
                flags |= 4;
            else
                break;
            ++cursor;
        }
        if (character - 48u < 10)
        {
            width = format_cursor_decimal(&cursor);
            character = (uint8)*cursor;
        }
        else if (character == 42)
        {
            width = format_argument(arguments);
            character = (uint8) * ++cursor;
        }
        if (character == 46)
        {
            character = (uint8) * ++cursor;
            if (character - 48u < 10)
                precision = format_cursor_decimal(&cursor);
            else if (character == 42)
            {
                width = format_argument(arguments);
                ++cursor;
            }
        }
        character = (uint8)*cursor++;
        if (character == 104)
            modifier = 1;
        else if (character == 108)
            modifier = 2;
        else if (character == 76)
            modifier = 3;
        else
            --cursor;
        character = (uint8)*cursor++;
        switch (character)
        {
            case 'd':
            case 'i':
            case 'u':
            case 't':
            case 'o':
            case 'x':
            case 'X':
            {
                uint32 low, high, magnitude_low, magnitude_high;
                sint8 sign = 0;
                if (modifier == 1)
                {
                    low = (sint16)format_argument_peek(arguments, 2);
                    ++arguments->index;
                    high = (sint32)low >> 31;
                    magnitude_low = low & 65535;
                    magnitude_high = 0;
                }
                else
                {
                    low = format_argument(arguments);
                    if (modifier == 3)
                    {
                        high = format_argument(arguments);
                        magnitude_low = low;
                        magnitude_high = high;
                    }
                    else
                    {
                        high = (sint32)low >> 31;
                        magnitude_low = low;
                        magnitude_high = 0;
                    }
                }
                if ((sint32)high < 0 && (character == 'd' || character == 'i' || character == 't'))
                {
                    magnitude_low = 0 - low;
                    magnitude_high = 0 - high - (magnitude_low != 0);
                    sign = 45;
                }
                if (character == 'o' || character == 'i')
                    added = format_octal(emit, flags, width, precision, magnitude_low, magnitude_high, sign);
                else if (character == 'x' || character == 'X')
                    added = format_hex(emit, flags, width, precision, magnitude_low, magnitude_high, character);
                else
                    added = format_decimal(emit, flags, width, precision, magnitude_low, magnitude_high, sign, character == 't');
                break;
            }
            case 'E':
            case 'G':
            case 'e':
            case 'f':
            case 'g':
                arguments->index += modifier < 2 ? 1 : 2;
                break;
            case 'n':
            case 'p':
                ++arguments->index;
                break;
            case 'c':
                added = emit((sint8)format_argument_peek(arguments, 1));
                ++arguments->index;
                if (added < 0)
                    return -1;
                added = 1;
                break;
            case 's':
                if (arguments->index != arguments->count || !arguments->unit)
                    game_failure("Missing speed unit", 0x8007CAE4);
                added = format_string(emit, flags, width, precision, arguments->unit);
                ++arguments->index;
                break;
            default:
                cursor = spec_start;
                break;
        }
        if (added < 0)
            return -1;
        count += added;
    }
}

sint32 race_format_engine(sint32 (*emit)(sint8), const char *format, FORMAT_ARGUMENTS *arguments)
{
    FUNCTION_MARKER(0x8007CAE4, "GTMAIN.EXE");
    return format_engine(emit, format, arguments);
}

sint32 format_octal(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign)
{
    uint8 buffer[23];
    uint8 *digits;
    uint32 length = 0, digit;
    sint32 shift;
    digits = buffer + 1;
    buffer[0] = sign;
    for (shift = 63; shift >= 0; shift -= 3)
    {
        digit = (uint32)(((uint64)high << 32 | low) >> shift) & 7;
        if (length || digit)
            digits[length++] = (uint8)(digit + 48);
    }
    sign = buffer[0];
    return format_number(emit, flags, width, precision, (uint8)sign, digits, length, 8);
}

sint32 format_hex(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, uint32 letter)
{
    uint8 buffer[16];
    uint8 *digits;
    uint32 length = 0, digit, character;
    const char *table;
    sint32 shift;
    digits = buffer;
    table = letter == 120 ? "0123456789abcdef" : "0123456789ABCDEF";
    for (shift = 60; shift >= 0; shift -= 4)
    {
        digit = (uint32)(((uint64)high << 32 | low) >> shift) & 15;
        if (length || digit)
        {
            character = table[digit];
            digits[length++] = (uint8)character;
        }
    }
    return format_number(emit, flags, width, precision, 0, digits, length, letter == 88 ? 17 : 16);
}
