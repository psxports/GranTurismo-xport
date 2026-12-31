#ifndef GT_GAME_FORMAT_H
#define GT_GAME_FORMAT_H

#include "xport.h"

sint32 gt_format_string(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 source);

sint32 gt_format_decimal(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign,
    uint32 decimal_point, uint32 divisor_table);

sint32 format_number_native(sint32 (*emit)(sint8), uint8 flags,
    sint32 width, sint32 precision, uint8 sign, uint32 digits,
    const uint8 *native_digits, sint32 length, sint32 radix);

sint32 gt_format_octal(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, sint8 sign);

sint32 gt_format_hex(sint32 (*emit)(sint8), uint8 flags, sint32 width,
    sint32 precision, uint32 low, uint32 high, uint32 letter,
    uint32 lower_table, uint32 upper_table);

struct GTMainFormatArguments;
sint32 gt_format_engine(sint32 (*emit)(sint8), uint32 format,
    struct GTMainFormatArguments *arguments, uint32 divisor_table,
    uint32 lower_table, uint32 upper_table, uint32 guest_arguments);

#endif
