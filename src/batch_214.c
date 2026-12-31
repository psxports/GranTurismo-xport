#include "batch.h"

sint32 sub_80013208(uint32 ordering, sint16 x, sint16 y, uint32 format, uint32 argument_address)
{
    FUNCTION_MARKER(0x80013208, "GTEND.EXE");
    gtend_text_begin(ordering);
    gtend_text_position(x, y);
    return sub_8001DCE8(gtend_text_character, format, argument_address);
}
