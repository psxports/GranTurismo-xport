#include "batch.h"

/* original image entries use the reviewed guest-memory operations */
uint32 sub_80042108(uint32 destination, uint32 text, uint32 capacity)
{
    FUNCTION_MARKER(0x80042108, "GTOS.EXE");
    return gtmain_string_copy_bounded(destination, text, capacity);
}

uint32 sub_80016680(uint32 destination, uint32 text, uint32 capacity)
{
    FUNCTION_MARKER(0x80016680, "SCUS_941.94");
    return gtmain_string_copy_bounded(destination, text, capacity);
}

uint32 sub_80042164(uint32 allocation)
{
    FUNCTION_MARKER(0x80042164, "GTOS.EXE");
    return gtmain_heap_free(allocation);
}
