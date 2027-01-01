#ifndef GT_GAME_FORMAT_H
#define GT_GAME_FORMAT_H

#include "xport.h"

sint32 format_string(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, const char *source);

sint32 format_decimal(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign, uint32 decimal_point);

sint32 format_number(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint8 sign, const uint8 *number_digits, sint32 length, sint32 radix);

sint32 format_octal(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, sint8 sign);

sint32 format_hex(sint32 (*emit)(sint8), uint8 flags, sint32 width, sint32 precision, uint32 low, uint32 high, uint32 letter);

struct FORMAT_ARGUMENTS;
sint32 format_engine(sint32 (*emit)(sint8), const char *format, struct FORMAT_ARGUMENTS *arguments);

#endif
